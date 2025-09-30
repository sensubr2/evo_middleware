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
*  Project Name        :  SHIM
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  swconfig.h
*  
*  Description         :  Header file for configurable parameters
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   MAR 11 2008 19:35:54  $
*
******************************************************************************/
/*
CQ=>ULive00778031:PNP notification to CORE called multiple times from SHIM for Unsupported PNP device--v1.56
CQ=>ULive00781517:Video loss is observed during the playback of the recording of the blocked service (SD FTA service with subtitle) on Dogan HDPVR -v1.59
CQ=>ULive00792057-[SHIM2.0] Request for default sw configuration for PVR and zapper projects regarding number of IP frontend(s) -v1.65
CQ=>ULive00868874 - CLONE of 796218: Clone of 796196: [LIVE]- Delay in display of EBU subtitles are observed during Live viewing v1.78
CQ=>ULive00962805-Enhance the Multiple VBI Device configuration support for SD and component (SD or HD) ports v2.03
CQ=>ULive01262065 - No A/V on HDMI Port - v2.69
CQ=>ULive01503793-SHIM Configuration for reference platforms- CI_316
CQ=>ULive01711422 - Support the PAL_M and the IOCTL (VIDEO_DECODER_SET_STREAM_MODE) for issue18 above drivers vCI_318
*/

#ifndef SHIM_SW_CONFIG_H
#define SHIM_SW_CONFIG_H


#define AUDIO_MAX_LEVEL                 0
#define AUDIO_MIN_LEVEL                 -31



#define NVRAM_SIZE                      0x2000

#define NUM_DIGITS                      4
#define USER_IO_FILE_NAME               "/NDS/config/userIO.cfg"
#define MAX_RFMOD_DEVICES		 1
#define MAX_NO_IPFRONTEND_DEVICES	 1
#define MAX_OSD_LINES                   480
#define OSD_WIDTH                       720
#define MAX_OSD_COLOURS                 256

#define MIN_SPEED                      -32000
#define MAX_SPEED                       32000


#define TV_SCART                        0
#define VCR_SCART                       1

#define MAX_NUM_VIEWPORT                (4) 
#define MAX_NUM_BLENDERS                (2)
#define MAX_NUM_SURFACES                (6)
#define VIDEO_SURFACE_ID_1               1

#define MAX_SD_RESOLUTION_WIDTH         (720)
#define MAX_PAL_RESOLUTION_HEIGHT       (576)
#define MAX_NTSC_RESOLUTION_HEIGHT      (480)
#define MAX_HD_RESOLUTION_WIDTH         (1920)
#define MAX_HD_RESOLUTION_HEIGHT        (1080)

#define HDMI_STANDARD                   HD_STANDARD_1920x1080_I_5994

#define MAX_NO_VBI_LINES                35
#define MAX_BYTES_IN_LINE               50
#define VBI_NULL_LINE                   0
#define FIRST_TTX_ODD_LINE              7
#define LAST_TTX_ODD_LINE               22
#define FIRST_TTX_EVEN_LINE             320
#define LAST_TTX_EVEN_LINE              335
#define NO_TTX_LINES                    32

#define HDI_BCA_FAKE_IDS                0
#define HDI_BCA_MANUFACTURER_ID         1
#define HDI_BCA_MODEL_ID                2
#define HDI_BCA_HARDWARE_ID             3
#define HDI_BCA_VERSION_NO              4
#define HDI_BCA_CA_IDENT_NO             5
#define HDI_BCA_RELEASE_NO              6
#define HDI_BCA_BROADCASTER             7

#define MAX_NUM_REMUXES                 0
#define MAX_OUTPUT_DEVICE               0
#define MAX_RASP_DEVICE                 0
#define MAX_PALYBACK                    0
#define MAX_RECORD_ITEMS                0

#define DEFAULT_LNB_BAND                LNB_TONE_NONE 
#define DEFAULT_LNB_POLARISATION        LNB_VOLTAGE_13V

#define MAX_NUM_AV_DECODERS             (1)
#define MAX_NO_AUDIO_DECODER            (1)
#define MAX_NO_VIDEO_DECODER            (1)
#define MAX_NO_IFRAME_DECODER           (1)
#define MAX_NUM_CLOCKSYNCS              (1)
#define MAX_NO_PCM_PLAYER               (1)

