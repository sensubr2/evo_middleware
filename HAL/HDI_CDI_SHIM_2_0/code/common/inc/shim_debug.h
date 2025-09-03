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
 *  File Name           :  shim_debug.h
 *  Author              :  Vijay Chundury
 *  Originated          :  02/09/2008
 *
 *  Description         :  Header file for hdi2cdi debug macros
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sridharg  $$Date:   Sep  2 2008 14:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00665799:Feature Diversity in PES-version 1.29
CQ=> ULive00692978 - Demux code error handling v1.37
CQ=>ULive00758287-Removal of warnings from SHIM2.0 v1.43
CQ=>ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated--v1.50
CQ=>ULive00781327 - SHIM debug logs are not seen on D2D build and enable all SHIM errors by default - v1.57
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00794411=>Extending SHIM2 Runtime support for UCOS Wrapper v1.67
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81,v1.82
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00783895 -Directory creation API does not ignore the multiple directory characters "/"  while calculating the absolute path name -v1.96
CQ=>ULive00795961-Support for SNAPSHOT profiling in ucos wrapper v1.97
CQ=>ULive01138559 - Contig mem logs could not be enabled from SHIM debug infrastructure - v2.49 (updated comments only - No code change)
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01138559- Contig mem logs could not be enabled from SHIM debug infrastructure v2.55
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63,v2.66
CQ=>ULive01124747- SHIM 2.0 changes for PANORAMA 2.68
CQ=>ULive01276072 - Interface shall be provided in SHIM so that graphics component shall monitor the debug configuration file v2.88
Fixed STBS compilation error - v2.91
CQ=>ULive01294022 - Xdebug support of Open, Close and IOCTL for SHIM subcomponents - vCI_230
CQ=>ULive01291773->Handling of  devices on board where there is no Helper notification CI_254
CQ=>ULive01467869-> D2D compilation issue resolved for GET v3.29_CI_261
CQ=>ULive01475538-FDT support in SHIM v3.39_CI_271
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
CQ=>ULive01267629 - Implement the PIP feature in SHIM - CI_284
CQ=>ULive01492907 - unable to get  debug SHIM LOGS when we able at run time - CI_295
CQ=>ULive01721972- swconfig for Claro-Kaon-BCM 7230-Z project (correction made for DEMUX_CF_IOCTL) - CI 333
CQ=>ULive01475538 - FDT support in SHIM v3.39_CI_271, v4.22_CI_359
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01752408 - The SHIM logs shall print the task id of the calling task along with the debug prints CI_389
CQ=> ULive01738313 - Watermarking feature support - CI_0427
*/
#include <stdbool.h>
#include <string.h>
#include <stdint.h>

#ifndef SHIM_DEBUG_H_INCLUDED
#define SHIM_DEBUG_H_INCLUDED
/* The priority of this task has to be the least. We have to change the ucos_opt.c file and update the OSPrioTbl accordingly. After the change is done remove this and set it back to 255 */
#define SHIM_DEBUG_TASK_PRIORITY       (212)
#define SHIM_DEBUG_TASK_STACK_SIZE  (2*1024)

#define DEBUG_CFG_FILE_PATH "/NDS/config/debug.cfg"
#define SHIM_TOKEN_LENGTH                      (50)
#define DEBRUJIN_SEQUENCE_32BYTES  0x077CB531U

/* LOG Levels */

typedef enum
{
SHIM_LOG_FATAL           = 0x1,     /* Non recoverable errors */
SHIM_LOG_ERROR           = 0x2,     /* Major errors */
SHIM_LOG_WARNING         = 0x4,     /* minor errors or warnings or any known errors */
SHIM_LOG_INTERFACE_ENTRY = 0x8,     /* All the interface API entry logs */
SHIM_LOG_INTERFACE_EXIT  = 0x10,    /* All the interface API exit logs */
SHIM_LOG_DEBUG_HIGH      = 0x20,    /* Important and decisive log messages, on enabling this level it should not crowd the output console */
SHIM_LOG_MILESTONE       = 0x40,    /* Milestone logs */
SHIM_LOG_DEBUG_MED       = 0x80,    /* Normal log messages should be of this type */
SHIM_LOG_RESERVED1       = 0x100,   /* Reserved for future */
SHIM_LOG_DEBUG_LOW       = 0x200,   /* All frequently occuring debug messages which should provide complete path covered */
SHIM_LOG_RESERVED2       = 0x400,   /* Reserved for future */
SHIM_LOG_INTERNAL_ENTRY  = 0x800,   /* Entry logs for all internal API's */
SHIM_LOG_INTERNAL_EXIT   = 0x1000,  /* Exit logs for all internal API's */
SHIM_LOG_IOCTL           = 0x2000,  /* Enabling this level will print the IOCTL's corresponding to the component */
SHIM_LOG_TIMESTAMP       = 0x4000,  /* Enabling this level will print the TIMESTAMP for all the logs corresponding to the component */
SHIM_LOG_TASKID          = 0x8000,   /* Reserved for future */
SHIM_LOG_OPEN            = 0x10000, /* Only for internal use */
SHIM_LOG_CLOSE           = 0x20000 /* Only for internal use */
}SHIM_LOG_LEVELS;


/* Size of internal buffer used to output the log message */
#define SHIM_LOG_BUFFER_LENGTH     350    /*buffer level increased to 350 to avoid buffer over flow when the file/directory name is >200*/
#define DEFAULT_BUFFER_LEN         120

typedef enum
{
	COMPONENT_TUNER = 0,
    COMPONENT_IPFRONTEND,
    COMPONENT_CLOCKSYNC,

    COMPONENT_MODEM,
    FEATURE_MODEM_CONFIG,
    FEATURE_MODEM_CALLBACK,
    FEATURE_MODEM_DATA_TRANSFER,
    FEATURE_MODEM_PARALLEL_INTRUSION,
    FEATURE_MODEM_CALLER_ID,
    FEATURE_MODEM_AT_CMDS,
    FEATURE_MODEM_REST_ALL,   /* 10 */

    COMPONENT_AUDIODECODER,

    /*Audio encoder features*/
    COMPONENT_AUDIOENCODER,

    COMPONENT_VIDEO,
    FEATURE_VIDEODECODER,
    FEATURE_VIDEOENCODER,
    FEATURE_CLOSED_CAPTION,

    /* Demux features*/
    COMPONENT_DEMUX,
    FEATURE_DMX_CONFIG,
    FEATURE_DMX_TPID,
    FEATURE_DMX_ES_FILTER,
    FEATURE_DMX_CLOCK_FILTER,
    FEATURE_DMX_SECT_FILTER,
    FEATURE_DMX_TSCHANNEL,
    FEATURE_DMX_REST_ALL,     /* 24 */

    /* Pes Filter features */
    COMPONENT_PES_FILTER,
    FEATURE_PES_CONFIG,
    FEATURE_PES_PROCESS,
    FEATURE_PES_VBI_INSERTION,		/* 28 */


    COMPONENT_USB,

    /* Remux features supported by the debug infrastructure */
    COMPONENT_REMUX,

    /*Muxer features*/
    COMPONENT_MUXER,

    /* PVR features supported by the debug infrastructure*/
    COMPONENT_PVR,
    FEATURE_PVR_RECORD,
    FEATURE_PVR_PLAYBACK,
    FEATURE_PVR_CHUNK_INPUT_CONFIG,
    FEATURE_PVR_MS_INTERFACE_LOGS,
    FEATURE_PVR_REST_ALL,				/*37 */



    COMPONENT_MS,
    COMPONENT_MEMORY,

    /* Audio out */
    COMPONENT_AUDIOOUT,
    FEATURE_AUDIOOUT_AUDIO_ATTENUATION,
    FEATURE_AUDIOOUT_AUDIO_DELAY,
    FEATURE_AUDIOOUT_AUDIO_MUTE,
    FEATURE_AUDIOOUT_REST_ALL,  /* 44 */

    /* Digital Encoder */
    COMPONENT_DENC,
    FEATURE_DENC_CONFIG,
    FEATURE_DENC_MACROVISION,
    FEATURE_DENC_REST_ALL,		/* 48 */



    COMPONENT_SCART,
    COMPONENT_RFMOD,
    COMPONENT_HDMI,
    COMPONENT_SPDIFF,
    COMPONENT_SYSTEM,

    /* User input and User output related features supported by the debug infrastructure. */
    COMPONENT_USERIO,
    FEATURE_USERIO_IR_FP_KEY_INPUT,
    FEATURE_USERIO_RF_KEY_INPUT,
    FEATURE_USERIO_GENERIC_RW,
    FEATURE_USERIO_SSD,
    FEATURE_USERIO_FRONTPANEL_LED,
    FEATURE_USERIO_TEXTDISPLAY,
    FEATURE_USERIO_REST_ALL, /* 60 */
    FEATURE_RELAY, /* 61 */

    /* Video Output */
    COMPONENT_VIDEOOUT,
    FEATURE_VIDEOOUT_SURFACE,
    FEATURE_VIDEOOUT_VIEWPORT,
    FEATURE_VIDEOOUT_BLENDER,
    FEATURE_VIDEOOUT_ASPECTRATIO,
    FEATURE_VIDEOOUT_DIGITAL_OUTLET,
    FEATURE_VIDEOOUT_REST_ALL,  /* 68 */



    /* AV Output */
    COMPONENT_AVOUTPUT,
    FEATURE_AVOUTPUT_AVMIXER,
    FEATURE_AVOUTPUT_AVOUTLET,
    FEATURE_AVOUTPUT_REST_ALL, /* 72 */


    /* VBI */
    COMPONENT_VBI,
    FEATURE_VBI_CONFIG,
    FEATURE_VBI_TTX,
    FEATURE_VBI_CC,
    FEATURE_VBI_CGMS,
    FEATURE_VBI_WSS,
    FEATURE_VBI_REST_ALL,   /* 79 */

    /* Passive standby */
    COMPONENT_POWER,
    FEATURE_POWER_CONFIG,
    FEATURE_POWER_CONTROL,
    FEATURE_POWER_REST_ALL, /* 83 */

    COMPONENT_MASTER_CLOCK,

    COMPONENT_DVBCI,
    COMPONENT_BUFFER_MANAGER,
    COMPONENT_PANORAMA,  /* 87 */
    COMPONENT_WATERMARKING,

    COMPONENT_DEVICE_CFG,

    COMPONENT_UCOS_WRAP,
    COMPONENT_CDIPROXY,
    FEATURE_AUDIO_CAPTURE,

    /* ES PROCESSOR */
    COMPONENT_ESPROCESSOR,  /* 93 */

    /* SOFT DISRUPTION */
    COMPONENT_SOFTDISRUPT,
    FEATURE_SOFT_DISRUPT,  /*95*/

    /* CAUTION: When adding new entries to this enum, also add them to
     * the array shim_validDebugs in shim_debug.c
     */

    MAX_COMPONENTS,      /* 96 */

}SHIM_COMPONENTS;



