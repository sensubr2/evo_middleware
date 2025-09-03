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
 *  File Name           :  shim_debug.c
 *  Author              :  Vijay Chundury
 *  Originated          :  02/09/2008
 *
 *  Description         :  Header file for hdi2cdi debug macros
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Sridhar Gaddam  $$Date:   Sep  2 2008 14:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00644005 - Feature diversity for DVBCI  - v1.18
CQ=>ULive00675792->D2D (Debug to Disk) support in SHIM is not available v1.27
CQ=>ULive00665799:Feature Diversity in PES -v1.29
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00794411- Extending SHIM2 Runtime support for UCOS Wrapper v1.67
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.86 - Addressed compilation issues
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive01138559 - Contig mem logs could not be enabled from SHIM debug infrastructure v2.49
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01138559- Contig mem logs could not be enabled from SHIM debug infrastructure v2.55
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63,v2.66
CQ=>ULive01124747- SHIM 2.0 changes for PANORAMA 2.68
CQ=>ULive01276072 - Interface shall be provided in SHIM so that graphics component shall monitor the debug configuration file v2.88
Fixed STBS compilation error - v2.91
CQ=>ULive01294022 - Xdebug support of Open, Close and IOCTL for SHIM subcomponents - vCI_230
Fixed the issue in Update_RegisteredDebugConfigStatus to support debug for STBS - vCI_233
CQ=> ULive01293721-Common device configuration file for UPnP devices & internal devices v3.17_CI254
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
CQ=>ULive01492907 - unable to get  debug SHIM LOGS when we able at run time - CI_295
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01752408 - The SHIM logs shall print the task id of the calling task along with the debug prints CI_389
CQ=>ULive01475538- FDT support in SHIM (updates only). CI_412
CQ=> ULive01738313 - Watermarking feature support - CI_0427
*/
#include <stdio.h>     /* To remove error C2183 ( STBS - win32 compiler): translation unit is empty (preprocessor generating empty file) */

#include <unistd.h>
#include <stdbool.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#ifndef STBS
#include <sys/ioctl.h>
#endif
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include "xtvtypes_new_xi64.h"
#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "hdicore.h"
#include "cdi_proxy.h"
#include "shim_debug.h"

#if (defined SHIM_RUNTIME_DEBUG_SUPPORT) || (defined SHIM_COMPILE_TIME_DEBUG_SUPPORT)

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif


 #ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(DEBUG_SHIM)
XDEBUG_DEFINE_FILE("shim_debug.c", DEBUG_SHIM)
static const char *shim_ver = "DEBUG_SHIM 2.0";
#endif
#endif

#define isNumeric(x) ((x >= '0' && x <= '9') ? TRUE : FALSE)

#define SHIM_SPACE  ' '
#define SHIM_COMMA ','
#define SHIM_LOG_SEPERATOR  '-'
#define ROOT_COMPONENT -1
#define SHIM_MILLI_SECONDS_PER_SECOND  1000U
#define SHIM_NANO_SECONDS_PER_MILLI_SECOND 1000000U
#define SHIM_MAX_DEBUG_CFG_FILE_MONITOR 2
#define SHIM_DEBUG_POLL_TIME_IN_TICKS  500

#if (defined SHIM_RUNTIME_DEBUG_SUPPORT) || (defined SHIM_COMPILE_TIME_DEBUG_SUPPORT)
/**********************************************************
Local functions
********************************************************/


 #if defined  SHIM_RUNTIME_DEBUG_SUPPORT
static HDI_STATUS ReadDebug_Config(void);
static int SHIM_GetLogLevel (char **str);
static unsigned int parseDebugState(char *buf);
static int parseBufferForDebugToken(char *buf);
#endif

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
void UpdateDebugConfigStatus(void);



/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
/* Variables holding the debug state of various components in shim */

char shim_products[SHIM_MAX_PRODUCTS][10] = {"SHIM","UCOS","CDI_PROXY","CDIDB"};

/* This table is used to find the location of the lonely bit set in the number. i.e log x to the base 2, where x is a power of 2.
The assumption here is that only one bit is set for this number,
The algorithm needs to be changed if more than 1 bit is set */
const int SHIM_DeBruijnTable2[32] =
{
  0, 1, 28, 2, 29, 14, 24, 3, 30, 22, 20, 15, 25, 17, 4, 8,
  31, 27, 13, 23, 21, 19, 16, 7, 26, 12, 18, 6, 11, 5, 10, 9
};

/* String constants having the prefix for log levels */
char gc_Shim_log_strings[][8] = {"FATAL","ERROR","WARN","ENTRY","EXIT","DBG-H","MIL","DBG-M","RSVD1","DBG-L","RSVD2","ENTRY","EXIT","IOCTL","","RSVD4","OPEN","CLOSE"};

