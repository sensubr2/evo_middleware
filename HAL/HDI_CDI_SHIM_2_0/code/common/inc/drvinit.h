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
*  File Name           :  drvinit.h
*  Author              :  Nigel Parsons
*  Originated          :  5/1/5
*
*  Description         :  Header file for HDI driver initialization details
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:13:52  $
*
******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00751789:PNP Refactoring and  eSATA interface support--v1.49
CQ=>ULive00796487:Changing the HOTPLUG helper priority from 0 to 14 --v1.70
CQ=>ULive00868874 - CLONE of 796218: Clone of 796196: [LIVE]- Delay in display of EBU subtitles are observed during Live viewing v1.78
CQ=>ULive00571323 - Dual SPDIF implementation will not work if spdifID = 1 is returned from ioctl_HDMI_GET_CONNECTION_IDS v1.89 
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01486161 - Request add the support for the Evolution Gaming Profile(EGP) on android platform CI_286 
CQ=>ULive01493264 - Request to add the RTC Device API in the SHIM - CI_297
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_510
*/

#ifndef DRVINIT_H_INCLUDED
#define DRVINIT_H_INCLUDED

#include <stdint.h>

#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdivideo.h" /* to get VIDEO_STATUS (typedef) for getVideoStatus() */

#ifdef __ANDROID__
#include "shim_android_if.h"
#endif

/* define device pathnames */
#define DRIVER_BASE             "/dev/nds/"
#define AV_OUTPUT_0             DRIVER_BASE"avoutput0/"
#define DIGITAL_OUTPUT_0        DRIVER_BASE"digitaloutput0/"

/* CONTIGUOUS MEMORY devices */
#define CONTIGUOUS_MEM_DEVICE_X DRIVER_BASE"contiguousmemory"

/* NVRAM devices */
#define NVRAM_DEVICE            DRIVER_BASE"nvram0"

/* Demux devices */
#define DEMUX_DEVICE_NAME       DRIVER_BASE"demux"
#define TS_CHANNEL              "/tschannel"
#define TPID_FILTER             "/tpidfilter"
#define CLOCK_FILTER            "/clockfilter"
#define ES_FILTER               "/elementaryfilter"
#define SECT_FILTER             "/sectionfilter"
#define DSS_FRAME_FILTER        "/framefilter"
#define CONTROL                 "/control"
#define CWP_FILTER              "/cwpfilter"
#define CAP_FILTER              "/icamemm"
#define PIP_FILTER              "/pipfilter"
#define A3ECM_FILTER            "/a3ecmfilter"
#define DESCRAMBLER             "/descrambler"
#define REMUX                   "/remux"
#define RASP                    "/rasp"
#define ECM_CORRUPTOR           "/ecmcorruptor"
#define CHUNK_INPUT             "/chunkinput"
#define OUTPUT_DEVICE        "/output"
#define DVBCI_CONTROLLER_DEVICE DRIVER_BASE"dvbcicontroller"

/* SSCRAM devices */
#define SSCRAM_DEVICE_NAME      DRIVER_BASE"secondaryscrambling"
#define SSCRAM_CONTROL          "/control"
#define SSCRAM_CHANNEL          "/channel"

/*NPPROBLEM - some hard coding here - maybe not a problem */
#define PRIMARY_TS_CHANNEL      (0)
#define PRIMARY_CLOCK_FILTER    (0)
#define VIDEO_CHANNEL           (0)
#define AUDIO_CHANNEL           (1)
/*NPPROBLEM - jethead drivers require seperate TPID filter for clock. Sould be able to share video tpid filter */
#define CLOCK_CHANNEL           (2)
#define PRIMARY_DECODER         (0)

/* Smartcard devices */
#define SC_DEVICE_X             DRIVER_BASE"screader"

/* Video Output devices */
#define SURFACE_DEVICE_X        DRIVER_BASE"surface"
#define VIEWPORT_DEVICE_X        DRIVER_BASE"viewport"