#ifdef DENC_STANDARD_NTSC_SUPPORT
#define DENC_STANDARD                   DENC_STANDARD_NTSC_M
#define DENC_RESOLUTION_WIDTH           MAX_SD_RESOLUTION_WIDTH
#define DENC_RESOLUTION_HEIGHT          MAX_NTSC_RESOLUTION_HEIGHT
#define HDMI_RESOLUTION                 HD_STANDARD_1920x1080_I_5994
#elif defined (DENC_STANDARD_PAL_M_SUPPORT)
#define DENC_STANDARD                   	  DENC_STANDARD_PAL_M
#define DENC_RESOLUTION_WIDTH         MAX_SD_RESOLUTION_WIDTH
#define DENC_RESOLUTION_HEIGHT        MAX_NTSC_RESOLUTION_HEIGHT
#define HDMI_RESOLUTION                 	  HD_STANDARD_1920x1080_I_5994
#else
#define DENC_STANDARD                   DENC_STANDARD_PAL_BDGHI
#define DENC_RESOLUTION_WIDTH           MAX_SD_RESOLUTION_WIDTH
#define DENC_RESOLUTION_HEIGHT          MAX_PAL_RESOLUTION_HEIGHT
#endif
#define DENC_TELETEXT_STANDARD          VBI_TTX_STANDARD_B
#define SHIM_DENC_SD_INPUT_INDEX        (1)
#define SHIM_DENC_HD_INPUT_INDEX        (0)


#define AUDIO_MIXER_SUPPORTED 
#define AUDIO_OUT_PUT_SUPPORTED 
/* FILL_MEMORY_ON_INIT 
*/
/* TEST_MEMORY_ON_ALLOCATION 
*/
/* HDI_TT 
*/
/* HDI2MS_LOCK_DEBUG
*/
/*PCM_PLAYER=PCM_PLAYER
*/
/* POLL_CDI_PROXY
*/
#define SHIM_ASPECT_RATIO_SUPPORT 
#define SHIM_AV_OUTLET_SUPPORT 
#define SHIM_AVMIXER_SUPPORT 
#define SHIM_BLENDER_SUPPORT 
#define SHIM_DENC_SUPPORT 
#define SHIM_DIGITAL_OUTLET_SUPPORT 
/* HDMI */
#define SHIM_HDMI_SUPPORT
#define HDMI_OUTLET_PRESENT
#define SHIM_HDMI_HDCP_SUPPORT
/*Uncomment the following for HDCP v1.1 support (PJ link integrity)*/
/*#define SHIM_HDMI_HDCP_ENCRYPTION_CONTROL*/
/*commenting the above macro as we are not using pj link integrity currently*/


/*SHIM_HDMI_DEVICE_DEBUG
*/
/*SHIM_HDMI_EEDID_PRINT
*/
#define SHIM_HDMI_HDCP_CONTROL_WITH_CCI 
/*SHIM_HDMI_STANDBY_HDCP_CONTROL 
*/
#define SHIM_HDMI_STANDBY_SUPPORTED 
/*SHIM_HDMI_SUPPORTED_SINKS
*/

#define SHIM_SURFACE_SUPPORT 
#define SHIM_VIDEOOUT_SUPPORT
#define SHIM_VIEWPORT_SUPPORT 
/*TESTING_RS232_HDI2CDI
*/
/*SAMSUNG_ZAPPER
*/
/*ADB_ZAPPER
*/
/*ASTER_ZAPPER
*/

#define FLASH_SUPPORTED FLASH_SUPPORTED
#define FLASH_ACTIVE FLASH_ACTIVE

#define SYSTEM_SUPPORTED SYSTEM_SUPPORTED
#define SYSTEM_ACTIVE SYSTEM_ACTIVE

#define NVRAM_SUPPORTED NVRAM_SUPPORTED
#define NVRAM_ACTIVE NVRAM_ACTIVE

#define HSDAT_SUPPORTED HSDAT_SUPPORTED
#define HSDAT_ACTIVE HSDAT_ACTIVE

#define OSD_SUPPORTED OSD_SUPPORTED
#define OSD_ACTIVE OSD_ACTIVE

#define STILL_SUPPORTED STILL_SUPPORTED
#define STILL_ACTIVE STILL_ACTIVE

#define RS232_SUPPORTED RS232_SUPPORTED
#define RS232_ACTIVE RS232_ACTIVE

#define QCT_SUPPORTED QCT_SUPPORTED
#define QCT_ACTIVE QCT_ACTIVE

#define PLAY_RECORD_SUPPORTED 
#define PLAY_RECORD_ACTIVE 

#define KERNEL_SUPPORT_SUPPORTED 
#define KERNEL_SUPPORT_ACTIVE 

#ifdef SHIM_CONFIG_REFERENCE_BUILD
#define HDI_FILE_NVRAM
#undef PSTN_MODEM_SUPPORT
#undef BOOTUP_STANDBY_LED_NOTIFICATION
#endif /* SHIM_CONFIG_REFERENCE_BUILD */

#endif /* SHIM_SW_CONFIG_H */