/* All the log levels are stored here. This cannot be static variable */
SHIM_DEBUG_LOGLEVEL gShimComponentDbgLoglevels[MAX_COMPONENTS] =
{
    DEFAULT_COMPONENT_TUNER_LOGLEVEL,
    DEFAULT_COMPONENT_IPFRONTEND_LOGLEVEL,
    DEFAULT_COMPONENT_CLOCKSYNC_LOGLEVEL,  // 2

    DEFAULT_MODEM_LOGLEVEL,
    DEFAULT_MODEM_CONFIG_LOGLEVEL,
    DEFAULT_MODEM_CALLBACK_LOGLEVEL,
    DEFAULT_MODEM_DATA_TRANSFER_LOGLEVEL,
    DEFAULT_MODEM_PARALLEL_INTRUSION_LOGLEVEL,
    DEFAULT_MODEM_CALLER_ID_LOGLEVEL,
    DEFAULT_MODEM_AT_CMDS_LOGLEVEL,
    DEFAULT_MODEM_REST_ALL_LOGLEVEL,  //10


    DEFAULT_AUDIODECODER_LOGLEVEL,
    DEFAULT_AUDIOENCODER_LOGLEVEL,

    DEFAULT_VIDEO_LOGLEVEL,
    DEFAULT_VIDEODECODER_LOGLEVEL,
    DEFAULT_VIDEOENCODER_LOGLEVEL,
    DEFAULT_CLOSED_CAPTION_LOGLEVEL,

    /* Demux features*/
    DEFAULT_DEMUX_LOGLEVEL,
    DEFAULT_DMX_CONFIG_LOGLEVEL,
    DEFAULT_DMX_TPID_LOGLEVEL,
    DEFAULT_DMX_ES_FILTER_LOGLEVEL,
    DEFAULT_DMX_CLOCK_FILTER_LOGLEVEL,
    DEFAULT_DMX_SECT_FILTER_LOGLEVEL,
    DEFAULT_DMX_TSCHANNEL_LOGLEVEL,
    DEFAULT_DMX_REST_ALL_LOGLEVEL,

    /* Pes Filter features */
    DEFAULT_PES_FILTER_LOGLEVEL,
    DEFAULT_PES_CONFIG_LOGLEVEL,
    DEFAULT_PES_PROCESS_LOGLEVEL,
    DEFAULT_PES_VBI_INSERTION_LOGLEVEL,  //28


    DEFAULT_USB_LOGLEVEL,

    /* Remux features supported by the debug infrastructure */
    DEFAULT_REMUX_LOGLEVEL,

   /*Muxer features*/
    DEFAULT_MUXER_LOGLEVEL,

    /* PVR features supported by the debug infrastructure*/
    DEFAULT_PVR_LOGLEVEL,
    DEFAULT_PVR_RECORD_LOGLEVEL,
    DEFAULT_PVR_PLAYBACK_LOGLEVEL,
    DEFAULT_PVR_CHUNK_INPUT_CONFIG_LOGLEVEL,
    DEFAULT_PVR_MS_INTERFACE_LOGS_LOGLEVEL,
    DEFAULT_PVR_REST_ALL_LOGLEVEL,  //37



    DEFAULT_MS_LOGLEVEL,
    DEFAULT_MEMORY_LOGLEVEL,

    /* Audio out */
    DEFAULT_AUDIOOUT_LOGLEVEL,
    DEFAULT_AUDIOOUT_AUDIO_ATTENUATION_LOGLEVEL,
    DEFAULT_AUDIOOUT_AUDIO_DELAY_LOGLEVEL,
    DEFAULT_AUDIOOUT_AUDIO_MUTE_LOGLEVEL,
    DEFAULT_AUDIOOUT_REST_ALL_LOGLEVEL,

    /* Digital Encoder */
    DEFAULT_DENC_LOGLEVEL,
    DEFAULT_DENC_CONFIG_LOGLEVEL,
    DEFAULT_DENC_MACROVISION_LOGLEVEL,
    DEFAULT_DENC_REST_ALL_LOGLEVEL, //48



    DEFAULT_SCART_LOGLEVEL,
    DEFAULT_RFMOD_LOGLEVEL,
    DEFAULT_HDMI_LOGLEVEL,
    DEFAULT_SPDIFF_LOGLEVEL,
    DEFAULT_SYSTEM_LOGLEVEL,

    /* User input and User output related features supported by the debug infrastructure. */
    DEFAULT_USERIO_LOGLEVEL,
    DEFAULT_USERIO_IR_FP_KEY_INPUT_LOGLEVEL,
    DEFAULT_USERIO_RF_KEY_INPUT,
    DEFAULT_USERIO_SSD_LOGLEVEL,
    DEFAULT_USERIO_FRONTPANEL_LED_LOGLEVEL,
    DEFAULT_USERIO_TEXTDISPLAY_LOGLEVEL,
    DEFAULT_USERIO_REST_ALL_LOGLEVEL,
    DEFAULT_RELAY_LOGLEVEL,  //61

    /* Video Output */
    DEFAULT_VIDEOOUT_LOGLEVEL,
    DEFAULT_VIDEOOUT_SURFACE_LOGLEVEL,
    DEFAULT_VIDEOOUT_VIEWPORT_LOGLEVEL,
    DEFAULT_VIDEOOUT_BLENDER_LOGLEVEL,
    DEFAULT_VIDEOOUT_ASPECTRATIO_LOGLEVEL,
    DEFAULT_VIDEOOUT_DIGITAL_OUTLET_LOGLEVEL,
    DEFAULT_VIDEOOUT_REST_ALL_LOGLEVEL,  // 68



    /* AV Output */
    DEFAULT_AVOUTPUT_LOGLEVEL,
    DEFAULT_AVOUTPUT_AVMIXER_LOGLEVEL,
    DEFAULT_AVOUTPUT_AVOUTLET_LOGLEVEL,
    DEFAULT_AVOUTPUT_REST_ALL_LOGLEVEL,  //72


    /* VBI */
    DEFAULT_VBI_LOGLEVEL,
    DEFAULT_VBI_CONFIG_LOGLEVEL,
    DEFAULT_VBI_TTX_LOGLEVEL,
    DEFAULT_VBI_CC_LOGLEVEL,
    DEFAULT_VBI_CGMS_LOGLEVEL,
    DEFAULT_VBI_WSS_LOGLEVEL,
    DEFAULT_VBI_REST_ALL_LOGLEVEL, //79

    /* Passive standby */
    DEFAULT_POWER_LOGLEVEL,
    DEFAULT_POWER_CONFIG_LOGLEVEL,
    DEFAULT_POWER_CONTROL_LOGLEVEL,
    DEFAULT_POWER_REST_ALL_LOGLEVEL,

	DEFAULT_MASTER_CLOCK_LOGLEVEL,

    DEFAULT_DVBCI_LOGLEVEL,
    DEFAULT_BUFFER_MANAGER_LOGLEVEL,
    DEFAULT_PANORAMA_LOGLEVEL,
    DEFAULT_WATERMARKING_LOGLEVEL,
    DEFAULT_DEVICE_CFG_LOGLEVEL,
    DEFAULT_UCOS_WRAP_LOGLEVEL,
    DEFAULT_CDIPROXY_LOGLEVEL // 91
};

