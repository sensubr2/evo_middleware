/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Fusion 1 (F1)
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_denc.c
 *  Author              :
 *  Originated          :  17/08/2005
 *
 *  Description         :  Implementation of Digital ENCoder (DENC) component for Video Output Module
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   sitaramm  $$Date:   Nov 17 2008 11:00:00  $
 ******************************************************************************/
/*
CQ=>ULive00621527 - SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00603599 - SECAM support requirement
CQ=>ULive00645700 - NDS LAB -- HD output seems to be coming in Y Pb Pr port - Version 1.17
CQ=>ULive00621471 - CIT feature Implementation - v1.23
CQ=>ULive00667843 - No OSD on SCART and CVBS upon clearing the NVRAM and rebooting - v1.24
CQ=>ULive00677475 - porting SHIM2.0 for Indovision project supporting only SD video no HD.
CQ=>ULive00621482 - Aspect Ratio Refactoring in Evolution - v1.45
CQ=>ULive00796811 -Unable to get the SD and HD resolution because of big endian compatibility issue v1.71
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00880457-DENC Configuration error for one denc input for  SD v1.84
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.88
CQ=>ULive00899271-New DENC configuration DENC_SD_YUV_CVBS and DENC_HD_YUV_SD_CVBS needed in SHIM..v1.92
CQ=>ULive00954450 - Porting the NonTS playback related changes from dev baseline to MainStream v1.95
CQ=>ULive00872470-CLONE of 865544: constraining video output on analog ports whenever CIT bit is enabled for an AV service -v1.98
CQ=>ULive00999159 - SD video loss on standby In/out v2.19
CQ=>ULive01108573 - Viewport ,DENC configuration and tuner lock changes as per STBS requirement v2.25
CQ=>ULive00999159 - The Macrvision effect is lost, after coming out of Standby on a Macrovision enabled service-v2.31
CQ=>ULive01119335 - [LAB][EVOL AURA]: Application hangs on trying to save the following setting in Scart Setup menu - v2.33
CQ=>ULive01131235-Enhance CGMS support for 576p and NTSC standards 2.50
CQ=>ULive01148252 - SHIM2.0 changes to support boxes with only HD ports and NO analog ports - v2.53
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01150354 - Closed caption insertion on VBI v2.76
CQ=>ULive01272135 - Closed caption data inserted in VBI is corrupted after long run v2.78
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive00309017 - Video standard is not changed in the EPG. CI_230 (v3.02)
CQ=>ULive01295769 -[Aura+]:AV loss or  AV freeze or AV jittering observed after clearing NVram .(SHIM CI 283) v3.08_CI_237,v3.09_CI_238,v3.11_CI_240
CQ=>ULive01300518 - SHIM changes to support new denc mode configuration [SHIM_CONFIG_DENC_CONFIG_MODE=DENC_SD_RGB_CVBS] - CI_245
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (warnings removed)
CQ=>ULive01471055 - HDMI start fails after soft reboot CI_303
CQ=>ULive01302682: SD ports need to retain the states in standby in/out scenarios CI_304
CQ=>ULive01500623 - Composite port should be blocked on selecting a particular service when the output port preference is set to HDMI.CI_310
CQ=>ULive01711422 - Support the PAL_M and the IOCTL (VIDEO_DECODER_SET_STREAM_MODE) for issue18 above drivers vCI_318
CQ=>ULive01711105 - [EGP] Not able to see AV using HDMI output CI_336
CQ=>ULive01744978 - CLONE of 1743847: [Astro_PaceDMT5_6A]NFB crashes on playing back few assets CI_377
CQ=>ULive01752575 - [Webkit]: Crash in SHIM while NONTS video playback CI_389
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=> ULive01939003 - PDL->Trailer playback is happening in full screen in composite o/p after streaming is stopped.CI_434
CQ=>ULive01949258 - Avoid setBlenderZLists for SD blender when transcoding starts CI_448
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <string.h>
#include <errno.h>
#include <sys/mman.h>
#include <poll.h>
#include <signal.h>
#include <common.h>
#include <denc.h>
#include <vbi.h>
#include <clocksync.h>
#define PTS   VIDEO_PTS /* CQ-148249 */
#include <videodecoder.h>
#undef PTS
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "shim_proc_hndlr.h"
#include "shim_debug.h"
#include "shim_decoder.h"
#include "shim_denc.h"
#include "shim_buffer_manager.h"
#include "shim_vbi.h"
#include "shim_videodecoder.h"
#include "shim_video_out.h"
#include "shim_blender.h"
#ifdef SHIM_TRANSCODING_FEATURE
#include "shim_viewport.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(DENC_SHIM)
XDEBUG_DEFINE_FILE("shim_denc.c", DENC_SHIM)
static const char *shim_ver = "DENC_SHIM 2.0";
SHIM_XDebugLog(denc,DENC_SHIM)
#endif

SHIM_DENC_t g_SHIM_denc;
extern OS_EVENT *video_mod_sem;
extern SHIM_DISPLAY_RESOLUTION g_currentResolution[];
BOOLEAN g_overrideMacrovision = FALSE;

/* Proc Interface  Registered Handler */
void SHIM_DENC_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);

#ifdef SHIM_DENC_SUPPORT
static HDI_STATUS CheckDacsConfigIndex(SHIM_DENC_t *pDenc);
#endif

int32_t SHIM_GetYPrPbPortConfiguration(void);
void SHIM_AssociateVBIWithDenc(uint32_t nb_vbi, uint32_t *nb_conn,uint8_t conn_ids[][2]);
HDI_STATUS SHIM_CloseVBIDevice(int vbi_index);
HDI_STATUS SHIM_ConfigureVBIDevices(void);
extern void H2CAV_EnableUserData(DEVICE_NO decoder, uint32_t  user_data_field, uint32_t cc_consumer);
extern void H2CAV_DisableUserData(DEVICE_NO decoder, uint32_t  user_data_field, uint32_t cc_consumer);
uint8_t  SHIM_GetDencInputIndex(uint32_t vbi_index);
HDI_STATUS SHIM_DencConfigureHDInputIndex (uint32_t dencStd, SHIM_DISPLAY_RESOLUTION disp_resolution);
void SHIM_SaveCurrentResolution(AV_PORT port, SHIM_DISPLAY_RESOLUTION disp_resolution);
HDI_STATUS setupVBIDevice(int vbi_index, AV_PORT port);
HDI_STATUS SHIMControlVBIDevice(int vbi_index,AV_PORT port);
HDI_STATUS SHIMSetDencStandard(int  dencStd);

extern USHORT g_SHIM_reservedPorts;
#ifdef SHIM_TRANSCODING_FEATURE
extern SHIM_VIEWPORT_t g_SHIM_viewports[];
#endif


#ifdef SHIM_DENC_SUPPORT


/******************************************************************************
 * Function    :  SHIM_DENC_Init
 * Description :  This routine will initialize the Denc device data structure
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_DENC_Init(void)
{
    HDI_STATUS HdiStatus=OK;

    PROC_REGISTRY p = {"DENC", SHIM_DENC_proc_read_handler,DEFAULT_PROC_BUFFER};
    int iRetVal;

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");

    /* Register with the proc interface an handler to the DENC device */
    iRetVal = proc_register_hndlr(&p);
    if(iRetVal !=0)
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to Register DENC device Proc Handler ");
    }

    g_SHIM_denc.fd = -1;
    g_SHIM_denc.denc_state=      DENC_CLOSED;
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE
   g_SHIM_denc.output_mode = SHIM_CONFIG_DENC_CONFIG_MODE;
#else
#error "SHIM_CONFIG_DENC_CONFIG_MODE parameter needs to be defined in shim_config.mk"
#endif
   /* Revisit for Semaphore necessity -MSRAM*/


#ifdef DENC_STANDARD_NTSC_SUPPORT
    g_SHIM_denc.sd_inputConfig.cvbsStandard =DENC_STANDARD_NTSC_M;
    g_SHIM_denc.sd_inputConfig.videoTiming = DENC_VT_720x480_I_5994;
    g_currentResolution[SD] = DISP_720X480I_60Hz;

    g_SHIM_denc.hd_inputConfig.videoTiming = DENC_VT_1920x1080_I_5994;
    g_currentResolution[YPrPb] = DISP_1920X1080I_60Hz;
#elif defined (DENC_STANDARD_PAL_M_SUPPORT)
    g_SHIM_denc.sd_inputConfig.cvbsStandard =DENC_STANDARD_PAL_M;
    g_SHIM_denc.sd_inputConfig.videoTiming = DENC_VT_720x480_I_5994;
    g_currentResolution[SD] = DISP_720X480I_60Hz;
    
    g_SHIM_denc.hd_inputConfig.videoTiming = DENC_VT_1920x1080_I_5994;
    g_currentResolution[YPrPb] = DISP_1920X1080I_60Hz;
#else
    g_SHIM_denc.sd_inputConfig.cvbsStandard = DENC_STANDARD_PAL_BDGHI;
    g_SHIM_denc.sd_inputConfig.videoTiming = DENC_VT_720x576_I_50;
    g_currentResolution[SD] = DISP_720X576I_50Hz;
    
#ifndef FEATURE_ANDROID_PROFILE    
    g_SHIM_denc.hd_inputConfig.videoTiming = DENC_VT_1920x1080_I_50;
    g_currentResolution[YPrPb] = DISP_1920X1080I_50Hz;
#else
    g_SHIM_denc.hd_inputConfig.videoTiming = DENC_VT_1280x720_P_50;
    g_currentResolution[YPrPb] = DISP_1280X720P_50Hz;