typedef unsigned short  SHIM_DEBUG_LOGLEVEL;

typedef enum
{
    SHIM_PRODUCT = 0x00,
    UCOS_WRAP_PRODUCT = 0x01,
    CDI_PROXY_PRODUCT = 0x02,
    CDI_DB_PRODUCT = 0x03,
    SHIM_MAX_PRODUCTS,
}SHIM_COMPOSITE_PRODUCT;

typedef void SHIM_DBG_MonitorCB (void *data);

typedef struct
{
	SHIM_DBG_MonitorCB  *callback; /* Callback that monitors the debug configuration file */
	void                *cb_data;  /* Any data that needs to be passed to the callback is stored here */
}SHIM_DBG_FILE_Monitor;

int32_t SHIM_RegisterDebugMonitor(SHIM_DBG_FILE_Monitor *dbg_file_monitor);

/* Mapping the older macros to the newer ones */

#define LOG_FUNCTION_ENTRY     SHIM_LOG_INTERNAL_ENTRY
#define LOG_FUNCTION_EXIT      SHIM_LOG_INTERNAL_EXIT
#define LOG_DEBUG_MSG          SHIM_LOG_DEBUG_HIGH
#define LOG_WARNING            SHIM_LOG_WARNING
#define LOG_ERROR              SHIM_LOG_ERROR
#define LOG_FATAL              SHIM_LOG_FATAL
#define LOG_MILESTONE          SHIM_LOG_MILESTONE




/* Variables holding the debug state of various components in shim */
extern SHIM_DEBUG_LOGLEVEL gShimComponentDbgLoglevels[];

/* Default log level controls the type of logs to be printed.
This can be overridden by modifying the file debug.cfg present in the flash. Possible values are defined in SHIM_LOG_LEVELS */
#ifdef SHIM_COMPILE_TIME_DEBUG_SUPPORT
#define     DEFAULT_SHIM_LOGLEVEL     (SHIM_LOG_MILESTONE)
#else
#define     DEFAULT_SHIM_LOGLEVEL     (SHIM_LOG_FATAL| SHIM_LOG_ERROR|SHIM_LOG_WARNING )
#endif /* SHIM_COMPILE_TIME_DEBUG_SUPPORT */

#define     DEFAULT_COMPONENT_TUNER_LOGLEVEL                DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_COMPONENT_IPFRONTEND_LOGLEVEL           DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_COMPONENT_CLOCKSYNC_LOGLEVEL            DEFAULT_SHIM_LOGLEVEL

#define     DEFAULT_MODEM_LOGLEVEL                          DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_MODEM_CONFIG_LOGLEVEL                   DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_MODEM_CALLBACK_LOGLEVEL                 DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_MODEM_DATA_TRANSFER_LOGLEVEL            DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_MODEM_PARALLEL_INTRUSION_LOGLEVEL       DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_MODEM_CALLER_ID_LOGLEVEL                DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_MODEM_AT_CMDS_LOGLEVEL                  DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_MODEM_REST_ALL_LOGLEVEL                 DEFAULT_SHIM_LOGLEVEL


#define     DEFAULT_AUDIODECODER_LOGLEVEL                   DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_AUDIOENCODER_LOGLEVEL                    (DEFAULT_SHIM_LOGLEVEL)

#define     DEFAULT_VIDEO_LOGLEVEL                          DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VIDEODECODER_LOGLEVEL                   DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VIDEOENCODER_LOGLEVEL                    (DEFAULT_SHIM_LOGLEVEL)
#define     DEFAULT_CLOSED_CAPTION_LOGLEVEL                 DEFAULT_SHIM_LOGLEVEL


/* Demux features*/
#define     DEFAULT_DEMUX_LOGLEVEL                          DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DMX_CONFIG_LOGLEVEL                     DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DMX_TPID_LOGLEVEL                       DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DMX_ES_FILTER_LOGLEVEL                  DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DMX_CLOCK_FILTER_LOGLEVEL               DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DMX_SECT_FILTER_LOGLEVEL                DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DMX_TSCHANNEL_LOGLEVEL                  DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DMX_REST_ALL_LOGLEVEL                   DEFAULT_SHIM_LOGLEVEL

/* Pes Filter features */
#define     DEFAULT_PES_FILTER_LOGLEVEL                     DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_PES_CONFIG_LOGLEVEL                     DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_PES_PROCESS_LOGLEVEL                    DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_PES_VBI_INSERTION_LOGLEVEL              DEFAULT_SHIM_LOGLEVEL


#define     DEFAULT_USB_LOGLEVEL                            DEFAULT_SHIM_LOGLEVEL

/* Remux features supported by the debug infrastructure */
#define     DEFAULT_REMUX_LOGLEVEL                          DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_REMUX_CONFIG_LOGLEVEL                   DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_REMUX_CONTROL_LOGLEVEL                  DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_REMUX_REST_ALL_LOGLEVEL                 DEFAULT_SHIM_LOGLEVEL

#define     DEFAULT_MUXER_LOGLEVEL                                DEFAULT_SHIM_LOGLEVEL


/* PVR features supported by the debug infrastructure*/
#define     DEFAULT_PVR_LOGLEVEL                            DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_PVR_RECORD_LOGLEVEL                     DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_PVR_PLAYBACK_LOGLEVEL                   DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_PVR_CHUNK_INPUT_CONFIG_LOGLEVEL         DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_PVR_MS_INTERFACE_LOGS_LOGLEVEL          DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_PVR_REST_ALL_LOGLEVEL                   DEFAULT_SHIM_LOGLEVEL



#define     DEFAULT_MS_LOGLEVEL                             DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_MEMORY_LOGLEVEL                         DEFAULT_SHIM_LOGLEVEL

/* Audio out */
#define     DEFAULT_AUDIOOUT_LOGLEVEL                       DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_AUDIOOUT_AUDIO_ATTENUATION_LOGLEVEL     DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_AUDIOOUT_AUDIO_DELAY_LOGLEVEL           DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_AUDIOOUT_AUDIO_MUTE_LOGLEVEL            DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_AUDIOOUT_REST_ALL_LOGLEVEL              DEFAULT_SHIM_LOGLEVEL

/* Digital Encoder */
#define     DEFAULT_DENC_LOGLEVEL                           DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DENC_CONFIG_LOGLEVEL                    DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DENC_MACROVISION_LOGLEVEL               DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DENC_REST_ALL_LOGLEVEL                  DEFAULT_SHIM_LOGLEVEL



#define     DEFAULT_SCART_LOGLEVEL                          DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_RFMOD_LOGLEVEL                          DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_HDMI_LOGLEVEL                           DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_SPDIFF_LOGLEVEL                         DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_SYSTEM_LOGLEVEL                         DEFAULT_SHIM_LOGLEVEL

/* User input and User output related features supported by the debug infrastructure. */
#define     DEFAULT_USERIO_LOGLEVEL                         DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_USERIO_IR_FP_KEY_INPUT_LOGLEVEL         DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_USERIO_RF_KEY_INPUT                     DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_USERIO_SSD_LOGLEVEL                     DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_USERIO_FRONTPANEL_LED_LOGLEVEL          DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_USERIO_TEXTDISPLAY_LOGLEVEL             DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_USERIO_REST_ALL_LOGLEVEL                DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_RELAY_LOGLEVEL                          DEFAULT_SHIM_LOGLEVEL

/* Video Output */
#define     DEFAULT_VIDEOOUT_LOGLEVEL                       DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VIDEOOUT_SURFACE_LOGLEVEL               DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VIDEOOUT_VIEWPORT_LOGLEVEL              DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VIDEOOUT_BLENDER_LOGLEVEL               DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VIDEOOUT_ASPECTRATIO_LOGLEVEL           DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VIDEOOUT_DIGITAL_OUTLET_LOGLEVEL        DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VIDEOOUT_REST_ALL_LOGLEVEL              DEFAULT_SHIM_LOGLEVEL



/* AV Output */
#define     DEFAULT_AVOUTPUT_LOGLEVEL                       DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_AVOUTPUT_AVMIXER_LOGLEVEL               DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_AVOUTPUT_AVOUTLET_LOGLEVEL              DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_AVOUTPUT_REST_ALL_LOGLEVEL              DEFAULT_SHIM_LOGLEVEL


/* VBI */
#define     DEFAULT_VBI_LOGLEVEL                            DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VBI_CONFIG_LOGLEVEL                     DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VBI_TTX_LOGLEVEL                        DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VBI_CC_LOGLEVEL                       DEFAULT_SHIM_LOGLEVEL	/* added */
#define     DEFAULT_VBI_CGMS_LOGLEVEL                       DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VBI_WSS_LOGLEVEL                        DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_VBI_REST_ALL_LOGLEVEL                   DEFAULT_SHIM_LOGLEVEL

/* Passive standby */
#define     DEFAULT_POWER_LOGLEVEL                          DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_POWER_CONFIG_LOGLEVEL                   DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_POWER_CONTROL_LOGLEVEL                  DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_POWER_REST_ALL_LOGLEVEL                 DEFAULT_SHIM_LOGLEVEL


#define     DEFAULT_MASTER_CLOCK_LOGLEVEL                   DEFAULT_SHIM_LOGLEVEL

#define     DEFAULT_DVBCI_LOGLEVEL                          DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_BUFFER_MANAGER_LOGLEVEL         		DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_PANORAMA_LOGLEVEL         				DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_WATERMARKING_LOGLEVEL					DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_DEVICE_CFG_LOGLEVEL         			DEFAULT_SHIM_LOGLEVEL