#define MAX_DEBUG_TOKENS MAX_COMPONENTS

StringToIntegerMap shim_validDebugs[MAX_DEBUG_TOKENS] =
{
    {"TUNER_LOGLEVEL",COMPONENT_TUNER,ROOT_COMPONENT},
    {"IPFRONTEND_LOGLEVEL",COMPONENT_IPFRONTEND,ROOT_COMPONENT},
    {"CLOCKSYNC_LOGLEVEL",COMPONENT_CLOCKSYNC,ROOT_COMPONENT}, // 2

    {"ENABLE_MODEM_LOGS",COMPONENT_MODEM,ROOT_COMPONENT},
    {"MODEM_CONFIG_LOGLEVEL",FEATURE_MODEM_CONFIG,COMPONENT_MODEM},
    {"MODEM_CALLBACK_LOGLEVEL",FEATURE_MODEM_CALLBACK,COMPONENT_MODEM},
    {"MODEM_DATA_TRANSFER_LOGLEVEL",FEATURE_MODEM_DATA_TRANSFER,COMPONENT_MODEM},
    {"MODEM_PARALLEL_INTRUSION_LOGLEVEL",FEATURE_MODEM_PARALLEL_INTRUSION,COMPONENT_MODEM},
    {"MODEM_CALLER_ID_LOGLEVEL",FEATURE_MODEM_CALLER_ID,COMPONENT_MODEM},
    {"MODEM_AT_CMDS_LOGLEVEL",FEATURE_MODEM_AT_CMDS,COMPONENT_MODEM},
    {"MODEM_OTHER_FEATURES_LOGLEVEL",FEATURE_MODEM_REST_ALL,COMPONENT_MODEM},  //10

    {"AUDIODECODER_LOGLEVEL",COMPONENT_AUDIODECODER,ROOT_COMPONENT},
    {"AUDIOENCODER_LOGLEVEL",COMPONENT_AUDIOENCODER,ROOT_COMPONENT},

    {"ENABLE_VIDEO_LOGS",COMPONENT_VIDEO,ROOT_COMPONENT},
    {"VIDEODECODER_LOGLEVEL",FEATURE_VIDEODECODER,COMPONENT_VIDEO},
    {"VIDEOENCODER_LOGLEVEL",FEATURE_VIDEOENCODER,COMPONENT_VIDEO},
    {"CLOSED_CAPTION_LOGLEVEL",FEATURE_CLOSED_CAPTION,COMPONENT_VIDEO}, //16

    /* Demux features*/
    {"ENABLE_DEMUX_LOGS",COMPONENT_DEMUX,ROOT_COMPONENT},
    {"DEMUX_CONFIG_LOGLEVEL",FEATURE_DMX_CONFIG,COMPONENT_DEMUX},
    {"DEMUX_TPID_LOGLEVEL",FEATURE_DMX_TPID,COMPONENT_DEMUX},
    {"DEMUX_ES_FILTER_LOGLEVEL",FEATURE_DMX_ES_FILTER,COMPONENT_DEMUX},
    {"DEMUX_CLOCK_FILTER_LOGLEVEL",FEATURE_DMX_CLOCK_FILTER,COMPONENT_DEMUX},
    {"DEMUX_SECTION_FILTER_LOGLEVEL",FEATURE_DMX_SECT_FILTER,COMPONENT_DEMUX},
    {"DEMUX_TSCHANNEL_LOGLEVEL",FEATURE_DMX_TSCHANNEL,COMPONENT_DEMUX},
    {"DEMUX_OTHER_FEATURES_LOGLEVEL",FEATURE_DMX_REST_ALL,COMPONENT_DEMUX}, //24

    /* Pes Filter features */
    {"ENABLE_PES_FILTER_LOGS",COMPONENT_PES_FILTER,ROOT_COMPONENT},
    {"PES_CONFIG_LOGLEVEL",FEATURE_PES_CONFIG,COMPONENT_PES_FILTER},
    {"PES_PROCESS_LOGLEVEL",FEATURE_PES_PROCESS,COMPONENT_PES_FILTER},
    {"PES_VBI_INSERTION_LOGLEVEL",FEATURE_PES_VBI_INSERTION,COMPONENT_PES_FILTER}, //28


    {"USB_LOGLEVEL",COMPONENT_USB,ROOT_COMPONENT},

    /* Remux features supported by the debug infrastructure */
    {"REMUX_LOGLEVEL",COMPONENT_REMUX,ROOT_COMPONENT},

    {"MUXER_LOGLEVEL",COMPONENT_MUXER,ROOT_COMPONENT},     //31


    /* PVR features supported by the debug infrastructure*/
    {"ENABLE_PVR_LOGS",COMPONENT_PVR,ROOT_COMPONENT},
    {"PVR_RECORD_LOGLEVEL",FEATURE_PVR_RECORD,COMPONENT_PVR},
    {"PVR_PLAYBACK_LOGLEVEL",FEATURE_PVR_PLAYBACK,COMPONENT_PVR},
    {"PVR_CHUNK_INPUT_CONFIG_LOGLEVEL",FEATURE_PVR_CHUNK_INPUT_CONFIG,COMPONENT_PVR},
    {"PVR_MS_INTERFACE_LOGLEVEL",FEATURE_PVR_MS_INTERFACE_LOGS,COMPONENT_PVR},
    {"PVR_OTHER_FEATURES_LOGLEVEL",FEATURE_PVR_REST_ALL,COMPONENT_PVR}, //37



    {"MS_LOGLEVEL",COMPONENT_MS,ROOT_COMPONENT},
    {"MEMORY_LOGLEVEL",COMPONENT_MEMORY,ROOT_COMPONENT},

    {"ENABLE_AUDIOOUT_LOGS",COMPONENT_AUDIOOUT,ROOT_COMPONENT},
    {"AUDIOOUT_AUDIO_ATTENUATION_LOGLEVEL",FEATURE_AUDIOOUT_AUDIO_ATTENUATION,COMPONENT_AUDIOOUT},
    {"AUDIOOUT_AUDIO_DELAY_LOGLEVEL",FEATURE_AUDIOOUT_AUDIO_DELAY,COMPONENT_AUDIOOUT},
    {"AUDIOOUT_AUDIO_MUTE_LOGLEVEL",FEATURE_AUDIOOUT_AUDIO_MUTE,COMPONENT_AUDIOOUT},
    {"AUDIOOUT_OTHER_FEATURES_LOGLEVEL",FEATURE_AUDIOOUT_REST_ALL,COMPONENT_AUDIOOUT}, //44


    /* Digital Encoder */
    {"ENABLE_DENC_LOGS",COMPONENT_DENC,ROOT_COMPONENT},
    {"DENC_CONFIG_LOGLEVEL",FEATURE_DENC_CONFIG,COMPONENT_DENC},
    {"DENC_MACROVISION_LOGLEVEL",FEATURE_DENC_MACROVISION,COMPONENT_DENC},
    {"DENC_OTHER_FEATURES_LOGLEVEL",FEATURE_DENC_REST_ALL,COMPONENT_DENC},  //48



    {"SCART_LOGLEVEL",COMPONENT_SCART,ROOT_COMPONENT},
    {"RFMOD_LOGLEVEL",COMPONENT_RFMOD,ROOT_COMPONENT},
    {"HDMI_LOGLEVEL",COMPONENT_HDMI,ROOT_COMPONENT},
    {"SPDIF_LOGLEVEL",COMPONENT_SPDIFF,ROOT_COMPONENT},
    {"SYSTEM_LOGLEVEL",COMPONENT_SYSTEM,ROOT_COMPONENT},  //53

    /* User input and User output related features supported by the debug infrastructure. */
    {"ENABLE_USERIO_LOGS",COMPONENT_USERIO,ROOT_COMPONENT},
    {"USERIO_FP_KEY_LOGLEVEL",FEATURE_USERIO_IR_FP_KEY_INPUT,COMPONENT_USERIO},
    {"USERIO_RF_KEY_LOGLEVEL",FEATURE_USERIO_RF_KEY_INPUT,COMPONENT_USERIO},
    {"USERIO_RF_GENERICRW_LOGLEVEL",FEATURE_USERIO_GENERIC_RW,COMPONENT_USERIO},
    {"USERIO_SSD_LOGLEVEL",FEATURE_USERIO_SSD,COMPONENT_USERIO},
    {"USERIO_FRONTPANEL_LED_LOGLEVEL",FEATURE_USERIO_FRONTPANEL_LED,COMPONENT_USERIO},
    {"USERIO_TEXTDISPLAY_LOGLEVEL",FEATURE_USERIO_TEXTDISPLAY,COMPONENT_USERIO},
    {"USERIO_OTHER_FEATURES_LOGLEVEL",FEATURE_USERIO_REST_ALL,COMPONENT_USERIO},
    {"USERIO_RELAY_LOGLEVEL",FEATURE_RELAY,COMPONENT_USERIO},  //61

    /* Video Output */
    {"ENABLE_VIDEOOUT_LOGS",COMPONENT_VIDEOOUT,ROOT_COMPONENT},
    {"VIDEOOUT_SURFACE_LOGLEVEL",FEATURE_VIDEOOUT_SURFACE,COMPONENT_VIDEOOUT},
    {"VIDEOOUT_VIEWPORT_LOGLEVEL",FEATURE_VIDEOOUT_VIEWPORT,COMPONENT_VIDEOOUT},
    {"VIDEOOUT_BLENDER_LOGLEVEL",FEATURE_VIDEOOUT_BLENDER,COMPONENT_VIDEOOUT},
    {"VIDEOOUT_ASPECTRATIO_LOGLEVEL",FEATURE_VIDEOOUT_ASPECTRATIO,COMPONENT_VIDEOOUT},
    {"VIDEOOUT_DIGITAL_OUTLET_LOGLEVEL",FEATURE_VIDEOOUT_DIGITAL_OUTLET,COMPONENT_VIDEOOUT},
    {"VIDEOOUT_OTHER_FEATURES_LOGLEVEL",FEATURE_VIDEOOUT_REST_ALL,COMPONENT_VIDEOOUT}, //68



    /* AV Output */
    {"ENABLE_AVOUTPUT_LOGS",COMPONENT_AVOUTPUT,ROOT_COMPONENT},
    {"AVOUTPUT_AVMIXER_LOGLEVEL",FEATURE_AVOUTPUT_AVMIXER,COMPONENT_AVOUTPUT},
    {"AVOUTPUT_AVOUTLET_LOGLEVEL",FEATURE_AVOUTPUT_AVOUTLET,COMPONENT_AVOUTPUT},
    {"AVOUTPUT_OTHER_FEATURES_LOGLEVEL",FEATURE_AVOUTPUT_REST_ALL,COMPONENT_AVOUTPUT},  //72


    /* VBI */
    {"ENABLE_VBI_LOGS",COMPONENT_VBI,ROOT_COMPONENT},
    {"VBI_CONFIG_LOGLEVEL",FEATURE_VBI_CONFIG,COMPONENT_VBI},
    {"VBI_TTX_LOGLEVEL",FEATURE_VBI_TTX,COMPONENT_VBI},
    {"VBI_CC_LOGLEVEL",FEATURE_VBI_CC,COMPONENT_VBI},
    {"VBI_CGMS_LOGLEVEL",FEATURE_VBI_CGMS,COMPONENT_VBI},
    {"VBI_WSS_LOGLEVEL",FEATURE_VBI_WSS,COMPONENT_VBI},
    {"VBI_OTHER_FEATURES_LOGLEVEL",FEATURE_VBI_REST_ALL,COMPONENT_VBI},  //79

    /* Passive standby */
    {"ENABLE_POWER_LOGS",COMPONENT_POWER,ROOT_COMPONENT},
    {"POWER_CONFIG_LOGLEVEL",FEATURE_POWER_CONFIG,COMPONENT_POWER},
    {"POWER_CONTROL_LOGLEVEL",FEATURE_POWER_CONTROL,COMPONENT_POWER},
    {"POWER_OTHER_FEATURES_LOGLEVEL",FEATURE_POWER_REST_ALL,COMPONENT_POWER},  //83

    {"MASTER_CLOCK_LOGLEVEL",COMPONENT_MASTER_CLOCK,ROOT_COMPONENT},

    {"DVBCI_LOGLEVEL",COMPONENT_DVBCI,ROOT_COMPONENT},
    {"BUFFER_MANAGER_LOGLEVEL",COMPONENT_BUFFER_MANAGER,ROOT_COMPONENT},
    {"PANORAMA_LOGLEVEL",COMPONENT_PANORAMA,ROOT_COMPONENT},
    {"WATERMARKING_LOGLEVEL",COMPONENT_WATERMARKING,ROOT_COMPONENT},
    {"DEVICE_CFG_LOGLEVEL",COMPONENT_DEVICE_CFG,ROOT_COMPONENT},
    {"UCOS_WRAP_LOGLEVEL",COMPONENT_UCOS_WRAP,ROOT_COMPONENT},
    {"CDIPROXY_LOGLEVEL",COMPONENT_CDIPROXY,ROOT_COMPONENT}, //91

    {"AUDIOCAPTURE_LOGLEVEL",FEATURE_AUDIO_CAPTURE,ROOT_COMPONENT},

    /* ES Processor */
    {"ESPROCESSOR_LOGLEVEL",COMPONENT_ESPROCESSOR,ROOT_COMPONENT},

    {"SOFTDISRUPT_LOGLEVEL",COMPONENT_SOFTDISRUPT,ROOT_COMPONENT},
    {"SOFTDISRUPT_LOGLEVEL",FEATURE_SOFT_DISRUPT,ROOT_COMPONENT},

};