#endif
#endif

    g_SHIM_denc.hd_resolution.width=MAX_HD_RESOLUTION_WIDTH;
    g_SHIM_denc.hd_resolution.height=MAX_HD_RESOLUTION_HEIGHT;
    g_SHIM_denc.hd_inputConfig.colourSpace = DENC_COLOUR_SPACE_SMPTE_240M;
    g_SHIM_denc.hd_inputConfig.embeddedSynchro = 1;
    /*input index by default will be 0xff and updated on getting the denc caps */
    g_SHIM_denc.sd_input_index = INVALID_DENC_INPUT_INDEX;
    g_SHIM_denc.hd_input_index = INVALID_DENC_INPUT_INDEX;
    g_SHIM_denc.sd_vbi_index = -1;
    g_SHIM_denc.hd_vbi_index = -1;
    g_SHIM_denc.b_is_cit_set = FALSE;

    g_SHIM_denc.sd_resolution.width= DENC_RESOLUTION_WIDTH;
    g_SHIM_denc.sd_resolution.height =  DENC_RESOLUTION_HEIGHT;
    g_SHIM_denc.anti_taping_p.anti_taping_id=MACROVISION_V7;

    /*Default Macrovision Data*/
    /*Byte order has to confirmed from broadcom after that changes */
    /* Macros need to be provided for the following */
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[0]=  0xE3;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[1]=0xA5;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[2]=0x54;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[3]=0x25;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[4]=0xa2;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[5]=0x78;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[6]=0xd3;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[7]=0x05;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[8]=0xf1;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[9]=0x0f;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[10]=0x51;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[11]=0xf4;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[12]=0x7e;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[13]=0x6e;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[14]=0x40;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[15]=0x20;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[16]=0x54;
    g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7[17]=0x05;
    g_SHIM_denc.bIsMacroVisionSet = FALSE;
    

    g_SHIM_denc.DacsConfig.dacs = NULL;
    g_SHIM_denc.connections = NULL;
   
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_DENC_DeInit
 * Description :  This routine will Release all the resources of the Denc device
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_DENC_DeInit(void)
{
    HDI_STATUS HdiStatus=OK;
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");
    if(g_SHIM_denc.fd !=-1)
    {
        DENC_CLOSE(g_SHIM_denc.fd);
        g_SHIM_denc.denc_state=DENC_CLOSED;
        g_SHIM_denc.fd=-1;
    }
    else
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Denc Device Already closed");
    }

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
} /* SHIM_DENC_DeInit () */

/******************************************************************************
 * Function    :  CheckDacsConfigIndex
 * Description :  This routine select the DAC configuration which suits DENC device requirements.
 * Inputs      :  pDenc   -> pointer to the global denc device data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS CheckDacsConfigIndex(SHIM_DENC_t *pDenc)
{
    uint8_t i, HdiStatus = NOT_OK;
    uint32_t dacsSupport=0;
    int SelectMode = 0;

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"Number of avaiable Dacs :%d",pDenc->caps.numDACs);

    for(i=0; i<pDenc->caps.numDACs; i++)
    {
        dacsSupport |= pDenc->DacsConfig.dacs[i].videoFormat;
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Video Format : %#x, index : %d",pDenc->DacsConfig.dacs[i].videoFormat,pDenc->DacsConfig.dacs[i].inputIndex);
    }

    
    for(i=0; i<pDenc->caps.numDACs; i++)
    {
        if(pDenc->DacsConfig.dacs[i].videoFormat == DENC_DAC_VIDEO_FORMAT_R)
        {
            if(pDenc->DacsConfig.dacs[i].inputIndex == pDenc->sd_input_index)
            {
                /* mode in which RGB output can be enabled*/
                switch(pDenc->output_mode)
                {
                    case DENC_SD_RGB_YC_CVBS:
                        SelectMode = DENC_SD_RGB_YC_CVBS;
                        break;

                    case DENC_SD_RGB_CVBS:
                        SelectMode = DENC_SD_RGB_CVBS;
                        break;

                    default:
                        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Denc output_mode[%d]",
                            pDenc->output_mode);

                        break;
                } /* switch(pDenc->output_mode) */
            
            }
        }

        if(pDenc->DacsConfig.dacs[i].videoFormat == DENC_DAC_VIDEO_FORMAT_U)
        {
            if(pDenc->DacsConfig.dacs[i].inputIndex == pDenc->hd_input_index)
            {
                /* mode in which YUV output can be enabled*/
                switch(pDenc->output_mode)
                {
                    case DENC_HD_YUV_SD_CVBS_YC:
                        if (dacsSupport & DENC_DAC_VIDEO_FORMAT_C)
                        {
                            SelectMode = DENC_HD_YUV_SD_CVBS_YC;
                        }
                        else
                        {
                            SelectMode = DENC_HD_YUV_SD_CVBS;
                        }
                        break;

                    case DENC_HD_YUV_SD_CVBS:
                        SelectMode = DENC_HD_YUV_SD_CVBS;
                        break;
                      

                        case DENC_HD_YUV:
                            SelectMode = DENC_HD_YUV;
                            break;

                      

                    default:
                        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Denc output_mode[%d]",
                            pDenc->output_mode);

                        break;
                } /* switch(pDenc->output_mode) */
            } /* if(pDenc->DacsConfig.dacs[i].inputIndex == pDenc->hd_input_index) */
            else
            {
                switch(pDenc->output_mode)
                {
                    case DENC_SD_YUV_CVBS_YC:
                        if (dacsSupport & DENC_DAC_VIDEO_FORMAT_C)
                        {
                            SelectMode = DENC_SD_YUV_CVBS_YC;
                        }
                        else
                        {
                            SelectMode = DENC_SD_YUV_CVBS;
                        }
                        break;

                    case DENC_SD_YUV_CVBS:
                        SelectMode = DENC_SD_YUV_CVBS;
                        break;

                    default:
                        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Denc output_mode[%d]",
                            pDenc->output_mode);

                        break;
                }
            }
            break; /* Break the operation once the mode is identified inorder to avoid unnecassary loop traversal */
        } /* if(pDenc->DacsConfig.dacs[i].videoFormat == DENC_DAC_VIDEO_FORMAT_U) */

         if(pDenc->DacsConfig.dacs[i].videoFormat == DENC_DAC_VIDEO_FORMAT_CVBS)
         {  
            if(pDenc->DacsConfig.dacs[i].inputIndex == pDenc->sd_input_index)
            {
                switch(pDenc->output_mode)
                {
                    case DENC_SD_CVBS:
                            SelectMode= DENC_SD_CVBS;
                     break;
                    default:
                         DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Denc output_mode[%d]",
                                                    pDenc->output_mode);
                        break;
                }
            }
            
         }/*end of if(pDenc->DacsConfig.dacs[i].videoFormat == DENC_DAC_VIDEO_FORMAT_CVBS)*/


        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DAC Input Index:%d DAC: %d video format 0x%x",
            pDenc->DacsConfig.dacs[i].inputIndex,i,pDenc->DacsConfig.dacs[i].videoFormat);
    }

    if(pDenc->output_mode == DENC_SD_RGB_YC_CVBS && SelectMode == DENC_SD_RGB_YC_CVBS )
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Entered RGB mode! output_mode[%d] SelectMode[%d]",
                pDenc->output_mode,
                SelectMode);

        if((dacsSupport & DENC_DAC_VIDEO_FORMAT_R)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_G)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_B)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_CVBS)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_Y)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_C))
        {
            HdiStatus = OK;
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC supports RGB + CVBS + YC");
        }
        else
        {
            HdiStatus = NOT_OK;

            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC supports R[%d] G[%d] B[%d] CVBS[%d] Y[%d] C[%d]",
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_R),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_G),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_B),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_CVBS),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_Y),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_C));
        }
    } /* if(pDenc->output_mode == DENC_SD_RGB_YC_CVBS && ... */
    else if(pDenc->output_mode == DENC_SD_RGB_CVBS && SelectMode == DENC_SD_RGB_CVBS )
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Entered RGB mode! output_mode[%d] SelectMode[%d]",
                pDenc->output_mode,
                SelectMode);

        if((dacsSupport & DENC_DAC_VIDEO_FORMAT_R)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_G)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_B)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_CVBS))
        {
            HdiStatus = OK;
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC supports RGB + CVBS ");
        }
        else
        {
            HdiStatus = NOT_OK;

            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC supports R[%d] G[%d] B[%d] CVBS[%d] ",
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_R),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_G),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_B),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_CVBS));
        }
    } /* if(pDenc->output_mode == DENC_SD_RGB_CVBS && ... */        
    else if ((pDenc->output_mode == DENC_HD_YUV_SD_CVBS_YC && SelectMode == DENC_HD_YUV_SD_CVBS_YC)
            || (pDenc->output_mode == DENC_SD_YUV_CVBS_YC && SelectMode == DENC_SD_YUV_CVBS_YC ))
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Entered YUV with YC mode! output_mode[%d] SelectMode[%d]",
                pDenc->output_mode,
                SelectMode);

        if((dacsSupport & DENC_DAC_VIDEO_FORMAT_Y)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_U)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_V)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_CVBS)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_C))
        {
            HdiStatus = OK;
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC supports YUV + CVBS + YC");
        }
        else
        {
            HdiStatus = NOT_OK;
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC supports Y[%d] U[%d] V[%d] CVBS[%d] C[%d]",
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_Y),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_U),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_V),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_CVBS),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_C));
        }
    } /* else if ((pDenc->output_mode == DENC_HD_YUV_SD_CVBS_YC && SelectMode  ... */
    else if ((pDenc->output_mode == DENC_HD_YUV_SD_CVBS && SelectMode == DENC_HD_YUV_SD_CVBS)
            || (pDenc->output_mode == DENC_SD_YUV_CVBS && SelectMode == DENC_SD_YUV_CVBS ))
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,
            "Entered YUV without YC mode! output_mode[%d] SelectMode[%d]",pDenc->output_mode,SelectMode);

        if((dacsSupport & DENC_DAC_VIDEO_FORMAT_Y)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_U)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_V)
            && (dacsSupport & DENC_DAC_VIDEO_FORMAT_CVBS))
        {
            HdiStatus = OK;
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC supports YUV + CVBS ");
        }
        else
        {
            HdiStatus = NOT_OK;
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC supports Y[%d] U[%d] V[%d] CVBS[%d]",
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_Y),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_U),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_V),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_CVBS));
        }
    } /* else if ((pDenc->output_mode == DENC_HD_YUV_SD_CVBS && ... */
  

    else if ((pDenc->output_mode ==DENC_SD_CVBS)&&( SelectMode== DENC_SD_CVBS) )
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,
            "Entered CVBS! output_mode[%d] SelectMode[%d]",pDenc->output_mode,SelectMode);
        if (dacsSupport == DENC_DAC_VIDEO_FORMAT_CVBS)
        {
            HdiStatus = OK;
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC only CVBS ");
        }
        else
        {
               HdiStatus = NOT_OK;
             DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC supports Y[%d] U[%d] V[%d] CVBS[%d]",
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_Y),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_U),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_V),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_CVBS));
        }
    }
    else if((pDenc->output_mode ==DENC_HD_YUV)&&( SelectMode == DENC_HD_YUV))
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,
            "Entered YUV output_mode[%d] SelectMode[%d]",pDenc->output_mode,SelectMode);
       
        if (dacsSupport == (DENC_DAC_VIDEO_FORMAT_Y | DENC_DAC_VIDEO_FORMAT_U |DENC_DAC_VIDEO_FORMAT_V )       )
        {
            HdiStatus = OK;
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC only HD YUV ");
        }
        else 
        {
              HdiStatus = NOT_OK;
             DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC supports Y[%d] U[%d] V[%d] CVBS[%d]",
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_Y),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_U),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_V),
                             (dacsSupport & DENC_DAC_VIDEO_FORMAT_CVBS));
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,
            "Set to default Configuration! output_mode[%d] SelectMode[%d]", pDenc->output_mode,SelectMode );
    }

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_DENC_GetViewportID
 * Description :  This routine used to get Viewport identifier from the selected the DAC configuration for the specified port
 * Inputs      :  Port_p             -> physical device identifier
 pViewportId_p  -> pointer to hold Blender identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_DENC_GetViewportID(DEVICE_NO decoder, AV_PORT   Port_p, uint8_t *pViewportId_p)
{
    uint8_t i, HdiStatus = NOT_OK;
    uint32_t dacsSupport=0;

    SHIM_DENC_t *pDenc = &g_SHIM_denc;

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"For decoder[%d] Port[%d]",decoder, Port_p);
    do
    {
        if( !IS_ANALOG_PORT(Port_p) )
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Port Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        switch(Port_p)
        {
            case SD:
                for(i=0; i<pDenc->caps.numDACs; i++)
                {
                    dacsSupport |= pDenc->DacsConfig.dacs[i].videoFormat;
                    if(pDenc->DacsConfig.dacs[i].videoFormat == DENC_DAC_VIDEO_FORMAT_CVBS)
                    {
                        if(pDenc->DacsConfig.dacs[i].inputIndex == pDenc->sd_input_index)
                        {
                            HdiStatus = SHIM_VIEWPORT_GetSDViewportID(decoder, pViewportId_p);
                            if(HdiStatus !=OK)
                            {
                                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to get SD Viewport  Id");
#ifdef SHIM_TRANSCODING_FEATURE                                
                                int tmp_viewport_idx;
                                for(tmp_viewport_idx=0;tmp_viewport_idx<MAX_NUM_VIEWPORT;tmp_viewport_idx++)
                                {
                                    if ( g_SHIM_viewports[tmp_viewport_idx].VideoStandardType == SD_VIDEO_VIEWPORT)
                                    {
                                        *pViewportId_p = tmp_viewport_idx; 
                                        HdiStatus = OK;
                                        break;
                                    }
                                }
#endif                                
                            }
                            break;
                        }
                        else
                        {
                            HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder,pViewportId_p);
                            if(HdiStatus !=OK)
                            {
                                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to get HD Viewport  Id");
                            }
                            break;
                        }
                    }
                } /* for(i=0; i<pDenc->caps.numDACs; i++) */

                if(HdiStatus !=OK)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to match CVBS Video Format");
                }
                else
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," For SD port ::SD  Viewport Id :%u",*pViewportId_p);
                }
                break;
                
            case RGBHV:
                for(i=0; i<pDenc->caps.numDACs; i++)
                {
                    dacsSupport |= pDenc->DacsConfig.dacs[i].videoFormat;
                    if(pDenc->DacsConfig.dacs[i].videoFormat == DENC_DAC_VIDEO_FORMAT_R)
                    {
                        if(pDenc->DacsConfig.dacs[i].inputIndex == pDenc->hd_input_index)
                        {
                            HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder, pViewportId_p);
                            if(HdiStatus !=OK)
                            {
                                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to get HD Viewport  Id");
                            }
                            break;
                        }
                        else
                        {
                            HdiStatus = SHIM_VIEWPORT_GetSDViewportID(decoder, pViewportId_p);
                            if(HdiStatus !=OK)
                            {
                                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to get SD Viewport  Id");
                            }
                            break;
                        }
                    }

                }
                if(HdiStatus !=OK)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to match VIDEO_FORMAT_R Video Format");
                }
                else
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," For RGBHV port :: HD Viewport Id :%u",*pViewportId_p);
                }
                break;
            case YPrPb:
                for(i=0; i<pDenc->caps.numDACs; i++)
                {
                    dacsSupport |= pDenc->DacsConfig.dacs[i].videoFormat;
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," video Format :%d",pDenc->DacsConfig.dacs[i].videoFormat);
                    if(pDenc->DacsConfig.dacs[i].videoFormat == DENC_DAC_VIDEO_FORMAT_U)
                    {
                        if(pDenc->DacsConfig.dacs[i].inputIndex == pDenc->hd_input_index)
                        {
                            HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder, pViewportId_p);
                            if(HdiStatus !=OK)
                            {
                                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to get HD Viewport  Id");
                            }
                            break;
                        }
                        else
                        {
                            HdiStatus = SHIM_VIEWPORT_GetSDViewportID(decoder, pViewportId_p);
                            if(HdiStatus !=OK)
                            {
                                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to get SD Viewport  Id");
                            }
                            break;
                        }
                    }

                }
                if(HdiStatus !=OK)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to match VIDEO_FORMAT_U Video Format");
                }
                else
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," For YPbPr port :: HD Viewport Id :%u",*pViewportId_p);
                }
                break;
            default:
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port not supported by hardware");
                HdiStatus = HARDWARE_RESTRICTION;
        } /* switch(Port_p) */
    }while(FALSE);

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}