#define     DEFAULT_UCOS_WRAP_LOGLEVEL                      DEFAULT_SHIM_LOGLEVEL
#define     DEFAULT_CDIPROXY_LOGLEVEL                       DEFAULT_SHIM_LOGLEVEL

/* ES Processing features*/
#define     DEFAULT_ESPROCESSOR_LOGLEVEL                    DEFAULT_SHIM_LOGLEVEL

typedef void debug_msg(SHIM_COMPOSITE_PRODUCT product_id,int loglevel, int timestamp_enable, char *function, int line, char *msg,...) ;
/* Function prototypes */
int ShimDebugOpenCalls(debug_msg *dbg_func,char *function, int line, int component,char *name, int flags);
int ShimDebugCloseCalls(debug_msg *dbg_func,char *function, int line, int component,int fd);
int ShimDebugIoctls(debug_msg *dbg_func,char *function, int line, int component, int fd, char *arglist, int request,...);
void ShimDebugLogMsg(SHIM_COMPOSITE_PRODUCT product_id,int loglevel, int timestamp_enable, char *function, int line, char *msg,...);

typedef struct
{
    char token_name[SHIM_TOKEN_LENGTH];
    SHIM_COMPONENTS component_id;
    SHIM_COMPONENTS base_component;
}StringToIntegerMap;

#ifdef RELEASE_BUILD_TO_CUSTOMER
/*#define SHIM_COMPILE_TIME_DEBUG_SUPPORT */
#endif

#ifdef SHIM_ENABLE_FAST_DEBUG_TRACES
#define T_DBG(X) LogDataToRAM  X
extern void LogDataToRAM(unsigned long  int filter,unsigned long  int parameter_def, const unsigned long  int key_identifier,  ... );
#endif

/* Currently we are defining these macros here, has to move this to makefile/defines.mk */
/*------------------------------------------------------------------------------------------- */
/* When SHIM_RUNTIME_DEBUG_SUPPORT is defined, shim DebugMonitorTask will be created which periodically
monitors the debug configuration present in debug.cfg file. In this case, during run time itself user can use telnet/hyperterminal
to modify the debug.cfg file and modify the debug configuration */
/*#define SHIM_RUNTIME_DEBUG_SUPPORT*/

/* When SHIM_COMPILE_TIME_DEBUG_SUPPORT is defined, shim DebugMonitorTask will not be created. You will be
getting the debug logs based on the default values selected in gShimComponentDbgLoglevels. */
/*#define SHIM_COMPILE_TIME_DEBUG_SUPPORT*/

#if (defined(SHIM_RUNTIME_DEBUG_SUPPORT) || defined(SHIM_COMPILE_TIME_DEBUG_SUPPORT))

#define UCOS_WRAP_DBG(feature,loglevel,...)      \
do {   \
        if (loglevel & gShimComponentDbgLoglevels[COMPONENT_UCOS_WRAP]) \
    {   \
            ShimDebugLogMsg(UCOS_WRAP_PRODUCT,loglevel & gShimComponentDbgLoglevels[COMPONENT_UCOS_WRAP], \
                            gShimComponentDbgLoglevels[COMPONENT_UCOS_WRAP], \
                            (char *)__FUNCTION__,__LINE__,__VA_ARGS__); \
    } \
} while (0)

#define CDIPROXY_DBG(feature,loglevel,...)      \
do {   \
        if (loglevel & gShimComponentDbgLoglevels[COMPONENT_CDIPROXY]) \
    {   \
            ShimDebugLogMsg(CDI_PROXY_PRODUCT,loglevel & gShimComponentDbgLoglevels[COMPONENT_CDIPROXY], \
                            gShimComponentDbgLoglevels[COMPONENT_CDIPROXY], \
                            (char *)__FUNCTION__,__LINE__,__VA_ARGS__); \
    } \
} while (0)

#define SHIM_DBG(feature,loglevel,...)      \
do {   \
        if (loglevel & gShimComponentDbgLoglevels[feature]) \
        {   \
            ShimDebugLogMsg(SHIM_PRODUCT,loglevel & gShimComponentDbgLoglevels[feature], \
                                    gShimComponentDbgLoglevels[feature], \
                                    (char *)__FUNCTION__,__LINE__,__VA_ARGS__); \
        } \
} while (0)


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT

#define SHIM_DBG_COMP(comp,feature,loglevel,...)      \
		do {   \
				if (loglevel & gShimComponentDbgLoglevels[feature]) \
				{	\
					ShimxDebug_ ## comp(SHIM_PRODUCT,loglevel & gShimComponentDbgLoglevels[feature], \
											gShimComponentDbgLoglevels[feature], \
                                            (char *)__FUNCTION__,__LINE__,__VA_ARGS__); \
				} \
		} while (0)

/*********************Xdebug Support*****************************/
#define TUNER_DBG(feature,loglevel,...)                SHIM_DBG_COMP(tuner,COMPONENT_TUNER,loglevel,__VA_ARGS__)
#define IPFRONTEND_DBG(feature,loglevel,...)           SHIM_DBG_COMP(ipfe,COMPONENT_IPFRONTEND,loglevel,__VA_ARGS__)
#define CLOCKSYNC_DBG(feature,loglevel,...)            SHIM_DBG_COMP(clsync,COMPONENT_CLOCKSYNC,loglevel,__VA_ARGS__)
#define MODEM_DBG(feature,loglevel,...)                SHIM_DBG_COMP(modem,feature,loglevel,__VA_ARGS__)
#define AUDIODECODER_DBG(feature,loglevel,...)         SHIM_DBG_COMP(audio,COMPONENT_AUDIODECODER,loglevel,__VA_ARGS__)
#define AUDIOENCODER_DBG(feature,loglevel,...)         SHIM_DBG_COMP(audioenc,COMPONENT_AUDIOENCODER,loglevel,__VA_ARGS__)
#define VIDEODECODER_DBG(feature,loglevel,...)         SHIM_DBG_COMP(video,feature,loglevel,__VA_ARGS__)
#define VIDEOENCODER_DBG(feature,loglevel,...)         SHIM_DBG_COMP(videoenc,feature,loglevel,__VA_ARGS__)
#define DEMUX_DBG(feature,loglevel,...)                SHIM_DBG_COMP(demux,feature,loglevel,__VA_ARGS__)
#define DEMUX_PES_DBG(feature,loglevel,...)            SHIM_DBG_COMP(dpes,feature,loglevel,__VA_ARGS__)
#define USB_DBG(feature,loglevel,...)                  SHIM_DBG_COMP(usb,COMPONENT_USB,loglevel,__VA_ARGS__)
#define REMUX_DBG(feature,loglevel,...)                SHIM_DBG_COMP(remux,COMPONENT_REMUX,loglevel,__VA_ARGS__)
#define MUXER_DBG(feature,loglevel,...)                SHIM_DBG_COMP(muxer,COMPONENT_MUXER,loglevel,__VA_ARGS__)
#define PVR_DBG(feature,loglevel,...)                  SHIM_DBG_COMP(pvr,feature,loglevel,__VA_ARGS__)
#define MS_DBG(feature,loglevel,...)                   SHIM_DBG_COMP(ms,COMPONENT_MS,loglevel,__VA_ARGS__)
#define MEMORY_DBG(feature,loglevel,...)               SHIM_DBG_COMP(memory,COMPONENT_MEMORY,loglevel,__VA_ARGS__)
#define AUDIOOUT_DBG(feature,loglevel,...)             SHIM_DBG_COMP(audioout,feature,loglevel,__VA_ARGS__)
#define DENC_DBG(feature,loglevel,...)                 SHIM_DBG_COMP(denc,feature,loglevel,__VA_ARGS__)
#define SCART_DBG(feature,loglevel,...)                SHIM_DBG_COMP(scart,COMPONENT_SCART,loglevel,__VA_ARGS__)
#define RFMOD_DBG(feature,loglevel,...)                SHIM_DBG_COMP(rfmod,COMPONENT_RFMOD,loglevel,__VA_ARGS__)
#define HDMI_DBG(feature,loglevel,...)                 SHIM_DBG_COMP(hdmi,COMPONENT_HDMI,loglevel,__VA_ARGS__)
#define SPDIFF_DBG(feature,loglevel,...)               SHIM_DBG_COMP(spdif,COMPONENT_SPDIFF,loglevel,__VA_ARGS__)
#define SYSTEM_DBG(feature,loglevel,...)               SHIM_DBG_COMP(system,COMPONENT_SYSTEM,loglevel,__VA_ARGS__)
#define USERIO_DBG(feature,loglevel,...)               SHIM_DBG_COMP(userio,feature,loglevel,__VA_ARGS__)
#define VIDEOOUT_DBG(feature,loglevel,...)             SHIM_DBG_COMP(videoout,feature,loglevel,__VA_ARGS__)
#define AVOUTPUT_DBG(feature,loglevel,...)             SHIM_DBG_COMP(avoutput,feature,loglevel,__VA_ARGS__)
#define VBI_DBG(feature,loglevel,...)                  SHIM_DBG_COMP(vbi,feature,loglevel,__VA_ARGS__)
#define POWER_DBG(feature, loglevel, ...)              SHIM_DBG_COMP(power,feature,loglevel,__VA_ARGS__)
#define CI_DBG(feature, loglevel, ...)                 SHIM_DBG_COMP(ci,COMPONENT_DVBCI,loglevel,__VA_ARGS__)
#define SHIM_BUFFER_MANAGER(feature, loglevel, ...)    SHIM_DBG_COMP(buffer,COMPONENT_BUFFER_MANAGER,loglevel,__VA_ARGS__)
#define DEVICE_CFG_DBG(feature, loglevel, ...)         SHIM_DBG_COMP(deviceCfg,COMPONENT_DEVICE_CFG,loglevel,__VA_ARGS__)
#define WATERMARKING_DBG(feature, loglevel, ...)       SHIM_DBG_COMP(watermarking,COMPONENT_WATERMARKING,loglevel,__VA_ARGS__)
#define PANORAMA_DBG(feature, loglevel, ...)           SHIM_DBG(COMPONENT_PANORAMA,loglevel,__VA_ARGS__)
#define ESPROCESSOR_DBG(feature, loglevel, ...)        SHIM_DBG_COMP(esprocessor,COMPONENT_ESPROCESSOR,loglevel,__VA_ARGS__)
#define SOFTDISRUPT_DBG(feature,loglevel,...)          SHIM_DBG_COMP(softdisrupt,COMPONENT_SOFTDISRUPT,loglevel,__VA_ARGS__)