/******************************************************************************
 * Function:      SHIM_DbgOSGetClockTime()
 * Inputs:         ulSecs,ulNSecs.
 * Ouputs:        ulSecs,ulNSecs
 * Returns:       None
 * Description:   API to get the current time in secs and nano secs.
 ******************************************************************************/
LONG SHIM_DbgOSGetClockTime(ULONG *ulmillsec)
{
    ULONG ulSecs, ulNSecs;
    long retval;

    retval = OS_GetClockTime(&ulSecs, &ulNSecs);

    if (retval != -1)
    {
         *ulmillsec  = ulSecs* SHIM_MILLI_SECONDS_PER_SECOND;
         *ulmillsec += (ulNSecs/SHIM_NANO_SECONDS_PER_MILLI_SECOND);
    }
    else
    {
       printf("OS_GetClockTime() failed with errno = %d \n", errno);
    }

    return retval;
}


/******************************************************************************
 * Function:      ShimDebugLogMsg()
 * Inputs:        loglevel,function name,line number, message
 * Ouputs:        None
 * Returns:       None
 * Description:   Output the log message in a specified format on the console.
 ******************************************************************************/
void ShimDebugLogMsg(SHIM_COMPOSITE_PRODUCT product_id,int loglevel, int comp_loglevel, char *function, int line, char *msg,...)
{

#ifndef SHIM_ENABLE_FAST_DEBUG_TRACES

    char buffer[SHIM_LOG_BUFFER_LENGTH]="";
    va_list argptr;
    int bufferlen=0;
    uint16_t idx = 0;
    ULONG ulmillisecs=0;

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
    int tmp_loglevel = loglevel;
    int register_status = 0;
    static int xdebug_setup=FALSE;

    XDEBUG_DEFINE_FUNC(ShimDebugLogMsg)

    /* register with XDEBUG if not registered before */
    if (xdebug_setup == FALSE)
    {
        register_status = XDEBUG_REGISTER(DEBUG_SHIM, XTRUE, NORMAL_DEBUG, shim_ver, XDEBUG_UNIT_TEST_NONE);
        if (register_status == XSTATUS_OK)
        {
            xdebug_setup = TRUE;
        }
    }

#endif

    idx = SHIM_DeBruijnTable2[(uint32_t)(loglevel * DEBRUJIN_SEQUENCE_32BYTES) >> 27];
	bufferlen = sprintf (buffer,"%s: %s %s:%d ",shim_products[product_id],gc_Shim_log_strings[idx],function,line);

	if (comp_loglevel & SHIM_LOG_TASKID)
    {
       bufferlen += sprintf (buffer + bufferlen,"[T: %d] ",OSGetTaskID());
    }
    if (comp_loglevel & SHIM_LOG_TIMESTAMP)
    {
        SHIM_DbgOSGetClockTime(&ulmillisecs);
        bufferlen += sprintf (buffer + bufferlen,"[%lu] ",ulmillisecs);
    }


    buffer[bufferlen++]=':';
    buffer[bufferlen++]=' ';
    va_start(argptr,msg);
    vsprintf(buffer+bufferlen,msg,argptr);
    va_end(argptr);
    strcat(buffer,"\r\n");
#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
    /* Use XDEBUG only if registered before */
    if (xdebug_setup==TRUE)
    {
        if (tmp_loglevel & (SHIM_LOG_MILESTONE |SHIM_LOG_DEBUG_HIGH |SHIM_LOG_INTERFACE_ENTRY  | SHIM_LOG_INTERFACE_EXIT))
        {
            XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG,buffer);
        }
        else if (tmp_loglevel & SHIM_LOG_WARNING)
        {
            XDEBUG_WARNING_0(XDEBUG_RAW_MSG_FLAG,buffer);
        }
        else if (tmp_loglevel & SHIM_LOG_ERROR)
        {
            XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG,buffer);
        }
        else if (tmp_loglevel & SHIM_LOG_FATAL)
        {
            XDEBUG_FATAL_0(XDEBUG_RAW_MSG_FLAG,buffer);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,buffer);
        }
    }
    else