int32_t  SHIM_GetVBIIndexByBlender(uint32_t  blender_con)
{
    int32_t vbi_index = -1;
    if (blender_con == SHIM_SD_BLENDER)
    {
        vbi_index = g_SHIM_denc.sd_vbi_index;
    }
    else if (blender_con == SHIM_HD_BLENDER)
    {
        vbi_index = g_SHIM_denc.hd_vbi_index;
    }

    return vbi_index;
}


int32_t  SHIM_GetVBIIndexByPort(AV_PORT port)
{
    int32_t yprpb_index;
    switch (port)
    {
        case DVI:
        case HDMI:
            return -1;
        case SD:
        case RGBHV:
            return g_SHIM_denc.sd_vbi_index;    
        case YPrPb:
            yprpb_index = SHIM_GetYPrPbPortConfiguration(); /* returns TRUE if HD, FALSE if SD, -1 otherwise  */
            if (yprpb_index == SHIM_HD_YUV_COMPONENT)
            {
                return g_SHIM_denc.hd_vbi_index;
            }
            else if (yprpb_index == SHIM_SD_YUV_COMPONENT)
            {
                return g_SHIM_denc.sd_vbi_index;;
            }
            else
            {
                /* Fall thru */
            }
        default:
            return -1;
    }/* switch (port) */
} /* SHIM_GetVBIIndex () */

int32_t SHIM_GetYPrPbPortConfiguration(void)
{
    SHIM_DENC_t *pDenc = &g_SHIM_denc;
    int32_t  component_port = SHIM_SD_YUV_COMPONENT;

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"pDenc->output_mode : %d",pDenc->output_mode);
    
    if ((pDenc->output_mode == DENC_HD_YUV_SD_CVBS_YC) ||
        (pDenc->output_mode == DENC_HD_YUV_SD_CVBS)||(pDenc->output_mode==DENC_HD_YUV))
    {
        component_port = SHIM_HD_YUV_COMPONENT;
    }
    else if ((pDenc->output_mode == DENC_SD_RGB_YC_CVBS) || (pDenc->output_mode == DENC_SD_RGB_CVBS)||(pDenc->output_mode==DENC_SD_CVBS))
    {
        component_port = SHIM_NO_YUV_COMPONENT;
    }

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Current component_port config: %d",component_port);
        
    return component_port;
}

uint8_t  SHIM_GetDencInputIndex(uint32_t vbi_index)
{
    SHIM_DENC_t *pDenc = &g_SHIM_denc;
    uint8_t  denc_input_index = 0xFF;
  
    if ((int8_t) vbi_index == pDenc->sd_vbi_index)
    {
        denc_input_index =  pDenc->sd_input_index;
    }
    else if ((int8_t) vbi_index == pDenc->hd_vbi_index)
    {
        denc_input_index = pDenc->hd_input_index;
    }

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"VBI Index : %u shall be attached to denc input index %u",vbi_index,denc_input_index);
    
    return denc_input_index;
}

void SHIM_AssociateVBIWithDenc(uint32_t nb_vbi, uint32_t *nb_conn,uint8_t conn_ids[][2])
{
    int8_t  idx = 0,jdx =0;
    SHIM_DENC_t *pDenc = &g_SHIM_denc;

    int8_t hd_vbi_index = -1;
    int8_t sd_vbi_index = -1;

    if (pDenc->sd_input_index != INVALID_DENC_INPUT_INDEX)
    {
        for (idx =0;idx<nb_vbi;idx++)
        {

            for (jdx = 0;jdx<nb_conn[idx];jdx++)
            {
                if ((uint8_t )conn_ids[idx][jdx] == pDenc->sd_input_index)
                {
                    sd_vbi_index = idx;
                    pDenc->sd_vbi_index = idx;
                    idx = nb_vbi;
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"SD Input index %d of denc can be attached to VBI index %d",pDenc->sd_input_index,pDenc->sd_vbi_index);
                    break;
                }
            }
        }
    }
    
    if (pDenc->sd_vbi_index == -1)
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"None of the VBI devices are capable of attaching to SD Input index");
    }

    if (pDenc->hd_input_index != INVALID_DENC_INPUT_INDEX)
    {
        for (idx =0;idx<nb_vbi;idx++)
        {
            if (sd_vbi_index == idx)
            {
                continue;
            }
            for (jdx = 0;jdx<nb_conn[idx];jdx++)
            {
                if ((uint8_t )conn_ids[idx][jdx] == pDenc->hd_input_index)
                {
                    hd_vbi_index = idx;
                    pDenc->hd_vbi_index = idx;
                    idx = nb_vbi;
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"HD Input index %d of denc can be attached to VBI index %d",pDenc->hd_input_index,pDenc->hd_vbi_index);
                    break;
                }
            }
        }
    }
    if (pDenc->hd_vbi_index == -1)
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"None of the VBI devices are capable of attaching to HD Input index");
    }
    
}