#else

#define TUNER_DBG(feature,loglevel,...)                SHIM_DBG(COMPONENT_TUNER,loglevel,__VA_ARGS__)
#define IPFRONTEND_DBG(feature,loglevel,...)           SHIM_DBG(COMPONENT_IPFRONTEND,loglevel,__VA_ARGS__)
#define CLOCKSYNC_DBG(feature,loglevel,...)            SHIM_DBG(COMPONENT_CLOCKSYNC,loglevel,__VA_ARGS__)
#define MODEM_DBG(feature,loglevel,...)                SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define AUDIODECODER_DBG(feature,loglevel,...)         SHIM_DBG(COMPONENT_AUDIODECODER,loglevel,__VA_ARGS__)
#define AUDIOENCODER_DBG(feature,loglevel,...)         SHIM_DBG(COMPONENT_AUDIOENCODER,loglevel,__VA_ARGS__)
#define VIDEODECODER_DBG(feature,loglevel,...)         SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define VIDEOENCODER_DBG(feature,loglevel,...)         SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define DEMUX_DBG(feature,loglevel,...)                SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define DEMUX_PES_DBG(feature,loglevel,...)            SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define USB_DBG(feature,loglevel,...)                  SHIM_DBG(COMPONENT_USB,loglevel,__VA_ARGS__)
#define REMUX_DBG(feature,loglevel,...)                SHIM_DBG(COMPONENT_REMUX,loglevel,__VA_ARGS__)
#define MUXER_DBG(feature,loglevel,...)                SHIM_DBG(COMPONENT_MUXER,loglevel,__VA_ARGS__)
#define PVR_DBG(feature,loglevel,...)                  SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define MS_DBG(feature,loglevel,...)                   SHIM_DBG(COMPONENT_MS,loglevel,__VA_ARGS__)
#define MEMORY_DBG(feature,loglevel,...)               SHIM_DBG(COMPONENT_MEMORY,loglevel,__VA_ARGS__)
#define AUDIOOUT_DBG(feature,loglevel,...)             SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define DENC_DBG(feature,loglevel,...)                 SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define SCART_DBG(feature,loglevel,...)                SHIM_DBG(COMPONENT_SCART,loglevel,__VA_ARGS__)
#define RFMOD_DBG(feature,loglevel,...)                SHIM_DBG(COMPONENT_RFMOD,loglevel,__VA_ARGS__)
#define HDMI_DBG(feature,loglevel,...)                 SHIM_DBG(COMPONENT_HDMI,loglevel,__VA_ARGS__)
#define SPDIFF_DBG(feature,loglevel,...)               SHIM_DBG(COMPONENT_SPDIFF,loglevel,__VA_ARGS__)
#define SYSTEM_DBG(feature,loglevel,...)               SHIM_DBG(COMPONENT_SYSTEM,loglevel,__VA_ARGS__)
#define USERIO_DBG(feature,loglevel,...)               SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define VIDEOOUT_DBG(feature,loglevel,...)             SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define AVOUTPUT_DBG(feature,loglevel,...)             SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define VBI_DBG(feature,loglevel,...)                  SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define POWER_DBG(feature, loglevel, ...)              SHIM_DBG(feature,loglevel,__VA_ARGS__)
#define CI_DBG(feature, loglevel, ...)                 SHIM_DBG(COMPONENT_DVBCI,loglevel,__VA_ARGS__)
#define SHIM_BUFFER_MANAGER(feature, loglevel, ...)    SHIM_DBG(COMPONENT_BUFFER_MANAGER,loglevel,__VA_ARGS__)
#define DEVICE_CFG_DBG(feature, loglevel, ...)         SHIM_DBG(COMPONENT_DEVICE_CFG,loglevel,__VA_ARGS__)
#define PANORAMA_DBG(feature, loglevel, ...)           SHIM_DBG(COMPONENT_PANORAMA,loglevel,__VA_ARGS__)
#define WATERMARKING_DBG(feature, loglevel, ...)       SHIM_DBG(COMPONENT_WATERMARKING,loglevel,__VA_ARGS__)
#define ESPROCESSOR_DBG(feature, loglevel, ...)        SHIM_DBG(COMPONENT_ESPROCESSOR,loglevel,__VA_ARGS__)
#define SOFTDISRUPT_DBG(feature,loglevel,...)          SHIM_DBG(COMPONENT_SOFTDISRUPT,loglevel,__VA_ARGS__)

#endif

#ifndef STBS

#define TUNER_IOCTL(fd,request,...)                    ShimDebugIoctls(SHIM_XDebugLogFunc(tuner),(char *)__FUNCTION__,__LINE__,COMPONENT_TUNER,fd,#request,request,__VA_ARGS__)
#define IPFRONTEND_IOCTL(fd,request,...)               ShimDebugIoctls(SHIM_XDebugLogFunc(ipfe),(char *)__FUNCTION__,__LINE__,COMPONENT_IPFRONTEND,fd,#request,request,__VA_ARGS__)
#define CLOCKSYNC_IOCTL(fd,request,...)                ShimDebugIoctls(SHIM_XDebugLogFunc(clsync),(char *)__FUNCTION__,__LINE__,COMPONENT_CLOCKSYNC,fd,#request,request,__VA_ARGS__)
#define MASTER_CLOCK_IOCTL(fd,request,...)                ShimDebugIoctls(SHIM_XDebugLogFunc(clsync),(char *)__FUNCTION__,__LINE__,COMPONENT_MASTER_CLOCK,fd,#request,request,__VA_ARGS__)

#define MODEM_CONFIG_IOCTL(fd,request,...)             ShimDebugIoctls(SHIM_XDebugLogFunc(modem),(char *)__FUNCTION__,__LINE__,FEATURE_MODEM_CONFIG,fd,#request,request,__VA_ARGS__)
#define MODEM_PI_IOCTL(fd,request,...)                 ShimDebugIoctls(SHIM_XDebugLogFunc(modem),(char *)__FUNCTION__,__LINE__,FEATURE_MODEM_PARALLEL_INTRUSION,fd,#request,request,__VA_ARGS__)

#define AUDIODECODER_IOCTL(fd,request,...)             ShimDebugIoctls(SHIM_XDebugLogFunc(audio),(char *)__FUNCTION__,__LINE__,COMPONENT_AUDIODECODER,fd,#request,request,__VA_ARGS__)
#define AUDIOENCODER_IOCTL(fd,request,...)             ShimDebugIoctls(SHIM_XDebugLogFunc(audio),(char *)__FUNCTION__,__LINE__,COMPONENT_AUDIOENCODER,fd,#request,request,__VA_ARGS__)
#define PCMPLAYER_IOCTL(fd,request,...)                ShimDebugIoctls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,COMPONENT_AUDIOOUT,fd,#request,request,__VA_ARGS__)
#define VIDEODECODER_IOCTL(fd,request,...)             ShimDebugIoctls(SHIM_XDebugLogFunc(video),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEODECODER,fd,#request,request,__VA_ARGS__)
#define VIDEOENCODER_IOCTL(fd,request,...)             ShimDebugIoctls(SHIM_XDebugLogFunc(videoenc),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOENCODER,fd,#request,request,__VA_ARGS__)
#define CLOSED_CAPTION_IOCTL(fd,request,...)           ShimDebugIoctls(SHIM_XDebugLogFunc(video),(char *)__FUNCTION__,__LINE__,FEATURE_CLOSED_CAPTION,fd,#request,request,__VA_ARGS__)


#define DEMUX_CF_IOCTL(fd,request,...)                 ShimDebugIoctls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_CLOCK_FILTER,fd,#request,request,__VA_ARGS__)
#define DEMUX_ES_IOCTL(fd,request,...)                 ShimDebugIoctls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_ES_FILTER,fd,#request,request,__VA_ARGS__)
#define DEMUX_SF_IOCTL(fd,request,...)                 ShimDebugIoctls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_SECT_FILTER,fd,#request,request,__VA_ARGS__)
#define DEMUX_CONFIG_IOCTL(fd,request,...)             ShimDebugIoctls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_CONFIG,fd,#request,request,__VA_ARGS__)
#define DEMUX_TSCHANNEL_IOCTL(fd,request,...)          ShimDebugIoctls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_TSCHANNEL,fd,#request,request,__VA_ARGS__)
#define DEMUX_TPID_IOCTL(fd,request,...)               ShimDebugIoctls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_TPID,fd,#request,request,__VA_ARGS__)


#define USB_IOCTL(fd,request,...)                      ShimDebugIoctls(SHIM_XDebugLogFunc(usb),(char *)__FUNCTION__,__LINE__,COMPONENT_USB,fd,#request,request,__VA_ARGS__)
#define REMUX_IOCTL(fd,request,...)                    ShimDebugIoctls(SHIM_XDebugLogFunc(remux),(char *)__FUNCTION__,__LINE__,COMPONENT_REMUX,fd,#request,request,__VA_ARGS__)
#define MUXER_IOCTL(fd,request,...)                    ShimDebugIoctls(SHIM_XDebugLogFunc(remux),(char *)__FUNCTION__,__LINE__,COMPONENT_MUXER,fd,#request,request,__VA_ARGS__)
#define MEMORY_IOCTL(fd,request,...)                   ShimDebugIoctls(SHIM_XDebugLogFunc(memory),(char *)__FUNCTION__,__LINE__,COMPONENT_MEMORY,fd,#request,request,__VA_ARGS__)

#define AUDIOOUT_ATTENUATION_IOCTL(fd,request,...)     ShimDebugIoctls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,FEATURE_AUDIOOUT_AUDIO_ATTENUATION,fd,#request,request,__VA_ARGS__)
#define AUDIOOUT_MIXER_IOCTL(fd,request,...)           ShimDebugIoctls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,FEATURE_AUDIOOUT_REST_ALL,fd,#request,request,__VA_ARGS__)
#define AUDIOOUT_MUTE_IOCTL(fd,request,...)            ShimDebugIoctls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,FEATURE_AUDIOOUT_AUDIO_MUTE,fd,#request,request,__VA_ARGS__)