#endif
    {
        printf(buffer);
    }
#endif
}



/******************************************************************************
 * Function:      ShimDebugOpenCalls()
 * Inputs:         name - device to open
 *                    flags - flags to be used while opening the device
 * Ouputs:        None
 * Returns:       return value of open command
 * Description:  Based on the component we either call regular open call or cdi_proxy open call.
 ******************************************************************************/
int ShimDebugOpenCalls(debug_msg *dbg_func,char *function, int line, int component,char *name, int flags)
{
    int ret=0;

    switch (component)
    {
        case COMPONENT_AUDIODECODER:
        case FEATURE_VIDEODECODER:
        case FEATURE_VIDEOENCODER:
        case COMPONENT_CLOCKSYNC:
        case COMPONENT_AUDIOENCODER:
        case COMPONENT_MUXER:
#ifdef  SHIM_USBCAM_DEVICE_SUPPORT
        case COMPONENT_DVBCI:
#endif
            if (gShimComponentDbgLoglevels[component] & SHIM_LOG_IOCTL)
            {
                dbg_func(SHIM_PRODUCT,SHIM_LOG_OPEN,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                    "(CDI_PROXY) opening the device = %s ",name);
            }
            ret = iCDIP_open(name, flags);
            break;
        default:
            if (gShimComponentDbgLoglevels[component] & SHIM_LOG_IOCTL)
            {
                dbg_func(SHIM_PRODUCT,SHIM_LOG_OPEN,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                    "opening the device = %s",name);
            }
            ret = open(name, flags);
            break;
    }

    if (gShimComponentDbgLoglevels[component] & SHIM_LOG_IOCTL)
    {
        if(ret == -1)
        {
            dbg_func(SHIM_PRODUCT,SHIM_LOG_OPEN,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                "Opening device %s returned error. errno = %d ",name,errno);
#ifndef STBS
            perror("SHIM: OPEN Call returned error");
#endif
        }
        else
        {
            dbg_func(SHIM_PRODUCT,SHIM_LOG_OPEN,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                "Successfully opened the device %s ",name);
        }
    }

    return ret;
}