HDI_STATUS SHIM_DencConfigureHDInputIndex (uint32_t dencStd, SHIM_DISPLAY_RESOLUTION disp_resolution)
{
    HDI_STATUS HdiStatus = NOT_OK;
    int rv;
    DencInputConfiguration  inputConfig;
    UBYTE err = OS_NO_ERR;

    do
    {
        OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            HdiStatus=NOT_OK;
            break;
        }

        if(SHIM_GetYPrPbPortConfiguration () == SHIM_HD_YUV_COMPONENT)
        {
            if(dencStd != -1 && g_SHIM_denc.hd_input_index != INVALID_DENC_INPUT_INDEX)
            {
                if (g_SHIM_denc.hd_vbi_index >= 0)
                {
                    /*In case of the two vbi device present Considering 1 as vbi device connected to HD denc*/
                    rv =  SHIM_CloseVBIDevice(g_SHIM_denc.hd_vbi_index);
                    if(rv !=OK)
                    {
                       VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to close VBI Device");
                    }
                }

                inputConfig.colourSpace = g_SHIM_denc.hd_inputConfig.colourSpace;
                inputConfig.embeddedSynchro = g_SHIM_denc.hd_inputConfig.embeddedSynchro;
                inputConfig.inputIndex = g_SHIM_denc.hd_input_index;
                inputConfig.videoTiming = dencStd;
                inputConfig.videoFormat = DENC_VIDEO_FORMAT_HD;
                g_SHIM_denc.hd_inputConfig.videoTiming = dencStd;

                if(FALSE == (g_SHIM_denc.hd_inputCaps.videoTimings & g_SHIM_denc.hd_inputConfig.videoTiming))
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Invalid HD videoTiming is set:%d",dencStd);
                    break;
                }

                rv = DENC_CONFIG_IOCTL (g_SHIM_denc.fd, DENC_CONFIGURE_INPUT, &inputConfig);
                if(rv < 0)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"HD DENC_CONFIGURE_INPUT ioctl failed, rv = %d:Error message :%s (error no = %d)", rv,strerror(errno),errno);
                    HdiStatus = NOT_OK;
                    break;
                }

                SHIM_SaveCurrentResolution(YPrPb,disp_resolution);


                /* If HD path has a VBI, Reconfigure it */
                if (g_SHIM_denc.hd_vbi_index >= 0)
                {
                    rv = setupVBIDevice(g_SHIM_denc.hd_vbi_index,YPrPb);
                    if(rv !=OK)
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to setup VBI Device");
                    }
                    else
                    {
                        rv = SHIMControlVBIDevice(g_SHIM_denc.hd_vbi_index,YPrPb);
                        if(rv !=OK)
                        {
                           VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to enable control VBI Device");
                        }
                    }
                }
                HdiStatus = OK;
              
            }
            else
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"HD DENC_CONFIGURE Parameter Error  in dencStd :%x  or hd_input_index :%x",dencStd,g_SHIM_denc.hd_input_index);
                HdiStatus = PARAMETER_ERROR;
            }
        }   
    }while(0);

    if(err ==OS_NO_ERR)
    {
        OSSemPost(video_mod_sem);
    }

    return HdiStatus;
}


/******************************************************************************
 * Function    :  SHIM_DENC_Setup
 * Description :  This routine will setup the specified DENC device (i.e. open the device, retrieve the capabilities, attach it to the appropriate source
 *         and then it will be configured)
 * Inputs      :  devname  -> DENC device name to be setup
 *                pDenc    -> pointer to the global denc device data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_DENC_Setup( char *devName,
      SHIM_DENC_t *pDenc
      )
{
    HDI_STATUS       HdiStatus = OK;
    int              rv,i;
    uint8_t          dacs_cfg_index = 0;
    DencAttachment   attach;
    DencCapsEx       capsEx;                                /* DENC device Extended capabilities */
#ifdef SHIM_TRANSCODING_FEATURE
    static bool bFlagAttachHDSurface = FALSE;
#endif/*SHIM_TRANSCODING_FEATURE*/
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");

    do
    {
        if(pDenc->fd != -1)
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC already opened");
            HdiStatus = NOT_OK;
            break;
        }
        sprintf(pDenc->name, "%s", devName);
        if((pDenc->fd = DENC_OPEN(pDenc->name, flags)) == -1)
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR," Can't open %s Device,  :Error message :%s (error no = %d)", pDenc->name,strerror(errno),errno);
            HdiStatus = NOT_OK;
            break;
        }
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Opened DENC Device successfully");
        pDenc->denc_state=DENC_OPENED;

        if((rv=DENC_CONFIG_IOCTL (pDenc->fd, DENC_GET_CAPS_EX_VERSIONS, &capsEx.version))==-1)
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"***DENC_GET_CAPS_EX_VERSIONS failed with  :Error message :%s (error no = %d)***",strerror(errno),errno);
            HdiStatus=NOT_OK;
            break;
        }
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," DENC_GET_CAPS_EX_VERSIONS Success and version is :%d",capsEx.version);
        if(capsEx.version & DENC_CAP_V3)
        {
            capsEx.capabilitySize = sizeof(DencCapsV3);
            capsEx.capability = &pDenc->caps;
            capsEx.version = DENC_CAP_V3;
            pDenc->version  = DENC_CAP_V3;
        }
        else
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"*** DENC not supported Version %d",capsEx.version);
            HdiStatus = NOT_OK;
            break;
        }

        if((rv=DENC_CONFIG_IOCTL (pDenc->fd, DENC_GET_CAPS_EX, &capsEx))==-1)
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"***DENC_GET_CAPS_EX failed with  :Error message :%s (error no = %d)***",strerror(errno),errno);
            HdiStatus=NOT_OK;
            break;
        }

        /* Getting the input index from the caps */
        for(i = 0; i < pDenc->caps.numInputs; ++i)
        {
            DencInputCaps dencInputCaps;
            dencInputCaps.inputIndex = i;
            if((rv=DENC_CONFIG_IOCTL (pDenc->fd, DENC_GET_INPUT_CAPS, &dencInputCaps))==-1)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"DENC_GET_INPUT_CAPS failed with error %d, index %d",errno,i);
                HdiStatus=NOT_OK;
                break;
            }
            if (dencInputCaps.videoFormats == DENC_VIDEO_FORMAT_SD)
            {
                pDenc->sd_input_index = dencInputCaps.inputIndex;
            }
            else if (dencInputCaps.videoFormats == DENC_VIDEO_FORMAT_HD)
            {
                pDenc->hd_input_index = dencInputCaps.inputIndex;

                if ( INVALID_DENC_INPUT_INDEX != pDenc->hd_input_index )
                {
                    memcpy(&(pDenc->hd_inputCaps), &dencInputCaps, sizeof(DencInputCaps));
                }
                else
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"DENC HD input index is invalid:%d",pDenc->hd_input_index);
                }

                DENC_DBG(FEATURE_DENC_CONFIG,LOG_DEBUG_MSG,"DENC INPUT caps for hd index");
                DENC_DBG(FEATURE_DENC_CONFIG,LOG_DEBUG_MSG,"inputIndex is %x",dencInputCaps.inputIndex);
                DENC_DBG(FEATURE_DENC_CONFIG,LOG_DEBUG_MSG,"features is %x",dencInputCaps.features);
                DENC_DBG(FEATURE_DENC_CONFIG,LOG_DEBUG_MSG,"videoFormats is %x",dencInputCaps.videoFormats);
                DENC_DBG(FEATURE_DENC_CONFIG,LOG_DEBUG_MSG,"cvbsStandards is %x",dencInputCaps.cvbsStandards);
                DENC_DBG(FEATURE_DENC_CONFIG,LOG_DEBUG_MSG,"videoTimings is %x",dencInputCaps.videoTimings);
                DENC_DBG(FEATURE_DENC_CONFIG,LOG_DEBUG_MSG,"colourSpaces is %x",dencInputCaps.colourSpaces);

            }
#ifdef STBS
            else if ((dencInputCaps.videoFormats & DENC_VIDEO_FORMAT_HD ) && 
                    (pDenc->hd_input_index == INVALID_DENC_INPUT_INDEX))
            {
                pDenc->hd_input_index = dencInputCaps.inputIndex;
            }
            else if ((dencInputCaps.videoFormats & DENC_VIDEO_FORMAT_SD ) && 
                    (pDenc->sd_input_index == INVALID_DENC_INPUT_INDEX))
            {
                pDenc->sd_input_index = dencInputCaps.inputIndex;
            }
#endif
            else
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"video format is invalid:%d",dencInputCaps.videoFormats);
            }
        }


        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Retreived Extended Capabilities successfully ");
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"SD input index :%d  HD input index :%d ",pDenc->sd_input_index,pDenc->hd_input_index);
        if(pDenc->sd_input_index != INVALID_DENC_INPUT_INDEX)
        {
            pDenc->sd_inputCaps.inputIndex = pDenc->sd_input_index;
            if((rv=DENC_CONFIG_IOCTL (pDenc->fd, DENC_GET_INPUT_CAPS, &pDenc->sd_inputCaps))==-1)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"***DENC_GET_INPUT_CAPS failed with  : error no = %d***",errno);
                HdiStatus=NOT_OK;
                break;
            }
            else
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC INPUT caps for sd index");
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"inputIndex is %x",pDenc->sd_inputCaps.inputIndex);
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"features is %x",pDenc->sd_inputCaps.features);
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"videoFormats is %x",pDenc->sd_inputCaps.videoFormats);
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"cvbsStandards is %x",pDenc->sd_inputCaps.cvbsStandards);
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"videoTimings is %x",pDenc->sd_inputCaps.videoTimings);
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"colourSpaces is %x",pDenc->sd_inputCaps.colourSpaces);
            }
        }
        if(pDenc->caps.numDACsConfigurations > 0)
        {
            if (pDenc->DacsConfig.dacs == NULL)
            {
                pDenc->DacsConfig.dacs=(DACConfiguration *)malloc(pDenc->caps.numDACs * sizeof(DACConfiguration));
            }
            if(pDenc->DacsConfig.dacs !=NULL)
            {
                for(i=0;i<pDenc->caps.numDACsConfigurations;i++)
                {
                    pDenc->DacsConfig.configurationIndex = i;
                    rv = DENC_CONFIG_IOCTL (pDenc->fd, DENC_GET_DACS_CONFIGURATION, &pDenc->DacsConfig);
                    if(rv < 0)
                    {
                        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"DENC_GET_DACS_CONFIGURATION ioctl failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                        HdiStatus = NOT_OK;
                        break;
                    }
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," GOT DAC Configuration for Index %d",i);
                    rv = CheckDacsConfigIndex(pDenc);
                    if(rv == OK)
                    {
                        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," Return value %d",rv);
                        dacs_cfg_index = i;
                        break;
                    }
                }
            }
            else 
            {
                HdiStatus = NO_SPACE;
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," Malloc failed while allocating for DACConfiguration",rv);
            }
            if(HdiStatus != OK)
            {
                break;
            }
        }

        if (pDenc->caps.numBlenderConnections > 0)
        {
            if (pDenc->connections == NULL)
            {
                pDenc->connections = malloc(pDenc->caps.numBlenderConnections * sizeof(int));
            }
            if (pDenc->connections != NULL)
            {
                rv = DENC_CONFIG_IOCTL (pDenc->fd, DENC_GET_BLENDER_CONNECTION_IDS, pDenc->connections);
                if (rv < 0)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"DENC_GET_BLENDER_CONNECTION_IDS ioctl failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                    HdiStatus = NOT_OK;
                    break;
                }
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"get DENC blender connection_ids...");
                for(i=0;i<pDenc->caps.numBlenderConnections;++i)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," DENC can be attached to  Blender%d", pDenc->connections[i]);
                }