#define DENC_MACROVISION_IOCTL(fd,request,...)         ShimDebugIoctls(SHIM_XDebugLogFunc(denc),(char *)__FUNCTION__,__LINE__,FEATURE_DENC_MACROVISION,fd,#request,request,__VA_ARGS__)
#define DENC_CONFIG_IOCTL(fd,request,...)              ShimDebugIoctls(SHIM_XDebugLogFunc(denc),(char *)__FUNCTION__,__LINE__,FEATURE_DENC_CONFIG,fd,#request,request,__VA_ARGS__)

#define SCART_IOCTL(fd,request,...)                    ShimDebugIoctls(SHIM_XDebugLogFunc(scart),(char *)__FUNCTION__,__LINE__,COMPONENT_SCART,fd,#request,request,__VA_ARGS__)
#define RFMOD_IOCTL(fd,request,...)                    ShimDebugIoctls(SHIM_XDebugLogFunc(rfmod),(char *)__FUNCTION__,__LINE__,COMPONENT_RFMOD,fd,#request,request,__VA_ARGS__)

#define HDMI_IOCTL(fd,request,...)                     ShimDebugIoctls(SHIM_XDebugLogFunc(hdmi),(char *)__FUNCTION__,__LINE__,COMPONENT_HDMI,fd,#request,request,__VA_ARGS__)
#define SPDIFF_IOCTL(fd,request,...)                   ShimDebugIoctls(SHIM_XDebugLogFunc(spdif),(char *)__FUNCTION__,__LINE__,COMPONENT_SPDIFF,fd,#request,request,__VA_ARGS__)
#define SYSTEM_IOCTL(fd,request,...)                   ShimDebugIoctls(SHIM_XDebugLogFunc(system),(char *)__FUNCTION__,__LINE__,COMPONENT_SYSTEM,fd,#request,request,__VA_ARGS__)

#define USERIO_FP_LED_IOCTL(fd,request,...)            ShimDebugIoctls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_FRONTPANEL_LED,fd,#request,request,__VA_ARGS__)
#define USERIO_IR_FP_KEYS_IOCTL(fd,request,...)        ShimDebugIoctls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_IR_FP_KEY_INPUT,fd,#request,request,__VA_ARGS__)
#define USERIO_RF_KEYS_IOCTL(fd,request,...)           ShimDebugIoctls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_RF_KEY_INPUT,fd,#request,request,__VA_ARGS__)
#define USERIO_TEXT_DISP_IOCTL(fd,request,...)         ShimDebugIoctls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_TEXTDISPLAY,fd,#request,request,__VA_ARGS__)
#define USERIO_SSD_IOCTL(fd,request,...)               ShimDebugIoctls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_SSD,fd,#request,request,__VA_ARGS__)
#define USERIO_SWITCH_IOCTL(fd,request,...)            ShimDebugIoctls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_REST_ALL,fd,#request,request,__VA_ARGS__)


#define VIDEOOUT_VIEWPORT_IOCTL(fd,request,...)        ShimDebugIoctls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_VIEWPORT,fd,#request,request,__VA_ARGS__)
#define VIDEOOUT_BLENDER_IOCTL(fd,request,...)         ShimDebugIoctls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_BLENDER,fd,#request,request,__VA_ARGS__)
#define VIDEOOUT_SURFACE_IOCTL(fd,request,...)         ShimDebugIoctls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_SURFACE,fd,#request,request,__VA_ARGS__)
#define VIDEOOUT_DIGITAL_OUTLET_IOCTL(fd,request,...)  ShimDebugIoctls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_DIGITAL_OUTLET,fd,#request,request,__VA_ARGS__)

#define AVOUTPUT_AVOUTLET_IOCTL(fd,request,...)        ShimDebugIoctls(SHIM_XDebugLogFunc(avoutput),(char *)__FUNCTION__,__LINE__,FEATURE_AVOUTPUT_AVOUTLET,fd,#request,request,__VA_ARGS__)
#define AVOUTPUT_AVMIXER_IOCTL(fd,request,...)         ShimDebugIoctls(SHIM_XDebugLogFunc(avoutput),(char *)__FUNCTION__,__LINE__,FEATURE_AVOUTPUT_AVMIXER,fd,#request,request,__VA_ARGS__)


#define VBI_CONFIG_IOCTL(fd,request,...)               ShimDebugIoctls(SHIM_XDebugLogFunc(vbi),(char *)__FUNCTION__,__LINE__,FEATURE_VBI_CONFIG,fd,#request,request,__VA_ARGS__)
#define VBI_TTX_IOCTL(fd,request,...)                  ShimDebugIoctls(SHIM_XDebugLogFunc(vbi),(char *)__FUNCTION__,__LINE__,FEATURE_VBI_TTX,fd,#request,request,__VA_ARGS__)
#define VBI_CGMS_IOCTL(fd,request,...)                 ShimDebugIoctls(SHIM_XDebugLogFunc(vbi),(char *)__FUNCTION__,__LINE__,FEATURE_VBI_CGMS,fd,#request,request,__VA_ARGS__)
#define VBI_WSS_IOCTL(fd,request,...)                  ShimDebugIoctls(SHIM_XDebugLogFunc(vbi),(char *)__FUNCTION__,__LINE__,FEATURE_VBI_WSS,fd,#request,request,__VA_ARGS__)

#define POWER_CONTROL_IOCTL(fd,request,...)            ShimDebugIoctls(SHIM_XDebugLogFunc(power),(char *)__FUNCTION__,__LINE__,FEATURE_POWER_CONTROL,fd,#request,request,__VA_ARGS__)
#define POWER_CONFIG_IOCTL(fd,request,...)             ShimDebugIoctls(SHIM_XDebugLogFunc(power),(char *)__FUNCTION__,__LINE__,FEATURE_POWER_CONFIG,fd,#request,request,__VA_ARGS__)

#define DVBCI_IOCTL(fd,request,...)                    ShimDebugIoctls(SHIM_XDebugLogFunc(ci),(char *)__FUNCTION__,__LINE__,COMPONENT_DVBCI,fd,#request,request,__VA_ARGS__)
#define WATERMARKING_IOCTL(fd,request,...)             ShimDebugIoctls(SHIM_XDebugLogFunc(watermarking),(char *)__FUNCTION__,__LINE__,COMPONENT_WATERMARKING,fd,#request,request,__VA_ARGS__)
#define AUDIOCAPTURE_IOCTL(fd,request,...)             ShimDebugIoctls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,FEATURE_AUDIO_CAPTURE,fd,#request,request,__VA_ARGS__)
#define ESPROCESSOR_IOCTL(fd,request,...)              ShimDebugIoctls(SHIM_XDebugLogFunc(esprocessor),(char *)__FUNCTION__,__LINE__,COMPONENT_ESPROCESSOR,fd,#request,request,__VA_ARGS__)



#define TUNER_OPEN(name,flags)                             ShimDebugOpenCalls(SHIM_XDebugLogFunc(tuner),(char *)__FUNCTION__,__LINE__,COMPONENT_TUNER,(char *)name,flags)
#define IPFRONTEND_OPEN(name,flags)                        ShimDebugOpenCalls(SHIM_XDebugLogFunc(ipfe),(char *)__FUNCTION__,__LINE__,COMPONENT_IPFRONTEND,(char *)name,flags)
#define CLOCKSYNC_OPEN(name,flags)                         ShimDebugOpenCalls(SHIM_XDebugLogFunc(clsync),(char *)__FUNCTION__,__LINE__,COMPONENT_CLOCKSYNC,(char *)name,flags)
#define MASTER_CLOCK_OPEN(name,flags)                         ShimDebugOpenCalls(SHIM_XDebugLogFunc(clsync),(char *)__FUNCTION__,__LINE__,COMPONENT_MASTER_CLOCK,(char *)name,flags)
#define MODEM_OPEN(name,flags)                             ShimDebugOpenCalls(SHIM_XDebugLogFunc(modem),(char *)__FUNCTION__,__LINE__,FEATURE_MODEM_CONFIG,(char *)name,flags)

#define AUDIODECODER_OPEN(name,flags)                      ShimDebugOpenCalls(SHIM_XDebugLogFunc(audio),(char *)__FUNCTION__,__LINE__,COMPONENT_AUDIODECODER,(char *)name,flags)
#define AUDIOENCODER_OPEN(name,flags)                      ShimDebugOpenCalls(SHIM_XDebugLogFunc(audioenc),(char *)__FUNCTION__,__LINE__,COMPONENT_AUDIOENCODER,(char *)name,flags)
#define PCMPLAYER_OPEN(name,flags)                         ShimDebugOpenCalls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,FEATURE_AUDIOOUT_REST_ALL,(char *)name,flags)

#define VIDEODECODER_OPEN(name,flags)   ShimDebugOpenCalls(SHIM_XDebugLogFunc(video),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEODECODER,(char *)name,flags)
#define VIDEOENCODER_OPEN(name,flags)   ShimDebugOpenCalls(SHIM_XDebugLogFunc(video),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEODECODER,(char *)name,flags)


#define DEMUX_CF_OPEN(name,flags)                          ShimDebugOpenCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_CLOCK_FILTER,(char *)name,flags)
#define DEMUX_ES_OPEN(name,flags)                          ShimDebugOpenCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_ES_FILTER,(char *)name,flags)
#define DEMUX_OPEN(name,flags)                             ShimDebugOpenCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_CONFIG,(char *)name,flags)
#define DEMUX_SF_OPEN(name,flags)                         ShimDebugOpenCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_SECT_FILTER,(char *)name,flags)
#define DEMUX_TPID_OPEN(name,flags)                        ShimDebugOpenCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_TPID,(char *)name,flags)
#define DEMUX_TSCHANNEL_OPEN(name,flags)                   ShimDebugOpenCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_TSCHANNEL,(char *)name,flags)

#define USB_OPEN(name,flags)                               ShimDebugOpenCalls(SHIM_XDebugLogFunc(usb),(char *)__FUNCTION__,__LINE__,COMPONENT_USB,(char *)name,flags)
#define REMUX_OPEN(name,flags)                             ShimDebugOpenCalls(SHIM_XDebugLogFunc(remux),(char *)__FUNCTION__,__LINE__,COMPONENT_REMUX,(char *)name,flags)
#define MUXER_OPEN(name,flags)                             ShimDebugOpenCalls(SHIM_XDebugLogFunc(muxer),(char *)__FUNCTION__,__LINE__,COMPONENT_MUXER,(char *)name,flags)
#define MEMORY_OPEN(name,flags)                            ShimDebugOpenCalls(SHIM_XDebugLogFunc(memory),(char *)__FUNCTION__,__LINE__,COMPONENT_MEMORY,(char *)name,flags)
#define AUDIOOUT_OPEN(name,flags)                          ShimDebugOpenCalls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,FEATURE_AUDIOOUT_REST_ALL,(char *)name,flags)