/******************************************************************************
 * Function:      ShimDebugCloseCalls()
 * Inputs:         fd - file descriptor to be closed
 * Ouputs:        None
 * Returns:       return value of close command
 * Description:  Based on the component we either call regular close call or cdi_proxy close call.
 ******************************************************************************/
int ShimDebugCloseCalls(debug_msg *dbg_func,char *function, int line, int component,int fd)
{
    int ret=0;

    switch (component)
    {
        case COMPONENT_AUDIODECODER:
        case FEATURE_VIDEODECODER:
        case COMPONENT_AUDIOENCODER:
        case FEATURE_VIDEOENCODER:
        case COMPONENT_REMUX:
        case COMPONENT_MUXER:
        case FEATURE_CLOSED_CAPTION:
        case COMPONENT_CLOCKSYNC:
#ifdef  SHIM_USBCAM_DEVICE_SUPPORT
        case COMPONENT_DVBCI:
#endif
            if (gShimComponentDbgLoglevels[component] & SHIM_LOG_IOCTL)
            {
                dbg_func(SHIM_PRODUCT,SHIM_LOG_CLOSE,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                    "(CDI_PROXY) Closing the fd = %d",fd);
            }
            ret = iCDIP_close(fd);
            break;
        default:
            if (gShimComponentDbgLoglevels[component] & SHIM_LOG_IOCTL)
            {
                dbg_func(SHIM_PRODUCT,SHIM_LOG_CLOSE,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                    "Closing the fd = %d",fd);
            }
            ret = close(fd);
            break;
    }

    if (gShimComponentDbgLoglevels[component] & SHIM_LOG_IOCTL)
    {
        if(ret == -1)
        {
            dbg_func(SHIM_PRODUCT,SHIM_LOG_CLOSE,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                "Closing the fd %d returned error. errno = %d",fd,errno);
#ifndef STBS
            perror("SHIM: Close returned error");
#endif
        }
        else
        {
            dbg_func(SHIM_PRODUCT,SHIM_LOG_CLOSE,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                "Successfully closed the device %d",function,line,fd);
        }
    }

    return ret;
}


/******************************************************************************
 * Function:      ShimDebugIoctls()
 * Inputs:        function name,line number, component, file descriptor, request
 * Ouputs:        None
 * Returns:       return value of ioctl command
 * Description:   Based on the component we either call normal ioctl or cdi_proxy ioctl.
 ******************************************************************************/