#ifndef SHIM_HD_VIDEO_NOT_SUPPORTED/*SD PORT*/
                /* REVISIT -Extracted Blender Ids are not used -MSRAM */
                /*check if hd input is present or not */
                if(pDenc->hd_input_index != INVALID_DENC_INPUT_INDEX)
                {
                    HdiStatus = SHIM_BLENDER_GetHDBlenderID(&attach.blenderId);
                    if(HdiStatus !=OK)
                    {
                        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to get HD Blender Id");
                        break;
                    }
                    attach.inputIndex = pDenc->hd_input_index;
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," Attaching DENC  to  Blender %d", attach.blenderId);

                    rv = DENC_CONFIG_IOCTL (pDenc->fd, DENC_ATTACH_BLENDER, &attach);
                    if(rv < 0)
                    {
                        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,", Failed to attach HD BLENDER, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                        HdiStatus = NOT_OK;
                        break;
                    }
                }
#endif/*!SHIM_HD_VIDEO_NOT_SUPPORTED */
                if(pDenc->sd_input_index != INVALID_DENC_INPUT_INDEX)
                {
                    HdiStatus = SHIM_BLENDER_GetSDBlenderID(&attach.blenderId);
                    if(HdiStatus !=OK)
                    {
                        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to get SD Blender Id");
                        break;
                    }
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," Attaching DENC  to  Blender %d...",attach.blenderId);

                    attach.inputIndex = pDenc->sd_input_index;

                    rv = DENC_CONFIG_IOCTL (pDenc->fd, DENC_ATTACH_BLENDER, &attach);
                    if(rv < 0)
                    {
                        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR," Failed to attach SD BLENDER , rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                        HdiStatus = NOT_OK;
                        break;
                    }
                }
                pDenc->denc_state=DENC_ATTACHED;
            }
            else
            {
                 HdiStatus = NO_SPACE;
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," Malloc failed while allocating for blender connections",rv);
            }
        }
        if(pDenc->sd_input_index != INVALID_DENC_INPUT_INDEX)
        {
             if (!((pDenc->sd_inputCaps.cvbsStandards &  pDenc->sd_inputConfig.cvbsStandard) &&
                    (pDenc->sd_inputCaps.videoTimings & pDenc->sd_inputConfig.videoTiming)))
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"The CVBS Standard %d is not supported\n", g_SHIM_denc.sd_inputConfig.cvbsStandard);
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"The Video Timing %d is not supported\n", g_SHIM_denc.sd_inputConfig.videoTiming);
            }
            else
            {
                pDenc->sd_inputConfig.inputIndex  = pDenc->sd_input_index;
                pDenc->sd_inputConfig.videoFormat =(uint8_t) DENC_VIDEO_FORMAT_SD;

                /* pDenc->sd_inputConfig.cvbsStandard already has the latest value based on the last viewing channel standard*/
                /* pDenc->sd_inputConfig.cvbsStandard = DENC_STANDARD_PAL_BDGHI; */

                DENC_DBG (FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Configuring cvbsStandard : 0x%x\n",pDenc->sd_inputConfig.cvbsStandard);

                rv = DENC_CONFIG_IOCTL (pDenc->fd, DENC_CONFIGURE_INPUT, &pDenc->sd_inputConfig);
                if(rv < 0)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"*E*, SD DENC_CONFIGURE_INPUT ioctl failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                    HdiStatus = NOT_OK;
                    break;
                }
            }
        }
#ifndef SHIM_HD_VIDEO_NOT_SUPPORTED/*SD PORT*/

        if (SHIM_GetYPrPbPortConfiguration() == SHIM_HD_YUV_COMPONENT)
        {
            if ((pDenc->hd_input_index == INVALID_DENC_INPUT_INDEX) ||
                !(pDenc->hd_inputCaps.videoTimings & pDenc->hd_inputConfig.videoTiming) )
            {
                DENC_DBG(FEATURE_DENC_CONFIG,LOG_ERROR,"The HD Video Timing %d is not supported\n", g_SHIM_denc.hd_inputConfig.videoTiming);
            }
            else
            {
                pDenc->hd_inputConfig.inputIndex  = pDenc->hd_input_index;
                pDenc->hd_inputConfig.videoFormat = DENC_VIDEO_FORMAT_HD;

                /* pDenc->inputConfig.videoTiming already has the latest resolution value which the user has selected*/
                pDenc->hd_inputConfig.colourSpace = DENC_COLOUR_SPACE_SMPTE_240M;
                pDenc->hd_inputConfig.embeddedSynchro = 1;

                DENC_DBG (FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Configuring HD Denc for videoTiming : 0x%x\n",pDenc->hd_inputConfig.videoTiming);

                rv = DENC_CONFIG_IOCTL (pDenc->fd, DENC_CONFIGURE_INPUT, &pDenc->hd_inputConfig);
                if(rv < 0)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"*E*, HD DENC_CONFIGURE_INPUT ioctl failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                    HdiStatus = NOT_OK;
                    break;
                }
            }
        }
#endif/*!SHIM_HD_VIDEO_NOT_SUPPORTED*/

        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"select DENC DAC cfg index %d....", dacs_cfg_index);

        rv = DENC_CONFIG_IOCTL (pDenc->fd, DENC_SET_DACS_CONFIGURATION, &dacs_cfg_index);
        if(rv < 0)
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"*E*, DENC_SET_DACS_CONFIGURATION ioctl failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
            HdiStatus = NOT_OK;
            break;
        }

        pDenc->denc_state=DENC_CONFIGURED;

    }while(FALSE);

    /* REVISIT to attach viewport to the surface */
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"VIEWPORT ATACH SURFACE called here");
#ifndef SHIM_HD_VIDEO_NOT_SUPPORTED
#ifdef SHIM_TRANSCODING_FEATURE
 if (bFlagAttachHDSurface  == FALSE)
#endif/*SHIM_TRANSCODING_FEATURE*/
    HDSurface_attach();
#endif /* SHIM_HD_VIDEO_NOT_SUPPORTED */
#ifdef SHIM_TRANSCODING_FEATURE
bFlagAttachHDSurface = TRUE;
#endif/*SHIM_TRANSCODING_FEATURE*/
#ifdef SHIM_DENC_MACROVISION
    if(g_SHIM_denc.bIsMacroVisionSet)
    {
        SHIM_DENC_Macrovision_Control(DEC_0, SD, g_SHIM_denc.bIsMacroVisionSet);
    }
#endif  /* #ifdef SHIM_DENC_MACROVISION */
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function:      SHIMOperateDENC()
 * Inputs:         mode
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API sets closes denc on standby and reopens and attaches on normal mode
 ******************************************************************************/
HDI_STATUS SHIMOperateDENC(OPERATING_MODES  mode)
{
    HDI_STATUS retval=OK;
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"mode = %d \n",mode);

    do
    {
        if(mode == STANDBY_MODE)
        {
            /*close the DENC device*/
            if(g_SHIM_denc.denc_state != DENC_CLOSED)
            {
                retval=SHIM_DENC_DeInit();
                if(retval != OK )
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"*E*, SHIM_DENC_DeInit failed, retval = %d ", retval);
                    break;
                }
            }
            else
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," Denc already closed");
            }
        }
        else
        {

            if(g_SHIM_denc.denc_state == DENC_CLOSED)
            {
                retval = SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);
                if(retval != OK)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"*E*, SHIM_DENC_Setup failed, rv = ", retval);
                    break;
                }
            }
            else
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," DENC is already turned on");
                retval=OK;
                break;
            }
        }
    }while(0);

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",retval);
    return retval;
}

/******************************************************************************
 * Function    :  SHIM_DENC_GetHDResolution
 * Description :  This API get Default DENC HD Resolution information
 * Inputs      :   pBlender_Height   -> pointer to hold HDMI Vertical Resolution
 *                   pBlender_Width    -> pointer to hold HDMI HOrizontal Resolution
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/
void SHIM_DENC_GetHDResolution(int32_t *pHeight,int32_t *pWidth, 
                    uint16_t *scan_rate, VIDEO_SCAN_MODE *scan_mode)
{
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");

    *pHeight = g_SHIM_denc.hd_resolution.height;
    *pWidth  = g_SHIM_denc.hd_resolution.width;
    
    switch (g_SHIM_denc.hd_inputConfig.videoTiming)
    {
        case DENC_VT_1920x1080_I_5994:
        case DENC_VT_1920x1080_I_60:
            *scan_rate = FREQ_60;
            *scan_mode = INTERLACED;
            break;
            
        case DENC_VT_1920x1080_I_50:
            *scan_rate = FREQ_50;
            *scan_mode = INTERLACED;
            break;
        case DENC_VT_1280x720_P_50:
            *scan_rate = FREQ_50;
            *scan_mode = PROGRESSIVE;
            break;
        default:
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Unhandled resolution. Please report with swconfig");
            break;
    }

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}

/******************************************************************************
 * Function    :  SHIM_DENC_GetSDResolution
 * Description :  This API get Default DENC HD Resolution information
 * Inputs      :   pBlender_Height   -> pointer to hold HDMI Vertical Resolution
 *                   pBlender_Width    -> pointer to hold HDMI HOrizontal Resolution
 * Ouputs      :  None
 * Returns     :  OK on Success
 *      NOT_OK on Failure
 ******************************************************************************/