#define BLENDER_DEVICE_X        DRIVER_BASE"blender"
#define DENC_DEVICE             AV_OUTPUT_0"denc0"
#define HDDAC_DEVICE            AV_OUTPUT_0"hddac0"
#define CVBSCINCH_DEVICE        AV_OUTPUT_0"cvbscinch0"
#define SVIDEO_DEVICE           AV_OUTPUT_0"ushiden0"
#define YUVCINCH_DEVICE         AV_OUTPUT_0"componentcinch0"
#define STEREOCINCH_DEVICE      AV_OUTPUT_0"stereoaudiocinch0"
#define AVMIXER_DEVICE          AV_OUTPUT_0"avmixer0"
#define HDMI_DEVICE             DIGITAL_OUTPUT_0"hdmi"
#define HDMI_OUTLET				DIGITAL_OUTPUT_0"hdmioutlet"

#define SPDIFCINCH_DEVICE		DIGITAL_OUTPUT_0"spdifcinch0"
#define TOSLINK_DEVICE		DIGITAL_OUTPUT_0"toslink0"
/* (OSD Graphical) Blitter devices */
#define BLITTER_DEVICE          DRIVER_BASE"blitter"


#define PRIMARY_AUDIO_MIXER_ID 0 /*Mixer device used for normal live*/

/* Audio Output devices */
#define AUDIO_MIXER_DEVICE      DRIVER_BASE"audiomixer0"
#define AUDIO_MIXER_DEVICE_BASE      DRIVER_BASE"audiomixer"
#define AUDIO_POST_PROCESSOR_DEVICE DRIVER_BASE"audiopostprocessor0"
#define AUDIO_OUTPUT_DEVICE     AV_OUTPUT_0"audiooutput0"
#define SPDIF_DEVICE            DIGITAL_OUTPUT_0"spdifformatter"
#define SPDIF_DEVICE_0            DIGITAL_OUTPUT_0"spdifformatter0"
#define SPDIF_DEVICE_1            DIGITAL_OUTPUT_0"spdifformatter1"

/* User IO devices */
#define USER_IN_FP              DRIVER_BASE"userinputfp"
#define USER_IN_REMOTE          DRIVER_BASE"userinputremote"
#define USER_IN_KEYBOARD        DRIVER_BASE"userinputkeyboard0"
#define FP_INDICATOR_DEVICE     DRIVER_BASE"fpindicator"
#define FP_SEGMENT_DEVICE_X     DRIVER_BASE"fpsegmenteddisplay"
#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
#define SWITCH_DEVICE 			DRIVER_BASE"switch0"
#endif
/* RS232 devices */
#define SERIAL_DEVICE_X         DRIVER_BASE"serial"
#define SCART_DEVICE_X           AV_OUTPUT_0"scart" 
#define RFMOD_DEVICE 		"/dev/nds/avoutput0/remod"

/* Decoder devices */
#define AUDIO_DECODER_DEVICE_X  DRIVER_BASE"audiodecoder"
#define VIDEO_DECODER_DEVICE_X  DRIVER_BASE"videodecoder"

/*Encoder Devices*/
#define VIDEO_ENCODER_DEVICE_X  DRIVER_BASE"videoencoder"
#define VIDEOENCODER_BASE_LENGTH    21

#define AUDIO_ENCODER_DEVICE_X  DRIVER_BASE"audioencoder"
#define AUDIOENCODER_BASE_LENGTH    21

/*Muxer*/
#define MUXER_DEVICE_X  DRIVER_BASE"muxer"
#define MUXER_BASE_LENGTH    14

/*Transcodeoutput buffer*/
#define TRANSCODE_OUTPUT_DEVICE_X  DRIVER_BASE"transcodeoutput"

#ifdef CDI_ISSUE_10_SUPPORT
#define PCM_PLAYER_DEVICE_X        DRIVER_BASE"pcmplayer"
#define VBI_DEVICE                      AV_OUTPUT_0"vbi"
#endif
#define IFRAME_DECODER_DEVICE_X DRIVER_BASE"iframedecoder"
#define CLOCKSYNC_DEVICE_X      DRIVER_BASE"clocksync"
#define MASTER_CLOCK_DEVICE_X      DRIVER_BASE"masterclock"

/* Frontend devices */
#define TUNER_DEVICE_NAME       DRIVER_BASE"tuner"
#define LNB_DEVICE_NAME         DRIVER_BASE"lnb"