int ShimDebugIoctls(debug_msg *dbg_func,char *function, int line, int component, int fd, char *request_name, int request,...)
{
    va_list ap;
    int ret=0;

    va_start(ap, request);

    switch (component)
    {
        case COMPONENT_AUDIODECODER:
        case COMPONENT_AUDIOENCODER:
        case FEATURE_VIDEODECODER:
        case FEATURE_VIDEOENCODER:
        case COMPONENT_CLOCKSYNC:
        case COMPONENT_REMUX:
        case COMPONENT_MUXER:
        case FEATURE_CLOSED_CAPTION:
#ifdef  SHIM_USBCAM_DEVICE_SUPPORT
        case COMPONENT_DVBCI:
#endif
            if (gShimComponentDbgLoglevels[component] & SHIM_LOG_IOCTL)
            {
                dbg_func(SHIM_PRODUCT,SHIM_LOG_IOCTL,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                    "(CDI_PROXY) ioctl req = %s",request_name);
            }
            ret = iCDIP_ioctl_wait(fd, request, va_arg(ap, void*));
            break;
        default:
            if (gShimComponentDbgLoglevels[component] & SHIM_LOG_IOCTL)
            {
                dbg_func(SHIM_PRODUCT,SHIM_LOG_IOCTL,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                    "ioctl req = %s",request_name);
            }
            ret = ioctl(fd, request, va_arg(ap, void*));
            break;
    }

    if (gShimComponentDbgLoglevels[component] & SHIM_LOG_IOCTL)
    {
        if(ret == -1)
        {
            dbg_func(SHIM_PRODUCT,SHIM_LOG_IOCTL,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                    " IOCTL (%s) returned error. errno = %d",request_name,errno);
#ifndef STBS
            perror("SHIM: IOCTL returned error");
#endif
        }
        else
        {
            dbg_func(SHIM_PRODUCT,SHIM_LOG_IOCTL,gShimComponentDbgLoglevels[component] & SHIM_LOG_TIMESTAMP,function,line,
                    "IOCTL (%s) returned SUCCESS",request_name);
        }
    }

    va_end(ap);
    return ret;
}

#ifdef SHIM_RUNTIME_DEBUG_SUPPORT
/******************************************************************************
 * Function:      parseBufferForDebugToken()
 * Inputs:        buffer
 * Ouputs:        matching tokenid
 * Returns:       success(OK) or failure(NOT_OK)
 * Description:   Parse the input buffer for a matching token, if a token is found
 *                return the corresponding tokenid.
 ******************************************************************************/

static int parseBufferForDebugToken(char *buf)
{
    char *token;
    /* search resumes from element next to last found token index. We init
     * last found index to the last element so that search starts from 0. */
    static uint32_t idx = MAX_COMPONENTS - 1;
    uint32_t tmp_index = 0;

    /* Check if the line is a comment. If it is a comment simply return */
    if((*buf == '/') || (*buf == '#') || (*buf == '-'))
    {
        /* printf("ParseBufferForPattern: Line is a comment, do nothing. \n"); */
        return -1;
    }

    for (tmp_index = idx+1; tmp_index < MAX_COMPONENTS ; tmp_index++)
    {
        /* If token_name is empty string, then strstr() will return 'buf'
         * so ensure that token_name is a non-empty string first */
        if ((strcmp(shim_validDebugs[tmp_index].token_name, "") != 0) &&
            ((token = strstr(buf,shim_validDebugs[tmp_index].token_name)) != NULL))
        {
            idx = tmp_index;
            return idx;
        }
    }

    for (tmp_index=0; tmp_index <= idx ; tmp_index++)
    {
        /* If token_name is empty string, then strstr() will return 'buf'
         * so ensure that token_name is a non-empty string first */
        if ((strcmp(shim_validDebugs[tmp_index].token_name, "") != 0) &&
            ((token = strstr(buf,shim_validDebugs[tmp_index].token_name)) != NULL))
        {
            idx = tmp_index;
            return idx;
        }
    }

    return -1;
}

/******************************************************************************
 * Function:      SHIM_GetLogLevel()
 * Inputs:          str
 * Ouputs:        NONE
 * Returns:       TRUE or FALSE
 * Description:   Parse the buffer and calculate one loglevel
 ******************************************************************************/

static int SHIM_GetLogLevel (char **str)
{
    int number = 0;

     while (**str == SHIM_SPACE)
    {

        (*str)++;
    }

    while (isNumeric(**str) )
    {
        number = number * 10 + (**str - '0');
        (*str)++;
    }
    while (**str == SHIM_SPACE)
    {
        (*str)++;
    }

    return number;
}

/******************************************************************************
 * Function:      parseDebugState()
 * Inputs:        buffer
 * Ouputs:        NONE
 * Returns:       TRUE or FALSE
 * Description:   Parse the buffer to calculate the applicable log level
 ******************************************************************************/

static unsigned int parseDebugState(char *buf)
{
    char *indexOfEqualTo = NULL;
    char *ch_ptr = NULL;
    int idx = 0;
    unsigned short  loglevel = 0;
    int start_no,end_no;

    indexOfEqualTo = strchr(buf,'=');
    if (indexOfEqualTo)
    {

        ch_ptr = indexOfEqualTo + 1;


        while (*ch_ptr!= '\0' && *ch_ptr != '\n' && *ch_ptr != '\r' )
        {
            start_no = end_no = -1;

            start_no = SHIM_GetLogLevel(&ch_ptr);

            if (*ch_ptr == SHIM_LOG_SEPERATOR)
            {
                ch_ptr++;
                end_no = SHIM_GetLogLevel(&ch_ptr);
            }
            else
            {
                end_no = start_no;
            }

            if (start_no > 0 && start_no<=16)
            {
                idx = start_no;
                do
                {
                    loglevel |= (1<< (idx-1));
                    idx++;
                }while (idx <=end_no);

            }

            /* check if more loglevels are clubbed i.e a comma is present */
            if (*ch_ptr == SHIM_COMMA)
            {
                ch_ptr++;
            }
            else /* Check if the string is terminated or an invalid character is present */
            {
                break;
            }
        }
        if (*ch_ptr!= '\0' && *ch_ptr != '\n' && *ch_ptr != '\r' )
        {
            printf ("Invalid loglevel present in buffer %s, calculated loglevel : 0x%x\n",buf,loglevel);
        }
    }

    return loglevel;

}