void SHIM_DENC_GetSDResolution(int32_t *pHeight,int32_t *pWidth,
                        uint16_t *scan_rate, VIDEO_SCAN_MODE *scan_mode)
{
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");

    *pHeight = g_SHIM_denc.sd_resolution.height;
    *pWidth  = g_SHIM_denc.sd_resolution.width;

    switch (g_SHIM_denc.sd_inputConfig.videoTiming)
    {
        case DENC_VT_720x480_I_5994:
        case DENC_VT_720x480_I_60:
            *scan_rate = FREQ_60;
            *scan_mode = INTERLACED;
            break;
            
        case DENC_VT_720x576_I_50:
            *scan_rate = FREQ_50;
            *scan_mode = INTERLACED;
            break;
        default:
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Unhandled resolution. Please report with swconfig");
            break;
    }
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_EXIT,"H[%d] W[%d]", *pHeight, *pWidth);
    return;
}
/******************************************************************************
 * Function    :  setupSuperDencConfig
 * Description :  This routine will setup the DENC according to the specified Output mode
 * Inputs      :  output_mode   -> Output mode to be applied
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS setupSuperDencConfig (DENC_OUTPUT_MODE output_mode)
{
    HDI_STATUS HdiStatus = OK;
    UBYTE err;
    

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"For output mode :%d",output_mode);

    OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
    if(err!=OS_NO_ERR)
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to acquire semaphore");
        HdiStatus=NOT_OK;
        return HdiStatus;
    }
    HdiStatus=setupSuperDencConfig_Ex(output_mode);
    if(HdiStatus!=OK)
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"setupSuperDencConfig_Ex Failed status:%u", HdiStatus);
    }

    OSSemPost(video_mod_sem);
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}



HDI_STATUS setupSuperDencConfig_Ex(DENC_OUTPUT_MODE output_mode)
    {
        HDI_STATUS HdiStatus = OK;
        int32_t idx;
        
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"For output mode :%d",output_mode);
    
    
    
        if ((g_SHIM_denc.b_is_cit_set == TRUE)
            &&((output_mode == DENC_HD_YUV_SD_CVBS_YC)
                || (output_mode == DENC_HD_YUV_SD_CVBS)))
        {
            if (output_mode == DENC_HD_YUV_SD_CVBS_YC)
            {
                output_mode = DENC_SD_YUV_CVBS_YC;
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"CIT bit is set. So set denc config to DENC_SD_YUV_CVBS(_YC) settings");
            }
            else
            {
                output_mode = DENC_SD_YUV_CVBS;
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"CIT bit is set. So set denc config to DENC_SD_YUV_CVBS settings");
            }
        }
    
        if (g_SHIM_denc.output_mode != output_mode)
        {
            g_SHIM_denc.output_mode = output_mode;
        
            /* Close All AV outlets opened */
#ifdef  SHIM_CONFIG_CVBS_CINCH_SUPPORT
            HdiStatus = SHIM_CVBS_Cinch_Close();
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to close CVBS Cinch %u", HdiStatus);
            }
#endif
#ifdef SHIM_CONFIG_S_VIDEO_CINCH_SUPPORT
            HdiStatus = SHIM_SVIDEO_Cinch_Close();
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to close Svideo outlet%u", HdiStatus);
            }
#endif
#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT
            HdiStatus = SHIM_YUV_Cinch_Close();
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to close YUV Cinch    %u", HdiStatus);
            }
#endif
            
                /* Close the VBI And re-configure */
                for (idx=0;idx<MAX_NO_VBI_DEVICES;idx++  )
                {
                    /*In case of the two vbi device present Considering 1 as vbi device connected to HD denc*/                        
                    HdiStatus =  SHIM_CloseVBIDevice(idx);
                    if(HdiStatus !=OK)
                    {
                       VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to close VBI Device");
                    }                         
                }
            
    
            if(g_SHIM_denc.fd != -1)
            {
                DENC_CLOSE(g_SHIM_denc.fd);
                g_SHIM_denc.fd = -1;
            }
            HdiStatus = SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR," Failed to setup DENC %u", HdiStatus);
            }
    
            HdiStatus = SHIM_ConfigureVBIDevices();
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to open CVBS Cinch %u", HdiStatus);
            }
         
            /* Open All AV outlets supported */
#ifdef  SHIM_CONFIG_CVBS_CINCH_SUPPORT
            HdiStatus = SHIM_CVBS_Cinch_Open();
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to open CVBS Cinch %u", HdiStatus);
            }
#endif
#ifdef SHIM_CONFIG_S_VIDEO_CINCH_SUPPORT
            HdiStatus = SHIM_SVIDEO_Cinch_Open();
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to open Svideo outlet %u", HdiStatus);
            }
#endif
#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT
            HdiStatus = SHIM_YUV_Cinch_Open();
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to open YUV Cinch  %u", HdiStatus);
            }
#endif
        }
        else
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC is already set to the same output mode");
        }
    
    
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERNAL_EXIT,"Returned value HdiStatus=%u",HdiStatus);
        return HdiStatus;
    }



/******************************************************************************
 * Function:      SHIM_DENC_proc_read_handler
 * Inputs:         buffer into which the Digital Encoder device details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for Digital Encoder device.
 *                    This would be invoked when the user is interested in the state of the Digital Encoder device.
 ******************************************************************************/
void SHIM_DENC_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int buf_len=0;


    buf_len += sprintf(buf+buf_len,"DENC Device Name: %s \r\n",g_SHIM_denc.name);
    buf_len += sprintf(buf+buf_len,"\t State: %d \r\n",g_SHIM_denc.denc_state);
    buf_len += sprintf(buf+buf_len,"\t output mode : %d \r\n", g_SHIM_denc.output_mode);

    /* Revisit for Capabilities, Configuration and other */

    return;
}
#endif /* SHIM_DENC_SUPPORT */

/******************************************************************************
 * Function    :  HDISetAllowedLineStandards
 * Description :  This allows the core to control how the STB will respond to different line standards encountered in the encoded video.
 * Inputs      :  allow_625 -> Indication of whether or not 625 line decoding is allowed
 *                allow_525 -> Indication of whether or not 525 line decoding is allowed
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISetAllowedLineStandards( BOOLEAN allow_625,
      BOOLEAN allow_525
      )
{
    HDI_STATUS HdiStatus=OK;

#ifdef  SHIM_DENC_SUPPORT
    uint32_t NtscSupport=0,PalSupport=0;

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"For 625line=%d 525line=%d",allow_625,allow_525);

    do
    {

        if((!IS_BOOL(allow_625)) || (!IS_BOOL(allow_525)))
        {
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        NtscSupport=g_SHIM_denc.sd_inputCaps.cvbsStandards &( DENC_STANDARD_NTSC_J |
                                            DENC_STANDARD_NTSC_M_443|DENC_STANDARD_NTSC_M
                                            | DENC_STANDARD_PAL_M);

        PalSupport=g_SHIM_denc.sd_inputCaps.cvbsStandards & ( DENC_STANDARD_PAL_BDGHI |
                                    DENC_STANDARD_PAL_N | DENC_STANDARD_PAL_N_C);

        if(allow_525 && (!NtscSupport))
        {
            HdiStatus=HARDWARE_RESTRICTION;
            break;
        }

        if(allow_625 && (!PalSupport))
        {
            HdiStatus=HARDWARE_RESTRICTION;
            break;
        }

        /* This API cannot be implimenetd as per hdi spec because of the HD implimentation */

        //  g_SHIM_denc.allow_525=allow_525;
        //  g_SHIM_denc.allow_625=allow_625;
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"HdiStatus =%d NTSC support =%d PAL support =%d",HdiStatus,NtscSupport,PalSupport);

    }while(FALSE);

#else
    HdiStatus = HARDWARE_RESTRICTION;
#endif /* SHIM_DENC_SUPPORT */

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}


/******************************************************************************
 * Function    :  HDISetVideoStandard
 * Description :  This allows the core to control the composite video output standard.
 * Inputs      :  standard -> Controls the video output standard
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISetVideoStandard(VIDEO_STANDARDS standard)
{
    HDI_STATUS HdiStatus=OK;
#ifdef SHIM_DENC_SUPPORT
    uint8_t dencStd=0xff, ucBlenderId =0xff;
    uint32_t video_timing=0xff;
    SHIM_SCAN_PARAM scan_param = {FREQ_50,INTERLACED};
    bool allow_625=false;
    Dimension  pDimension;
    UBYTE err;
    int rv;
    DencInputConfiguration  input;
    bool vbi_reopen = FALSE;
    SHIM_DISPLAY_RESOLUTION  disp_resolution = DISP_UNKNOWN_RESOLUTION;
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"For standard %d ",standard);
    if(!(g_SHIM_reservedPorts&SD_PORT_BIT))
    {
        DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"SD_PORT is not reserved therefore returning");
        return NOT_OK;
    }
    do
    {
        /* do parameter checking here */
        switch(standard)
        {
            case CS_PAL_BG:
            case CS_PAL_DK:
            case CS_PAL_I:
            case CS_PAL_H:
                dencStd=DENC_STANDARD_PAL_BDGHI;
                allow_625=true;
                video_timing = DENC_VT_720x576_I_50;
                disp_resolution= DISP_720X576I_50Hz;
                scan_param.scan_rate = FREQ_50;
                break;
            case CS_PAL_N:
                dencStd=DENC_STANDARD_PAL_N;
                /* TBD - Add the timing info for PAL N */
                allow_625=true;
                disp_resolution= DISP_720X576I_50Hz;
                scan_param.scan_rate = FREQ_50;
                break;
            case CS_SECAM:
            case CS_SECAM_M:
            case CS_SECAM_BG:
            case CS_SECAM_DK:
                dencStd = DENC_STANDARD_SECAM;
                video_timing = DENC_VT_720x576_I_50;
                allow_625 = true;
                disp_resolution= DISP_720X576I_50Hz;
                scan_param.scan_rate = FREQ_50;
                break;
            case CS_NTSC_625:
                HdiStatus=HARDWARE_RESTRICTION;
                break;
            case CS_NTSC_M:
                dencStd=DENC_STANDARD_NTSC_M;
                video_timing = DENC_VT_720x480_I_5994;
                disp_resolution= DISP_720X480I_60Hz;
                scan_param.scan_rate = FREQ_60;
                break;
            case CS_PAL_M:
                dencStd=DENC_STANDARD_PAL_M;
                disp_resolution= DISP_720X480I_60Hz;
                scan_param.scan_rate = FREQ_60;
                video_timing = DENC_VT_720x480_I_5994;
                break;
            case CS_PAL_525:
                HdiStatus=HARDWARE_RESTRICTION;
                break;
            default:
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Parameter Error");
                HdiStatus =  PARAMETER_ERROR;
                break;
        }

        if( HdiStatus !=OK )
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Parameter Error or Hardware Restriction");
            break;
        }

        if(g_SHIM_denc.sd_inputConfig.cvbsStandard == dencStd)
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," Already driver is configured for this standard");
            break;
        }

        if(dencStd==0xff)  // TBD || (video_timing ==0xff)
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"statndard not supported by driver");
            HdiStatus = HARDWARE_RESTRICTION;
            break;
        }


        
        OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            HdiStatus=NOT_OK;
            break;
        }

        if((g_SHIM_denc.fd !=-1) && (g_SHIM_denc.denc_state == DENC_CONFIGURED))
        {
            if (!((g_SHIM_denc.sd_inputCaps.cvbsStandards &  dencStd)&&
                (video_timing & g_SHIM_denc.sd_inputCaps.videoTimings)))
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"The CVBS Standard %d is not supported\n", dencStd);
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"The Video Timing %d is not supported\n", video_timing);
                HdiStatus = NOT_OK;
                OSSemPost(video_mod_sem);
                break;
            }
            else
            {
            
                if (g_SHIM_denc.sd_vbi_index >= 0)
                {
                    rv =  SHIM_CloseVBIDevice(g_SHIM_denc.sd_vbi_index);
                    if(rv !=OK)
                    {
                       DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to close VBI Device");
                    }
                    vbi_reopen = TRUE;
                }
                
                input.cvbsStandard = dencStd;
                input.inputIndex = g_SHIM_denc.sd_input_index;
                input.videoFormat = DENC_VIDEO_FORMAT_SD;
                input.videoTiming = video_timing;

                rv = DENC_CONFIG_IOCTL (g_SHIM_denc.fd, DENC_CONFIGURE_INPUT, &input);

                if(rv < 0)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"DENC_CONFIGURE_INPUT ioctl on SD input failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                    HdiStatus = NOT_OK;
                }
                else
                {
                    g_SHIM_denc.sd_inputConfig.cvbsStandard = dencStd;
                    g_SHIM_denc.sd_inputConfig.videoTiming = video_timing;
                }
            }
        }
        else
        {
            if (g_SHIM_denc.sd_vbi_index >= 0)
            {
                rv =  SHIM_CloseVBIDevice(g_SHIM_denc.sd_vbi_index);
                if(rv !=OK)
                {
                   DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to close VBI Device");
                }
                vbi_reopen = TRUE;
            }
            if(g_SHIM_denc.fd != -1)
            {
                DENC_CLOSE(g_SHIM_denc.fd);
                g_SHIM_denc.fd = -1;
            }
            
            g_SHIM_denc.sd_inputConfig.cvbsStandard = dencStd;
            g_SHIM_denc.sd_inputConfig.videoTiming = video_timing;
                    
            HdiStatus = SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"SHIM_DENC_Setup returned %u", HdiStatus);
            }
        }