/* Environment Control devices */
#define RESET_CONTROL_DEVICE    DRIVER_BASE"resetcontrol" /* stb reset & watchdog */
#define TEMP_SENSOR_DEVICE      DRIVER_BASE"temperaturesensors"

#ifdef __ANDROID__
#define RTC_DEVICE 		        "/dev/alarm"
#else
#define RTC_DEVICE              DRIVER_BASE"rtc"
#endif

#define MODEM_DEVICE		DRIVER_BASE"modem"
#ifdef VERSION_INFO_SUPPORTED	 
	#define VERSION_INFO_DEVICE     DRIVER_BASE"versioninformation"
#endif
#ifdef SHIM_ENABLE_BSLCOMM_DEVICE_SUPPORT
    #define BSLCOMM_FILENAME  DRIVER_BASE"bslcomm"
#endif

#define IP_FRONT_END	DRIVER_BASE"ipfrontend"
#define IP_DATAGRAM	DRIVER_BASE"ipdatagramreader"

/* ES Processing device */
#ifdef FEATURE_HWESP
#define ESPROCESSOR_DEVICE_X  DRIVER_BASE"esprocessor"
#endif /* FEATURE_HWESP */

/* Constants used by the drivers */
#define AUDIO_DECODER       (1)
#define VIDEO_DECODER       (2)
#define IFRAME_DECODER      (3)

#define SHIM_POLL_RE_START          "Re-Start"
#define SHIM_POLL_SUSPEND           "Suspend"
#define SHIM_POLL_BT_DEVICE         "BTDevice"
#define SHIM_POLL_FIFO_BUF_MAX       12
#define SHIM_POLL_RESET_RF_DEVICE          "ResetRF"
#define SHIM_POLL_RESET_RF_DEVICE_FACTORY "ResetRFFact"


typedef enum
{
    POLL_NORMAL,    
    POLL_SUSPEND, 
}SHIM_POLL_MODE;

#if 0
typedef HDI_STATUS (*InitFunc_t)(void);
typedef HDI_STATUS (*SetOpModeFunc_t)(OPERATING_MODES);
#endif

/* declare driver init functions here */
extern HDI_STATUS NvramInit(void);
extern HDI_STATUS VOInit(void);
extern HDI_STATUS AOInit(void);
extern HDI_STATUS OSDInit(void);
extern HDI_STATUS UIOInit(void);
extern HDI_STATUS DecodersInit(void);
extern HDI_STATUS FrontEndInit(void);
extern HDI_STATUS IPFrontEndInit(void);
extern HDI_STATUS DemuxInit(void);
extern HDI_STATUS Initialise_T282(void);
extern HDI_STATUS Start_T282(void);
extern HDI_STATUS RS232Init(void);
extern HDI_STATUS SystemInit(void);
extern HDI_STATUS SCARTInit(void);
extern HDI_STATUS modemInit(void);
extern HDI_STATUS BslcommInit(void);

extern HDI_STATUS AOSetOpMode(OPERATING_MODES mode);
extern HDI_STATUS VOSetOpMode(OPERATING_MODES mode);

/* driver uCos tasks */
#define K                   (1024)

#define SECTION_PRIORITY    (48)
#define SECTION_STACK_SIZE  (2*K)

#define PES_DATA_PRIORITY       (130)
#define PES_DATA_STACK_SIZE   (2*K)

#define CWP_PRIORITY        (49)
#define CWP_STACK_SIZE      (2*K)

#define CAP_PRIORITY        (50)
#define CAP_STACK_SIZE      (2*K)

#define LED_RING_PRIORITY   (51)
#define LED_RING_STACK_SIZE (2*K)

#define SAT_FE_PRIORITY      (123)
#define SAT_FE_STACK_SIZE    (2*K)

#define HYBRID_FE_PRIORITY      (123)
#define HYBRID_FE_STACK_SIZE    (2*K)
#define CABLE_FE_PRIORITY      (123)
#define CABLE_FE_STACK_SIZE    (2*K)
#if defined(IP_FRONTEND_SUPPORTED) || defined(ETH_STATUS_NOTIFICATION)
#define IP_FE_PRIORITY      (157)
#define IP_FE_STACK_SIZE    (2*K)
#endif /* IP_FRONTEND_SUPPORTED || ETH_STATUS_NOTIFICATION */