#define DENC_OPEN(name,flags)                              ShimDebugOpenCalls(SHIM_XDebugLogFunc(denc),(char *)__FUNCTION__,__LINE__,FEATURE_DENC_CONFIG,(char *)name,flags)
#define RFMOD_OPEN(name,flags)                             ShimDebugOpenCalls(SHIM_XDebugLogFunc(rfmod),(char *)__FUNCTION__,__LINE__,COMPONENT_RFMOD,(char *)name,flags)
#define SCART_OPEN(name,flags)                             ShimDebugOpenCalls(SHIM_XDebugLogFunc(scart),(char *)__FUNCTION__,__LINE__,COMPONENT_SCART,(char *)name,flags)
#define HDMI_OPEN(name,flags)                              ShimDebugOpenCalls(SHIM_XDebugLogFunc(hdmi),(char *)__FUNCTION__,__LINE__,COMPONENT_HDMI,(char *)name,flags)
#define SPDIFF_OPEN(name,flags)                            ShimDebugOpenCalls(SHIM_XDebugLogFunc(spdif),(char *)__FUNCTION__,__LINE__,COMPONENT_SPDIFF,(char *)name,flags)
#define SYSTEM_OPEN(name,flags)                            ShimDebugOpenCalls(SHIM_XDebugLogFunc(system),(char *)__FUNCTION__,__LINE__,COMPONENT_SYSTEM,(char *)name,flags)

#define USERIO_FP_LED_OPEN(name,flags)                     ShimDebugOpenCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_FRONTPANEL_LED,(char *)name,flags)
#define USERIO_IR_FP_KEY_OPEN(name,flags)                  ShimDebugOpenCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_IR_FP_KEY_INPUT,(char *)name,flags)
#define USERIO_RF_KEY_OPEN(name,flags)                     ShimDebugOpenCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_RF_KEY_INPUT,(char *)name,flags)
#define USERIO_SSD_OPEN(name,flags)                        ShimDebugOpenCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_SSD,(char *)name,flags)
#define USERIO_TEXT_DISPLAY_OPEN(name,flags)               ShimDebugOpenCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_TEXTDISPLAY,(char *)name,flags)
#define USERIO_OPEN(name,flags)                            ShimDebugOpenCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_REST_ALL,(char *)name,flags)
#define USERIO_SWITCH_OPEN(name,flags)                     ShimDebugOpenCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_REST_ALL,(char *)name,flags)

#define VIDEOOUT_DIGITAL_OUTLET_OPEN(name,flags)           ShimDebugOpenCalls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_DIGITAL_OUTLET,(char *)name,flags)
#define VIDEOOUT_BLENDER_OPEN(name,flags)                  ShimDebugOpenCalls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_BLENDER,(char *)name,flags)
#define VIDEOOUT_VIEWPORT_OPEN(name,flags)                 ShimDebugOpenCalls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_VIEWPORT,(char *)name,flags)
#define VIDEOOUT_SURFACE_OPEN(name,flags)                  ShimDebugOpenCalls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_SURFACE,(char *)name,flags)

#define AVOUTPUT_AVOUTLET_OPEN(name,flags)                 ShimDebugOpenCalls(SHIM_XDebugLogFunc(avoutput),(char *)__FUNCTION__,__LINE__,FEATURE_AVOUTPUT_AVOUTLET,(char *)name,flags)
#define AVOUTPUT_AVMIXER_OPEN(name,flags)                  ShimDebugOpenCalls(SHIM_XDebugLogFunc(avoutput),(char *)__FUNCTION__,__LINE__,FEATURE_AVOUTPUT_AVMIXER,(char *)name,flags)

#define VBI_OPEN(name,flags)                               ShimDebugOpenCalls(SHIM_XDebugLogFunc(vbi),(char *)__FUNCTION__,__LINE__,FEATURE_VBI_CONFIG,(char *)name,flags)
#define POWER_OPEN(name,flags)                             ShimDebugOpenCalls(SHIM_XDebugLogFunc(power),(char *)__FUNCTION__,__LINE__,FEATURE_POWER_CONFIG,(char *)name,flags)
#define DVBCI_OPEN(name,flags)                             ShimDebugOpenCalls(SHIM_XDebugLogFunc(ci),(char *)__FUNCTION__,__LINE__,COMPONENT_DVBCI,(char *)name,flags)
#define WATERMARKING_OPEN(name,flags)                      ShimDebugOpenCalls(SHIM_XDebugLogFunc(watermarking),(char *)__FUNCTION__,__LINE__,COMPONENT_WATERMARKING,(char *)name,flags)
#define AUDIOCAPTURE_OPEN(name,flags)                      ShimDebugOpenCalls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,FEATURE_AUDIO_CAPTURE,(char *)name,flags)
#define ESPROCESSOR_OPEN(name,flags)                       ShimDebugOpenCalls(SHIM_XDebugLogFunc(esprocessor),(char *)__FUNCTION__,__LINE__,COMPONENT_ESPROCESSOR,(char *)name,flags)


#define TUNER_CLOSE(fd)                                    ShimDebugCloseCalls(SHIM_XDebugLogFunc(tuner),(char *)__FUNCTION__,__LINE__,COMPONENT_TUNER,fd)
#define IPFRONTEND_CLOSE(fd)                               ShimDebugCloseCalls(SHIM_XDebugLogFunc(ipfe),(char *)__FUNCTION__,__LINE__,COMPONENT_IPFRONTEND,fd)
#define CLOCKSYNC_CLOSE(fd)                                ShimDebugCloseCalls(SHIM_XDebugLogFunc(clsync),(char *)__FUNCTION__,__LINE__,COMPONENT_CLOCKSYNC,fd)
#define MASTER_CLOCK_CLOSE(fd)                             ShimDebugCloseCalls(SHIM_XDebugLogFunc(clsync),(char *)__FUNCTION__,__LINE__,COMPONENT_MASTER_CLOCK,fd)
#define MODEM_CLOSE(fd)                                    ShimDebugCloseCalls(SHIM_XDebugLogFunc(modem),(char *)__FUNCTION__,__LINE__,FEATURE_MODEM_CONFIG,fd)
#define AUDIODECODER_CLOSE(fd)                             ShimDebugCloseCalls(SHIM_XDebugLogFunc(audio),(char *)__FUNCTION__,__LINE__,COMPONENT_AUDIODECODER,fd)
#define AUDIOENCODER_CLOSE(fd)                             ShimDebugCloseCalls(SHIM_XDebugLogFunc(audio),(char *)__FUNCTION__,__LINE__,COMPONENT_AUDIOENCODER,fd)
#define PCMPLAYER_CLOSE(fd)                                ShimDebugCloseCalls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,FEATURE_AUDIOOUT_REST_ALL,fd)
#define VIDEODECODER_CLOSE(fd)                             ShimDebugCloseCalls(SHIM_XDebugLogFunc(video),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEODECODER,fd)
#define VIDEOENCODER_CLOSE(fd)                             ShimDebugCloseCalls(SHIM_XDebugLogFunc(video),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOENCODER,fd)

#define DEMUX_SF_CLOSE(fd)                                 ShimDebugCloseCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_SECT_FILTER,fd)
#define DEMUX_CF_CLOSE(fd)                                 ShimDebugCloseCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_CLOCK_FILTER,fd)
#define DEMUX_ES_CLOSE(fd)                                 ShimDebugCloseCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_ES_FILTER,fd)
#define DEMUX_TSCHANNEL_CLOSE(fd)                          ShimDebugCloseCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_TSCHANNEL,fd)
#define DEMUX_TPID_CLOSE(fd)                               ShimDebugCloseCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_TPID,fd)
#define DEMUX_CLOSE(fd)                                    ShimDebugCloseCalls(SHIM_XDebugLogFunc(demux),(char *)__FUNCTION__,__LINE__,FEATURE_DMX_CONFIG,fd)

#define USB_CLOSE(fd)                                      ShimDebugCloseCalls(SHIM_XDebugLogFunc(usb),(char *)__FUNCTION__,__LINE__,COMPONENT_USB,fd)
#define REMUX_CLOSE(fd)                                    ShimDebugCloseCalls(SHIM_XDebugLogFunc(remux),(char *)__FUNCTION__,__LINE__,COMPONENT_REMUX,fd)
#define MUXER_CLOSE(fd)                                    ShimDebugCloseCalls(SHIM_XDebugLogFunc(muxer),(char *)__FUNCTION__,__LINE__,COMPONENT_MUXER,fd)
#define MEMORY_CLOSE(fd)                                   ShimDebugCloseCalls(SHIM_XDebugLogFunc(memory),(char *)__FUNCTION__,__LINE__,COMPONENT_MEMORY,fd)
#define AUDIOOUT_CLOSE(fd)                                 ShimDebugCloseCalls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,COMPONENT_AUDIOOUT,fd)
#define DENC_CLOSE(fd)                                     ShimDebugCloseCalls(SHIM_XDebugLogFunc(denc),(char *)__FUNCTION__,__LINE__,FEATURE_DENC_CONFIG,fd)
#define RFMOD_CLOSE(fd)                                    ShimDebugCloseCalls(SHIM_XDebugLogFunc(rfmod),(char *)__FUNCTION__,__LINE__,COMPONENT_RFMOD,fd)
#define SCART_CLOSE(fd)                                    ShimDebugCloseCalls(SHIM_XDebugLogFunc(scart),(char *)__FUNCTION__,__LINE__,COMPONENT_SCART,fd)
#define HDMI_CLOSE(fd)                                     ShimDebugCloseCalls(SHIM_XDebugLogFunc(hdmi),(char *)__FUNCTION__,__LINE__,COMPONENT_HDMI,fd)
#define SPDIFF_CLOSE(fd)                                   ShimDebugCloseCalls(SHIM_XDebugLogFunc(spdif),(char *)__FUNCTION__,__LINE__,COMPONENT_SPDIFF,fd)
#define SYSTEM_CLOSE(fd)                                   ShimDebugCloseCalls(SHIM_XDebugLogFunc(system),(char *)__FUNCTION__,__LINE__,COMPONENT_SYSTEM,fd)