#if defined(SHIM_CONFIG_CGMS_SUPPORT) || defined(SHIM_CONFIG_WSS_SUPPORT)
        if (HdiStatus == OK)
        {
            SHIM_SaveCurrentResolution(SD,disp_resolution);
        }
#endif

        if (vbi_reopen == TRUE)
        {
            rv = setupVBIDevice(g_SHIM_denc.sd_vbi_index,SD);
            if(rv !=OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to setup VBI Device");
            }
            else
            {
                rv = SHIMControlVBIDevice(g_SHIM_denc.sd_vbi_index,SD);
                if(rv !=OK)
                {
                   DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to enable control VBI Device");
                }
            }
        }
        if(HdiStatus == OK)
        {
            HdiStatus = SHIM_BLENDER_GetSDBlenderID(&ucBlenderId);
            if(HdiStatus !=OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to get Blender Id");
            }
            else
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"SD Blender Id :%u",ucBlenderId);
                if(allow_625 && ( g_SHIM_denc.sd_resolution.height !=576))
                {
                    g_SHIM_denc.sd_resolution.width=pDimension.width=720;
                    g_SHIM_denc.sd_resolution.height=pDimension.height=576;
                    HdiStatus=VoBlenderSetCanvasDimensions(ucBlenderId, &pDimension,&scan_param);
                }
                else if((!allow_625) && (g_SHIM_denc.sd_resolution.height !=480))
                {
                    g_SHIM_denc.sd_resolution.width=pDimension.width=720;
                    g_SHIM_denc.sd_resolution.height=pDimension.height=480;
                    HdiStatus=VoBlenderSetCanvasDimensions(ucBlenderId, &pDimension,&scan_param);
                }
                else
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Denc configuration is same as before");
                }
            }
        }

        OSSemPost(video_mod_sem);
    }while(FALSE);
#else
    HdiStatus = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_DENC_SUPPORT */
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}



HDI_STATUS SHIMSetDencStandard(int  dencStd)
{
    HDI_STATUS HdiStatus=OK;
#ifdef SHIM_DENC_SUPPORT
    uint8_t ucBlenderId =0xff;
    uint32_t video_timing=0xff;
    SHIM_SCAN_PARAM scan_param = {FREQ_50,INTERLACED};
    bool allow_625=false;
    Dimension  pDimension;
    UBYTE err;
    int rv;
    DencInputConfiguration  input;
    bool vbi_reopen = FALSE;
    SHIM_DISPLAY_RESOLUTION  disp_resolution = DISP_UNKNOWN_RESOLUTION;
    
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"For standard %d ",dencStd);
	if(!(g_SHIM_reservedPorts&SD_PORT_BIT))
	{
		DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"SD_PORT is not reserved therefore returning");
		return NOT_OK;
	}
	
    do
    {
        /* do parameter checking here */
        switch(dencStd)
        {
            case DENC_STANDARD_PAL_BDGHI:
            case DENC_STANDARD_SECAM:
                allow_625=true;
                video_timing = DENC_VT_720x576_I_50;
                disp_resolution= DISP_720X576I_50Hz;
                scan_param.scan_rate = FREQ_50;
                break;
            case DENC_STANDARD_PAL_N:            
                /* TBD - Add the timing info for PAL N */
                allow_625=true;
                disp_resolution= DISP_720X576I_50Hz;
                scan_param.scan_rate = FREQ_50;
                break;
            case DENC_STANDARD_NTSC_M:
                video_timing = DENC_VT_720x480_I_5994;
                disp_resolution= DISP_720X480I_60Hz;
                scan_param.scan_rate = FREQ_60;
                break;
            case DENC_STANDARD_PAL_M:
                disp_resolution= DISP_720X480I_60Hz;
                scan_param.scan_rate = FREQ_60;
                video_timing = DENC_VT_720x480_I_5994;
                break;
            default:
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Parameter Error dencStd:%d",dencStd);
                HdiStatus =  PARAMETER_ERROR;
                break;
        }

        if( HdiStatus !=OK )
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Parameter Error or Hardware Restriction");
            break;
        }

        
        OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            HdiStatus=NOT_OK;
            break;
        }

        if((g_SHIM_denc.fd !=-1) && (g_SHIM_denc.denc_state == DENC_CONFIGURED))
        {
            if (!((g_SHIM_denc.sd_inputCaps.cvbsStandards &  dencStd)&&
                (video_timing & g_SHIM_denc.sd_inputCaps.videoTimings)))
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"The CVBS Standard %d is not supported\n", dencStd);
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"The Video Timing %d is not supported\n", video_timing);
                HdiStatus = NOT_OK;
                OSSemPost(video_mod_sem);
                break;
            }
            else
            {
            
                if (g_SHIM_denc.sd_vbi_index >= 0)
                {
                    rv =  SHIM_CloseVBIDevice(g_SHIM_denc.sd_vbi_index);
                    if(rv !=OK)
                    {
                       DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to close VBI Device");
                    }
                    vbi_reopen = TRUE;
                }
                
                input.cvbsStandard = dencStd;
                input.inputIndex = g_SHIM_denc.sd_input_index;
                input.videoFormat = DENC_VIDEO_FORMAT_SD;
                input.videoTiming = video_timing;

                rv = DENC_CONFIG_IOCTL (g_SHIM_denc.fd, DENC_CONFIGURE_INPUT, &input);

                if(rv < 0)
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"DENC_CONFIGURE_INPUT ioctl on SD input failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                    HdiStatus = NOT_OK;
                }
                else
                {
                    g_SHIM_denc.sd_inputConfig.cvbsStandard = dencStd;
                    g_SHIM_denc.sd_inputConfig.videoTiming = video_timing;
                }
            }
        }
        else
        {
            if (g_SHIM_denc.sd_vbi_index >= 0)
            {
                rv =  SHIM_CloseVBIDevice(g_SHIM_denc.sd_vbi_index);
                if(rv !=OK)
                {
                   DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to close VBI Device");
                }
                vbi_reopen = TRUE;
            }
            if(g_SHIM_denc.fd != -1)
            {
                DENC_CLOSE(g_SHIM_denc.fd);
                g_SHIM_denc.fd = -1;
            }
            
            g_SHIM_denc.sd_inputConfig.cvbsStandard = dencStd;
            g_SHIM_denc.sd_inputConfig.videoTiming = video_timing;
                    
            HdiStatus = SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"SHIM_DENC_Setup returned %u", HdiStatus);
            }
        }

        SHIM_SaveCurrentResolution(SD,disp_resolution);

        if (vbi_reopen == TRUE)
        {
            rv = setupVBIDevice(g_SHIM_denc.sd_vbi_index,SD);
            if(rv !=OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to setup VBI Device");
            }
            else
            {
                rv = SHIMControlVBIDevice(g_SHIM_denc.sd_vbi_index,SD);
                if(rv !=OK)
                {
                   DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to enable control VBI Device");
                }
            }
        }
        if(HdiStatus == OK)
        {
            HdiStatus = SHIM_BLENDER_GetSDBlenderID(&ucBlenderId);
            if(HdiStatus !=OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to get Blender Id");
            }
            else
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"SD Blender Id :%u",ucBlenderId);
                if(allow_625 && ( g_SHIM_denc.sd_resolution.height ==576))
                {
                    g_SHIM_denc.sd_resolution.width=pDimension.width=720;
                    g_SHIM_denc.sd_resolution.height=pDimension.height=576;
                    HdiStatus=VoBlenderSetCanvasDimensions(ucBlenderId, &pDimension,&scan_param);
                }
                else if((!allow_625) && (g_SHIM_denc.sd_resolution.height ==480))
                {
                    g_SHIM_denc.sd_resolution.width=pDimension.width=720;
                    g_SHIM_denc.sd_resolution.height=pDimension.height=480;
                    HdiStatus=VoBlenderSetCanvasDimensions(ucBlenderId, &pDimension,&scan_param);
                }
                else
                {
                    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"Denc configuration is same as before");
                }
            }
        }

        OSSemPost(video_mod_sem);
    }while(FALSE);