/* These priorities are Not being used 
#define DEMUX_PRIORITY      (180)
#define DEMUX_STACK_SIZE    (2*K)
*/

#ifdef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED
#define TEMP_SENSOR_PRIORITY (125)
#define TEMP_SENSOR_STACK_SIZE (2*K)
#endif

#define DECODER_PRIORITY    (181)
#define DECODER_STACK_SIZE  (2*K)

#define OSD_PRIORITY        (182)
#define OSD_STACK_SIZE      (2*K)

#define USRKEY_PRIORITY     (183) /* Front Panel */
#define USRKEY_STACK_SIZE   (2*K)

#define FP_LED_PRIORITY     (183) /* Front Panel */
#define FP_LED_STACK_SIZE   (2*K)

#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT

#define SWITCH_PRIORITY     (185) 
#define SWITCH_STACK_SIZE   (2*K)

#endif

#if defined(SHIM_USB_HOTPLUG_SUPPORT)|| defined(SHIM_ESATA_SUPPORT) ||defined(SHIM_CONFIG_WIFI_SUPPORT) ||defined(SHIM_CONFIG_SERIAL_SUPPORT) || defined (SHIM_USB_MODEM_SUPPORT) || defined (SHIM_CONFIG_RS232_SUPPORTED)
#define USB_HELPER_CLIENT_PRIORITY  (232)
#define USB_HELPER_CLIENT_STACK_SIZE (2*K)
#define USB_HOTPLUG_HELPER_DEVICE_PRIORITY   (14) /*HOTPLUG helper POSIX priority*/
#define USB_HELPER_DEVICE_PRIORITY     (0)/*USB helper POSIX priority,currently USB helper is not using the priority,need to revisit when helper uses this */
#define USB_MSD_TEST_PRIORITY       (233)
#define USB_MSD_TEST_STACK_SIZE     (2*K)
#endif

#ifdef SHIM_USB_TUNER_SUPPORT
/*This is a posix priority and should be as high as possible since tuner data should be of higher priority*/
#define USB_TUNER_HELPER_PRIORITY (95)
#endif /* SHIM_USB_TUNER_SUPPORT */

#define MODEM_PRIORITY    (234)
#define MODEM_STACK_SIZE  (2*K)
#define IFRAME_PRIORITY     (235)
#define IFRAME_STACK_SIZE   (2*K)

#ifdef HDREADY_HDMI
#define HDMI_TASK_PRIORITY     (236)
#define HDMI_TASK_STACK_SIZE   (2*K)
#else
#define HDMI_TASK_PRIORITY		(180)
#define HDMI_TASK_STACK_SIZE   	(2*K)
#endif 

#ifdef SHIM_ENABLE_PCM_MIXING
#define PCM_WRITER_PRIORITY    (239)
#define PCM_WRITER_STACK_SIZE  (2*K)
#endif
/*satish priority yet to be decided*/
/*****VBI**********/
#ifndef SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL
#define MAX_FRAMES 50
#else
#define MAX_FRAMES 200
#endif/*SHIM_WORKAROUND_SKIP_VBI_INSERTION_ON_VBIFRAME_Q_FULL*/
#define MAX_NO_VBI_LINES 35        /*32+1*/
#define MAX_BYTES_IN_LINE 50     /*50*/
#define VBI_NULL_LINE 0

#define FIRST_TTX_ODD_LINE 7
#define LAST_TTX_ODD_LINE 22
#define FIRST_TTX_EVEN_LINE 320
#define LAST_TTX_EVEN_LINE 335
#define NO_TTX_LINES 32	
 
#define VBI_INSERT_PRIORITY (94)
#define VBI_INSERT_STACK_SIZE   (4*K)


#define RS232_PRIORITY      (237)
#define RS232_STACK_SIZE    (2*K)

#define SC_PRIORITY         (238)
#define SC_STACK_SIZE       (2*K)


#endif /* DRVINIT_H_INCLUDED */