#define USERIO_FP_LED_CLOSE(fd)                            ShimDebugCloseCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_FRONTPANEL_LED,fd)
#define USERIO_IR_FP_KEY_CLOSE(fd)                         ShimDebugCloseCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_IR_FP_KEY_INPUT,fd)
#define USERIO_RF_KEY_CLOSE(fd)                            ShimDebugCloseCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_RF_KEY_INPUT,fd)
#define USERIO_SSD_CLOSE(fd)                               ShimDebugCloseCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_SSD,fd)
#define USERIO_TEXT_CLOSE(fd)                              ShimDebugCloseCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_TEXTDISPLAY,fd)
#define USERIO_SWITCH_CLOSE(fd)                            ShimDebugCloseCalls(SHIM_XDebugLogFunc(userio),(char *)__FUNCTION__,__LINE__,FEATURE_USERIO_REST_ALL,fd)

#define VIDEOOUT_BLENDER_CLOSE(fd)                         ShimDebugCloseCalls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_BLENDER,fd)
#define VIDEOOUT_VIEWPORT_CLOSE(fd)                        ShimDebugCloseCalls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_VIEWPORT,fd)
#define VIDEOOUT_SURFACE_CLOSE(fd)                         ShimDebugCloseCalls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_SURFACE,fd)
#define VIDEOOUT_DIGITAL_OUTLET_CLOSE(fd)                  ShimDebugCloseCalls(SHIM_XDebugLogFunc(videoout),(char *)__FUNCTION__,__LINE__,FEATURE_VIDEOOUT_DIGITAL_OUTLET,fd)

#define AVOUTPUT_AVMIXER_CLOSE(fd)                         ShimDebugCloseCalls(SHIM_XDebugLogFunc(avoutput),(char *)__FUNCTION__,__LINE__,FEATURE_AVOUTPUT_AVMIXER,fd)
#define AVOUTPUT_AVOUTLET_CLOSE(fd)                        ShimDebugCloseCalls(SHIM_XDebugLogFunc(avoutput),(char *)__FUNCTION__,__LINE__,FEATURE_AVOUTPUT_AVOUTLET,fd)

#define VBI_CLOSE(fd)                                      ShimDebugCloseCalls(SHIM_XDebugLogFunc(vbi),(char *)__FUNCTION__,__LINE__,FEATURE_VBI_CONFIG,fd)
#define POWER_CLOSE(fd)                                    ShimDebugCloseCalls(SHIM_XDebugLogFunc(power),(char *)__FUNCTION__,__LINE__,FEATURE_POWER_CONFIG,fd)
#define DVBCI_CLOSE(fd)                                    ShimDebugCloseCalls(SHIM_XDebugLogFunc(ci),(char *)__FUNCTION__,__LINE__,COMPONENT_DVBCI,fd)
#define ESPROCESSOR_CLOSE(fd)                              ShimDebugCloseCalls(SHIM_XDebugLogFunc(esprocessor),(char *)__FUNCTION__,__LINE__,COMPONENT_ESPROCESSOR,fd)
#define AUDIOCAPTURE_CLOSE(fd)                             ShimDebugCloseCalls(SHIM_XDebugLogFunc(audioout),(char *)__FUNCTION__,__LINE__,FEATURE_AUDIO_CAPTURE,fd)

#endif  /* STBS */

#else /* SHIM_RUNTIME_DEBUG_SUPPORT */


#define TUNER_DBG(feature,loglevel,...)
#define IPFRONTEND_DBG(feature,loglevel,...)
#define CLOCKSYNC_DBG(feature,loglevel,...)
#define MODEM_DBG(feature,loglevel,...)
#define AUDIODECODER_DBG(feature,loglevel,...)
#define AUDIOENCODER_DBG(feature,loglevel,...)
#define VIDEODECODER_DBG(feature,loglevel,...)
#define VIDEOENCODER_DBG(feature,loglevel,...)
#define DEMUX_DBG(feature,loglevel,...)
#define DEMUX_PES_DBG(feature,loglevel,...)
#define USB_DBG(feature,loglevel,...)
#define REMUX_DBG(feature,loglevel,...)
#define MUXER_DBG(feature,loglevel,...)
#define PVR_DBG(feature,loglevel,...)
#define MS_DBG(feature,loglevel,...)
#define MEMORY_DBG(feature,loglevel,...)
#define AUDIOOUT_DBG(feature,loglevel,...)
#define DENC_DBG(feature,loglevel,...)
#define RFMOD_DBG(feature,loglevel,...)
#define SCART_DBG(feature,loglevel,...)
#define HDMI_DBG(feature,loglevel,...)
#define SPDIFF_DBG(feature,loglevel,...)
#define SYSTEM_DBG(feature,loglevel,...)
#define USERIO_DBG(feature,loglevel,...)
#define VIDEOOUT_DBG(feature,loglevel,...)
#define AVOUTPUT_DBG(feature,loglevel,...)
#define VBI_DBG(feature,loglevel,...)
#define POWER_DBG(feature,loglevel,...)
#define CI_DBG(feature,loglevel,...)
#define SHIM_BUFFER_MANAGER(feature,loglevel,...)
#define PANORAMA_DBG(feature, loglevel, ...)
#define WATERMARKING_DBG(feature, loglevel, ...)
#define DEVICE_CFG_DBG(feature, loglevel, ...)
#define ESPROCESSOR_DBG(feature, loglevel, ...)
#define SOFTDISRUPT_DBG(feature,loglevel,...)

#endif /* SHIM_RUNTIME_DEBUG_SUPPORT */

#if (defined(STBS) || !defined(SHIM_RUNTIME_DEBUG_SUPPORT))

#define TUNER_IOCTL                     ioctl
#define IPFRONTEND_IOCTL                ioctl
#define CLOCKSYNC_IOCTL                 iCDIP_ioctl_wait
#define MASTER_CLOCK_IOCTL                 ioctl
#define MODEM_CONFIG_IOCTL              ioctl
#define MODEM_PI_IOCTL                  ioctl
#define AUDIODECODER_IOCTL              iCDIP_ioctl_wait
#define  AUDIOENCODER_IOCTL             iCDIP_ioctl_wait
#define PCMPLAYER_IOCTL                 ioctl
#define VIDEODECODER_IOCTL              iCDIP_ioctl_wait
#define VIDEOENCODER_IOCTL              iCDIP_ioctl_wait
#define CLOSED_CAPTION_IOCTL            iCDIP_ioctl_wait
#define DEMUX_CF_IOCTL                  ioctl
#define DEMUX_ES_IOCTL                  ioctl
#define DEMUX_SF_IOCTL                  ioctl
#define DEMUX_CONFIG_IOCTL              ioctl
#define DEMUX_TSCHANNEL_IOCTL           ioctl
#define DEMUX_TPID_IOCTL                ioctl
#define USB_IOCTL                       ioctl
#define REMUX_IOCTL                     iCDIP_ioctl_wait
#define MUXER_IOCTL                     iCDIP_ioctl_wait
#define MEMORY_IOCTL                    ioctl
#define AUDIOOUT_ATTENUATION_IOCTL      ioctl
#define AUDIOOUT_MIXER_IOCTL            ioctl
#define AUDIOOUT_MUTE_IOCTL             ioctl
#define DENC_MACROVISION_IOCTL          ioctl
#define DENC_CONFIG_IOCTL               ioctl
#define RFMOD_IOCTL                     ioctl
#define SCART_IOCTL                     ioctl
#define HDMI_IOCTL                      ioctl
#define SPDIFF_IOCTL                    ioctl
#define SYSTEM_IOCTL                    ioctl
#define USERIO_FP_LED_IOCTL             ioctl
#define USERIO_IR_FP_KEYS_IOCTL         ioctl
#define USERIO_RF_KEYS_IOCTL            ioctl
#define USERIO_TEXT_DISP_IOCTL          ioctl
#define USERIO_SSD_IOCTL                ioctl
#define USERIO_SWITCH_IOCTL             ioctl
#define VIDEOOUT_VIEWPORT_IOCTL         ioctl
#define VIDEOOUT_BLENDER_IOCTL          ioctl
#define VIDEOOUT_SURFACE_IOCTL          ioctl
#define VIDEOOUT_DIGITAL_OUTLET_IOCTL   ioctl
#define AVOUTPUT_AVOUTLET_IOCTL         ioctl
#define AVOUTPUT_AVMIXER_IOCTL          ioctl
#define VBI_CONFIG_IOCTL                ioctl
#define VBI_TTX_IOCTL                   ioctl
#define VBI_CGMS_IOCTL                  ioctl
#define VBI_WSS_IOCTL                   ioctl
#define POWER_CONTROL_IOCTL             ioctl
#define POWER_CONFIG_IOCTL              ioctl
#ifdef  SHIM_USBCAM_DEVICE_SUPPORT
#define DVBCI_IOCTL                     iCDIP_ioctl_wait
#else
#define DVBCI_IOCTL                     ioctl
#endif
#define WATERMARKING_IOCTL              ioctl
#define AUDIOCAPTURE_IOCTL              ioctl
#define ESPROCESSOR_IOCTL               ioctl