#else
    HdiStatus = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_DENC_SUPPORT */
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/* REVISIT  whether it should move to VBI MSRAM */
/******************************************************************************
 * Function    :  HDIEnableVideoUserDataXt
 * Description :  This routine makes the video decoding driver to start passing data embedded in the video ES to the core
 * Inputs      :  decoder       -> decoder identifier
 *                user_field    -> Identifies which of the user data fields is to be extracted
 *                pict_code_ext -> Indication flag whether picture_coding_extension() should be inclided or not with each transfer
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDIEnableVideoUserDataXt( DEVICE_NO decoder,
      VIDEO_USER_DATA user_field,
      BOOLEAN pict_code_ext
      )
{
    HDI_STATUS HdiStatus = OK;
    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERFACE_ENTRY,"For decoder :%d",decoder);

    do
    {
        if (user_field< VIDEO_USER_DATA_1 || user_field >VIDEO_USER_DATA_3)
        {
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
     
        H2CAV_EnableUserData(decoder,user_field,SHIM_CC_DATA_CONSUMER_CORE);
   }while(FALSE);

    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

HDI_STATUS HDIDisableVideoUserDataXt( DEVICE_NO decoder,
      VIDEO_USER_DATA user_field      )
{
    HDI_STATUS HdiStatus = OK;

    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERFACE_ENTRY,"For decoder :%d",decoder);
    
    do
    {
        if (user_field< VIDEO_USER_DATA_1 || user_field >VIDEO_USER_DATA_3)
        {
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
     
        H2CAV_DisableUserData(decoder,user_field,SHIM_CC_DATA_CONSUMER_CORE);

    }while(FALSE);

    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  HDISHIM_ConfigureDencOutput
 * Description :  This allows the core to configure composite output
 * Inputs      :  enable   -> enable or disable denc output
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_ConfigureDencOutput(BOOLEAN enable)
{
    HDI_STATUS HdiStatus = OK;
    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"");

#ifdef SHIM_DENC_SUPPORT
    if(enable == FALSE)
    {
        if(g_SHIM_denc.denc_state != DENC_CLOSED)
        {
            /*close the DENC device*/
            HdiStatus = SHIM_DENC_DeInit();
            if(HdiStatus != OK )
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"*E*, SHIM_DENC_DeInit failed, HdiStatus = %u ", HdiStatus);
            }
        }
        else
        {
            DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH," Denc already closed");
        }
    }
    else
    {
        if(g_SHIM_denc.denc_state == DENC_CLOSED)
        {
            HdiStatus = SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);
            if(HdiStatus != OK)
            {
                DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"*E*, SHIM_DENC_Setup failed, HdiStatus = %u", HdiStatus);
            }
        }
    }
#else
    HdiStatus = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_DENC_SUPPORT */

    DENC_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

#ifdef SHIM_DENC_MACROVISION
/* Obsolete - REVISIT MSRAM*/
/******************************************************************************
 * Function    :  HDISetAntiTapingParams
 * Description :  This allows the core to modify parameters used by the anti-taping mechanism.
 * Inputs      :  anti_taping_p -> Structure containing anti-taping parameters to be used
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISetAntiTapingParams(ANTI_TAPING_PARAMS* anti_taping_p)
{
    HDI_STATUS HdiStatus = OK;

    DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_INTERFACE_ENTRY,"");

    if((HdiStatus = HDISetAnalogueCopyProtectionXt(DEC_0, SD, anti_taping_p))!=OK)
    {
        DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_ERROR," Failed to set parameters for analog copy protection mechanism");
    }

    DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  HDISetAnalogueCopyProtectionXt
 * Description :  This allows the core to modify parameters used by the analog copy protection mechanism for the specified decoder and port.
 * Inputs      :  decoder       -> decoder identifier (device Id of A/V decoder)
 *                port          -> port Identifier (Intended Physical output)
 *                anti_taping_p -> Structure containing anti-taping parameters to be used
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISetAnalogueCopyProtectionXt( DEVICE_NO decoder,
      AV_PORT port,
      ANTI_TAPING_PARAMS *anti_taping_p
      )
{
    HDI_STATUS HdiStatus = OK;
    UBYTE err;

    DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_INTERFACE_ENTRY,"For decoder =%d port=%d macrovision=%d",decoder,port,anti_taping_p->anti_taping_id);

    do
    {
        /* do parameter checking here */
        if (anti_taping_p == NULL)
        {
            DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_ERROR,"Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        if(!IS_ANALOG_PORT(port))
        {
            DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_ERROR,"PORT Error");
            HdiStatus = PORT_ERROR;
            break;
        }

        /* insert CDI stuff here */
        if( anti_taping_p->anti_taping_id != MACROVISION_V7)  //BCM doesnot support MACROVISION_V6
        {
            DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_ERROR,"hardware restricrtion");
            HdiStatus = HARDWARE_RESTRICTION;
            break;
        }

        OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_DEBUG_HIGH," failed to acquire semaphore");
            HdiStatus=NOT_OK;
            break;
        }

        memcpy(&g_SHIM_denc.anti_taping_p,anti_taping_p,sizeof(ANTI_TAPING_PARAMS));
        g_overrideMacrovision = TRUE;
        OSSemPost(video_mod_sem);
    }while(FALSE);

    DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/* Obsolete - REVISIT MSRAM*/
/******************************************************************************
 * Function    :  HDIPreventTaping
 * Description :  This allows the core to control the anti-taping mechanism.
 * Inputs      :  taping_prevented ->Indicates whether or not anti-taping should be enabled
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDIPreventTaping(BOOLEAN taping_prevented)
{
    HDI_STATUS HdiStatus = OK;

    DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_INTERFACE_ENTRY,"For taping_prevented=%d",taping_prevented);

    if((HdiStatus = HDIPreventTapingXt(DEC_0, SD, taping_prevented))!=OK)
    {
        DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_ERROR,"Failed to set Taping_prevented control");
    }

    DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  HDIPreventTapingXt
 * Description :  This allows the core to control the anti-taping mechanism for the specified decoder and port.
 * Inputs      :  decoder          -> decoder identifier (device Id of A/V decoder)
 *                port             -> port Identifier (Intended Physical output)
 *                taping_prevented ->Indicates whether or not anti-taping should be enabled
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDIPreventTapingXt ( DEVICE_NO decoder,
      AV_PORT port,
      BOOLEAN taping_prevented
      )
{
    HDI_STATUS HdiStatus = OK;
   UBYTE err;

   DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_INTERFACE_ENTRY,"decoder[%d] Port[%d] Taping_prevented[%d]",decoder, port,taping_prevented);
   
   OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
   if(err!=OS_NO_ERR)
   {
         DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_DEBUG_HIGH,"Failed to acquire semaphore");
         return NOT_OK;
   }

    HdiStatus = SHIM_DENC_Macrovision_Control(decoder, port, taping_prevented);

    OSSemPost(video_mod_sem);   
    DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_DENC_Macrovision_Control
 * Description :  This allows the core to control the macrovision mechanism for the specified decoder and port.
 * Inputs      :  decoder          -> decoder identifier (device Id of A/V decoder)
 *                port             -> port Identifier (Intended Physical output)
 *                taping_prevented ->Indicates whether or not macrovision should be enabled
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_DENC_Macrovision_Control ( DEVICE_NO decoder,
      AV_PORT port,
      BOOLEAN taping_prevented
      )
{
    HDI_STATUS HdiStatus = OK;
    int rv;

    DencMacrovisionWaveformOverride mvWaveform;
    int mvControl = 0; /* Keep default as disable */

    DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_INTERFACE_ENTRY,"For taping_prevented=%d",taping_prevented);

    do
    {
        if(!IS_BOOL(taping_prevented))
        {
            DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_ERROR,"Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        if(!IS_ANALOG_PORT(port))
        {
            DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_ERROR,"Port Error");
            HdiStatus = PORT_ERROR;
            break;
        }

        if(port == YPrPb
#ifndef ASPECT_RATIO_REFACTORING
          &&  (SHIM_GetYPrPbPortConfiguration () != SHIM_HD_YUV_COMPONENT)
#endif /*ASPECT_RATIO_REFACTORING*/
        )
        {
            DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_ERROR,"Anti-taping(MACROVISION) mechanism will be controlled through SD port ");
            HdiStatus=OK;
            break;
        }

        if(DENC_FEATURE_OVERRIDE_MACROVISION_EX & g_SHIM_denc.caps.features)
        {
            /*check if core has set any waveform recently through analoguecopyprotection
                call
                If we have to override the macrovision
                we can set the data from ourside. */
            if(TRUE == g_overrideMacrovision)
            {
                if(g_SHIM_denc.anti_taping_p.anti_taping_id == MACROVISION_V6)
                {
                    mvWaveform.waveform.version= DENC_MACROVISION_VERSION_6_1;
                    mvWaveform.waveform.length = MACROVISION_V6_SIZE-1;  //cdi spec says lenght should be 14 for 6.1 macrovision
                    mvWaveform.waveform.data = g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_6;
                }
                else
                {
                    mvWaveform.waveform.version = DENC_MACROVISION_VERSION_7_01;
                    mvWaveform.waveform.length = MACROVISION_V7_SIZE;
                    mvWaveform.waveform.data = g_SHIM_denc.anti_taping_p.parameters.macrovision_data_version_7;
                }
                /* Set the PAL Standard */
                mvWaveform.cvbsStandards= DENC_STANDARD_PAL_M;
                rv =DENC_MACROVISION_IOCTL(g_SHIM_denc.fd, DENC_MACROVISION_OVERRIDE, &mvWaveform);
                if(rv == -1)
                {
                    DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_ERROR,"DENC_MACROVISION_OVERRIDE ioctl failed,:Error message :%s (error no = %d)",strerror(errno),errno);
                    HdiStatus = NOT_OK;
                }
            }
            else
            {
                DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_DEBUG_HIGH,"Though override is supported by Drivers,we still use driver's default waveform");
            }
        }

        if(taping_prevented == TRUE)
        {
            mvControl = 1;
            g_SHIM_denc.bIsMacroVisionSet = TRUE;/*set the flag  to use it after coming out of standby*/
        }
        else
        {
            g_SHIM_denc.bIsMacroVisionSet = FALSE; /*set the flag  to use it after coming out of standby*/
        }

#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
        if( (g_SHIM_denc.caps.macrovisionVersion != MACROVISION_NOT_SUPPORTED) &&
            (g_SHIM_denc.bIsMacroVisionSet == TRUE) )
#endif
        {
            rv =DENC_MACROVISION_IOCTL(g_SHIM_denc.fd, DENC_MACROVISION_CONTROL,mvControl);
            if(rv == -1)
            {
                DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_ERROR,"DENC_MACROVISION_CONTROL ioctl failed,  :Error message :%s (error no = %d)",strerror(errno),errno);
                HdiStatus = NOT_OK;
            }
            else
            {
                DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_DEBUG_HIGH,"Applied macrovision successfully with control %d",mvControl);
            }
        }
    }while(FALSE);

    DENC_DBG(FEATURE_DENC_MACROVISION,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

#endif /* SHIM_DENC_MACROVISION */