/******************************************************************************
 * Function:      ReadDebug_Config()
 * Inputs:        NONE
 * Ouputs:        NONE
 * Returns:       SUCCESS/FAILURE
 * Description:   Read the debug.cfg file and set the debug variables accordingly.
 ******************************************************************************/

static HDI_STATUS ReadDebug_Config(void)
{
    FILE *fp;
    char buf[DEFAULT_BUFFER_LEN]="";
    int pattern_idx;
    unsigned int loglevel;
   /* Open the debug configuration file */
    fp = fopen(DEBUG_CFG_FILE_PATH,"r");
    if (!fp)
    {
        printf("Failed to open the file (%s). errno = %d \r\n",DEBUG_CFG_FILE_PATH,errno);
        return NOT_OK;
    }

    while (fgets(buf,DEFAULT_BUFFER_LEN,fp))
    {
        pattern_idx = parseBufferForDebugToken(buf);

        if (pattern_idx != -1)
        {
             loglevel = parseDebugState(buf);

            if (shim_validDebugs[pattern_idx].base_component  !=  ROOT_COMPONENT)
            {
                if (gShimComponentDbgLoglevels[shim_validDebugs[pattern_idx].base_component] != 0)
                {
                    gShimComponentDbgLoglevels[shim_validDebugs[pattern_idx].component_id] = (uint16_t )loglevel & 0xFFFF;
                }
                else
                {
                    gShimComponentDbgLoglevels[shim_validDebugs[pattern_idx].component_id] = 0;
                }
            }
            else
            {
                 gShimComponentDbgLoglevels[shim_validDebugs[pattern_idx].component_id] = (uint16_t)loglevel & 0xFFFF;
            }
        }
    }



     /* Close the file */
    fclose(fp);
    return OK;
}

/******************************************************************************
 * Function:      UpdateDebugConfigStatus()
 * Inputs:        NONE
 * Ouputs:        NONE
 * Returns:       NONE
 * Description:   This API will read the debug.cfg file and update the debug variables.
 ******************************************************************************/
void UpdateDebugConfigStatus(void)
{
    int    result;
    static time_t prevTime=0;
    struct stat fileStatus;

    result = stat(DEBUG_CFG_FILE_PATH,&fileStatus);
    if (result == -1)
    {
        printf("Error reading the status of the file (%s). errno = %d \r\n",DEBUG_CFG_FILE_PATH,errno);
        return;
    }

    if (fileStatus.st_mtime != prevTime)
    {
        printf("%s(). Reading the updated configuration from %s file .................. \r\n",__FUNCTION__,DEBUG_CFG_FILE_PATH);
        ReadDebug_Config();
        prevTime = fileStatus.st_mtime;
    }
    return;
}


#endif

#endif /* STBS */

extern void DebugMonitorTask(void *d);
void Update_RegisteredDebugConfigStatus(void);
ULONG DebugTaskStack[SHIM_DEBUG_TASK_STACK_SIZE/4];

static SHIM_DBG_FILE_Monitor shim_reg_comp_logs[SHIM_MAX_DEBUG_CFG_FILE_MONITOR] = {{NULL,NULL},
                                                                                    {NULL,NULL}
                                                                                    };
void shim_create_debug_task(void)
{
    static bool is_task_created = FALSE;
    UBYTE os_err;
    if (is_task_created == FALSE)
    {
        is_task_created = TRUE;

       /* Create the debug task which will monitor the debug.cfg file for any changes done by the user. */
        os_err = (UBYTE)OSAddTask(DebugMonitorTask, SHIM_DEBUG_TASK_PRIORITY, DebugTaskStack, SHIM_DEBUG_TASK_STACK_SIZE);
        if (os_err != OS_NO_ERR)
        {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not create SHIM DebugMonitorTask. retval = %d",os_err);
        }
    }

}


void Update_RegisteredDebugConfigStatus(void)
{
    int idx=0;

    for (idx = 0;idx<SHIM_MAX_DEBUG_CFG_FILE_MONITOR;idx++)
    {
        if (shim_reg_comp_logs[idx].callback != NULL)
        {
            shim_reg_comp_logs[idx].callback(shim_reg_comp_logs[idx].cb_data);
        }
    }
    /* For STBS proc_input_fn is not supported. Hence in that case the poll will not happen and this OSTimeDly is needed */
#if !defined(SHIM_RUNTIME_DEBUG_SUPPORT) || defined(STBS)
    OSTimeDly(SHIM_DEBUG_POLL_TIME_IN_TICKS);
#endif
}
int32_t SHIM_RegisterDebugMonitor(SHIM_DBG_FILE_Monitor *dbg_monitor)
{
    int32_t idx = 0;
    if (dbg_monitor == NULL)
    {
        return -1;
    }
    shim_create_debug_task();
    for (idx = 0;idx<SHIM_MAX_DEBUG_CFG_FILE_MONITOR;idx++)
    {
        if (shim_reg_comp_logs[idx].callback == NULL)
        {
            shim_reg_comp_logs[idx].callback = dbg_monitor->callback;
            shim_reg_comp_logs[idx].cb_data = dbg_monitor->cb_data;
            return idx;
        }
    }
    return -1;
}