#define TUNER_OPEN                      open
#define IPFRONTEND_OPEN                 open
#define CLOCKSYNC_OPEN                  iCDIP_open
#define MASTER_CLOCK_OPEN                  open
#define MODEM_OPEN                      open
#define AUDIODECODER_OPEN               iCDIP_open
#define  AUDIOENCODER_OPEN          iCDIP_open
#define PCMPLAYER_OPEN                  open
#define VIDEODECODER_OPEN               iCDIP_open
#define VIDEOENCODER_OPEN               iCDIP_open
#define DEMUX_CF_OPEN                   open
#define DEMUX_ES_OPEN                   open
#define DEMUX_OPEN                      open
#define DEMUX_SF_OPEN                   open
#define DEMUX_TPID_OPEN                 open
#define DEMUX_TSCHANNEL_OPEN            open
#define USB_OPEN                        open
#define REMUX_OPEN                      iCDIP_open
#define MUXER_OPEN                      iCDIP_open
#define MEMORY_OPEN                     open
#define AUDIOOUT_OPEN                   open
#define DENC_OPEN                       open
#define RFMOD_OPEN                      open
#define SCART_OPEN                      open
#define HDMI_OPEN                       open
#define SPDIFF_OPEN                     open
#define SYSTEM_OPEN                     open
#define USERIO_FP_LED_OPEN              open
#define USERIO_IR_FP_KEY_OPEN           open
#define USERIO_RF_KEY_OPEN              open
#define USERIO_SSD_OPEN                 open
#define USERIO_TEXT_DISPLAY_OPEN        open
#define USERIO_OPEN                     open
#define VIDEOOUT_DIGITAL_OUTLET_OPEN    open
#define VIDEOOUT_BLENDER_OPEN           open
#define VIDEOOUT_VIEWPORT_OPEN          open
#define VIDEOOUT_SURFACE_OPEN           open
#define AVOUTPUT_AVOUTLET_OPEN          open
#define AVOUTPUT_AVMIXER_OPEN           open
#define VBI_OPEN                        open
#define POWER_OPEN                      open
#ifdef  SHIM_USBCAM_DEVICE_SUPPORT
#define DVBCI_OPEN                      iCDIP_open
#else
#define DVBCI_OPEN                      open
#endif
#define WATERMARKING_OPEN               open
#define AUDIOCAPTURE_OPEN               open
#define ESPROCESSOR_OPEN                open


#define TUNER_CLOSE                     close
#define IPFRONTEND_CLOSE                close
#define CLOCKSYNC_CLOSE                 iCDIP_close
#define MASTER_CLOCK_CLOSE                 close
#define MODEM_CLOSE                     close
#define AUDIODECODER_CLOSE              iCDIP_close
#define AUDIOENCODER_CLOSE              iCDIP_close
#define PCMPLAYER_CLOSE                 close
#define VIDEODECODER_CLOSE              iCDIP_close
#define VIDEOENCODER_CLOSE              iCDIP_close
#define DEMUX_SF_CLOSE                  close
#define DEMUX_CF_CLOSE                  close
#define DEMUX_ES_CLOSE                  close
#define DEMUX_TSCHANNEL_CLOSE           close
#define DEMUX_TPID_CLOSE                close
#define DEMUX_CLOSE                     close
#define USB_CLOSE                       close
#define REMUX_CLOSE                     iCDIP_close
#define MUXER_CLOSE                     iCDIP_close
#define MEMORY_CLOSE                    close
#define AUDIOOUT_CLOSE                  close
#define DENC_CLOSE                      close
#define RFMOD_CLOSE                     close
#define SCART_CLOSE                     close
#define HDMI_CLOSE                      close
#define SPDIFF_CLOSE                    close
#define SYSTEM_CLOSE                    close
#define USERIO_FP_LED_CLOSE             close
#define USERIO_IR_FP_KEY_CLOSE          close
#define USERIO_RF_KEY_CLOSE             close
#define USERIO_SSD_CLOSE                close
#define USERIO_TEXT_CLOSE               close
#define USERIO_SWITCH_CLOSE             close
#define VIDEOOUT_BLENDER_CLOSE          close
#define VIDEOOUT_VIEWPORT_CLOSE         close
#define VIDEOOUT_SURFACE_CLOSE          close
#define VIDEOOUT_DIGITAL_OUTLET_CLOSE   close
#define AVOUTPUT_AVMIXER_CLOSE          close
#define AVOUTPUT_AVOUTLET_CLOSE         close
#define VBI_CLOSE                       close
#define POWER_CLOSE                     close
#ifdef  SHIM_USBCAM_DEVICE_SUPPORT
#define DVBCI_CLOSE                     iCDIP_close
#else
#define DVBCI_CLOSE                     close
#endif
#define ESPROCESSOR_CLOSE                close
#define AUDIOCAPTURE_CLOSE      close


#endif /* SHIM_RUNTIME_DEBUG_SUPPORT */


long SHIM_DbgOSGetClockTime(unsigned long *ulmillsec);

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#define SHIM_XDebugLogFunc(component)    ShimxDebug_ ## component


#define SHIM_XDebugLogPrototype(component, component_id)    void  ShimxDebug_ ## component (SHIM_COMPOSITE_PRODUCT product_id,int loglevel, int timestamp_enable, char *function, int line, char *msg,...)


#define SHIM_XDebugLog(component, component_id)    void  ShimxDebug_ ## component (SHIM_COMPOSITE_PRODUCT product_id,int loglevel, int comp_loglevel, char *function, int line, char *msg,...) \
{ \
	extern int SHIM_DeBruijnTable2[];  \
	extern char shim_products[][10];   \
	extern char gc_Shim_log_strings[][8];  \
    char buffer[SHIM_LOG_BUFFER_LENGTH]=""; \
    va_list argptr; \
    int bufferlen=0;\
    uint16_t idx = 0;\
    ULONG ulmillisecs=0;\
    int tmp_loglevel = loglevel;\
    int register_status = 0;\
    static int xdebug_setup=FALSE;\
    XDEBUG_DEFINE_FUNC(ShimxDebug_ ## component)\
\
    /* register with XDEBUG if not registered before */\
    if (xdebug_setup == FALSE)\
    {\
        register_status = XDEBUG_REGISTER(component_id, XFALSE, NORMAL_DEBUG, shim_ver, XDEBUG_UNIT_TEST_NONE);\
        if (register_status == XSTATUS_OK)\
        {\
            xdebug_setup = TRUE;\
        }\
    }\
    idx = SHIM_DeBruijnTable2[(uint32_t)(loglevel * DEBRUJIN_SEQUENCE_32BYTES) >> 27];\
\
	bufferlen = sprintf (buffer,"%s: %s %s:%d ",shim_products[product_id],gc_Shim_log_strings[idx],function,line); \
	\
	if (comp_loglevel & SHIM_LOG_TASKID)\
    {\
        bufferlen += sprintf (buffer + bufferlen,"[T: %d] ",OSGetTaskID());\
    }\
    if (comp_loglevel & SHIM_LOG_TIMESTAMP)\
    {\
        SHIM_DbgOSGetClockTime(&ulmillisecs);\
        bufferlen += sprintf (buffer + bufferlen,"[%lu] ",ulmillisecs);\
    }\
    buffer[bufferlen++]=' ';\
    va_start(argptr,msg);\
    vsprintf(buffer+bufferlen,msg,argptr);\
    va_end(argptr);\
    strcat(buffer,"\r\n"); \
    /* Use XDEBUG only if registered before */\
    if (xdebug_setup==TRUE)\
    {\
        if (tmp_loglevel & (SHIM_LOG_DEBUG_HIGH |SHIM_LOG_INTERFACE_ENTRY  | SHIM_LOG_INTERFACE_EXIT)) \
        {\
            XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG,buffer);\
        }\
        else if (tmp_loglevel & SHIM_LOG_WARNING)\
        {\
            XDEBUG_WARNING_0(XDEBUG_RAW_MSG_FLAG,buffer);\
        }\
        else if (tmp_loglevel & SHIM_LOG_ERROR)\
        {\
            XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG,buffer);\
        }\
        else if (tmp_loglevel & SHIM_LOG_FATAL)\
        {\
            XDEBUG_FATAL_0(XDEBUG_RAW_MSG_FLAG,buffer);\
        }\
        else\
        {\
            XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,buffer);\
        }\
    }\
    else\
    {\
        printf(buffer);\
    }\
}

SHIM_XDebugLogPrototype(modem,MODEM_SHIM);
SHIM_XDebugLogPrototype(clsync,CLSYNC_SHIM);
SHIM_XDebugLogPrototype(usb, USB_SHIM);
SHIM_XDebugLogPrototype(buffer,BUFFER_SHIM);
SHIM_XDebugLogPrototype(tuner,TUNER_SHIM);
SHIM_XDebugLogPrototype(ipfe,IPFE_SHIM);
SHIM_XDebugLogPrototype(power,POWER_SHIM);
SHIM_XDebugLogPrototype(videoout,VOUT_SHIM);
SHIM_XDebugLogPrototype(audio,ADEC_SHIM);
SHIM_XDebugLogPrototype(audioenc,AENC_SHIM);
SHIM_XDebugLogPrototype(video,VDEC_SHIM);
SHIM_XDebugLogPrototype(videoenc,VENC_SHIM);
SHIM_XDebugLogPrototype(dpes,DPES_SHIM);
SHIM_XDebugLogPrototype(demux,DEMUX_SHIM);
SHIM_XDebugLogPrototype(remux,REMUX_SHIM);
SHIM_XDebugLogPrototype(muxer,MUXER_SHIM);
SHIM_XDebugLogPrototype(ms,MS_SHIM);
SHIM_XDebugLogPrototype(pvr,PVR_SHIM);
SHIM_XDebugLogPrototype(ci,CI_SHIM);
SHIM_XDebugLogPrototype(system,SYSTEM_SHIM);
SHIM_XDebugLogPrototype(audioout,AOUT_SHIM);
SHIM_XDebugLogPrototype(avoutput,AVOUTPUT_SHIM);
SHIM_XDebugLogPrototype(denc,DENC_SHIM);
SHIM_XDebugLogPrototype(rfmod,RFMOD_SHIM);
SHIM_XDebugLogPrototype(scart,SCART_SHIM);
SHIM_XDebugLogPrototype(vbi,VBI_SHIM);
SHIM_XDebugLogPrototype(hdmi,HDMI_SHIM);
SHIM_XDebugLogPrototype(spdif,SPDIF_SHIM);
SHIM_XDebugLogPrototype(userio,USERIO_SHIM);
SHIM_XDebugLogPrototype(memory,MEMORY_SHIM);
SHIM_XDebugLogPrototype(deviceCfg, DEVICE_CFG_SHIM);
SHIM_XDebugLogPrototype(watermarking, WATERMARKING_SHIM);
SHIM_XDebugLogPrototype(relay, RELAY_SHIM);
SHIM_XDebugLogPrototype(esprocessor, ESPROCESSOR_SHIM);



#else
#define SHIM_XDebugLogFunc(component)    ShimDebugLogMsg
#endif /* #ifdef SHIM_ENABLE_XDEBUG_SUPPORT */

void shim_create_debug_task(void);

#endif /* SHIM_DEBUG_H_INCLUDED */


