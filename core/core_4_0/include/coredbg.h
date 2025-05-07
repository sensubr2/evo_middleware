/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Debug
*  File Name           :    coredbg.h
*  Author              :    Felix J
*  Creation Date       :    28/01/04
*
*  Description         :    Cut down version of Coredbg.h in Core 3.1
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   natarajanb  $$Date:   Apr 24 2007 11:34:14  $
*
******************************************************************************/
/* Phase 4.0 - Merged on top of 1.0 */
#ifndef __COREDBG_H__
#define __COREDBG_H__

#ifdef __cplusplus
extern  "C"
{
#endif
void CoreDebug(const char *msg_str, ...);
void CoreDebugLog ( ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);
void CasmDebugLog ( ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);
/* CQ1473876 */
#ifdef ENABLE_FAST_DEBUG_TRACES
#include "fdtlog.h"
#endif /* ENABLE_FAST_DEBUG_TRACES */
#if (defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) || defined(CORE_IEX_DBG)) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
extern void CoreDebugLogEx ( UBYTE comp_id_index, ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);
#define DEBUG_MSG(MSG...) MSG
#endif   /* (CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT || CORE_IEX_DBG) && ENABLE_XDEBUG_SUPPORT && CDI */

#ifdef BOOTUP_PROFILING_ENABLED

 /*****************************************************************************
 *
 *  Function Name : ProfilingDebugLog
 *
 *****************************************************************************/
 /*!
 * \brief              This API takes the bootup information from core and engine
 *                     and logs the same onto RS232 or HDD.
 *
 *
 * \param[in]          szFilename        Name of the file from where log is
 *                                       captured
 * \param[in]          fun_name          Name of the function from where log
 *                                       is captured.
 * \param[in]          nLine             Line number of the debug print
 * \param[in]          msg, ?            Debug information.
 *
 ******************************************************************************/

void ProfilingDebugLog(const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);


/*****************************************************************************
 *
 *  Function Name : PrintBootupProfilingData
 *
 *****************************************************************************/
 /*!
 * \brief              This API triggers the logging of the Bootup profiling data.
 *
 */

void PrintBootupProfilingData(void);

#endif//BOOTUP_PROFILING_ENABLED


/********************************************/
/* Event profiling                          */
/********************************************/
#ifdef ENABLE_EVENT_PROFILING

/*
** Maximum event array
** Set the value to '0' to disable trace to particular task.
*/
#define DB_MAX_EVENT    (1000)  /* DB Manager task, dbmanger.c          */
#define MF_MAX_EVENT    (500)   /* Memory free task, smem.c             */
#define SVC_MAX_EVENT   (1000)  /* Service monitor task, svmtask.c      */
#define PLB_MAX_EVENT   (500)   /* Playback task, plbtask.c             */
#define REC_MAX_EVENT   (500)   /* Record task, rectask.c               */
#define LSD_MAX_EVENT   (0)     /* Low speed task, low_spd.c            */
#define DLD_MAX_EVENT   (100)   /* Downlaod task, ndldtask.c            */
#define SUB_MAX_EVENT   (1000)  /* Subtitle task, subtask.c             */
#define SDF_MAX_EVENT   (1000)  /* Subtitle data filter task, sdfbctl.c */
#define PES_MAX_EVENT   (1000)  /* Core pes task, stpes.c               */
#define CASM_MAX_EVENT  (100)   /* Casm task, casmtask.c                */
#define APP_MAX_EVENT   (1000)  /* Application task, engine.c           */

 /* This is the maximum duration for processing of any event.
   *  Maximum duration should be multiples of 100 . */
#define MAX_EVENT_PROCESSING_TIME  (100)

/* Function used to get timeing information */
#define EVENT_TRACE_TIME OSTimeGet()

/* Macro to set event and start time */
#define EVENT_TRACE_SET_IN_TIME(event_profile, msg) \
                    if (event_profile.max_event > 0) { \
                        event_profile.event_index++; \
                        if(event_profile.event_index == event_profile.max_event) \
                            event_profile.event_index = 0; \
                        event_profile.event_list[event_profile.event_index].event = msg; \
                        event_profile.event_list[event_profile.event_index].time_in = EVENT_TRACE_TIME; \
                        event_profile.event_list[event_profile.event_index].time_processed = 0; \
                    }

/* Macro to set out time */
#define EVENT_TRACE_SET_OUT_TIME(event_profile) \
                    if (event_profile.max_event > 0) { \
                        event_profile.event_list[event_profile.event_index].time_processed = EVENT_TRACE_TIME; \
                    }

typedef struct _EVENT_INFO_NODE_
{
    ULONG event;            /* Event code                                       */
    ULONG time_in;          /* Time when the event was fetched from the queue   */
    ULONG time_processed;   /* Time when the event was processed                */
} EVENT_INFO_NODE;

typedef struct _EVENT_PROFILING_
{
    UBYTE task_name[20];            /* Name of the task                         */
    ULONG max_event;                /* Maximum number of events to be captured  */
    ULONG event_index;              /* Current event index                      */
    EVENT_INFO_NODE *event_list;    /* Pointer to event list                    */
} EVENT_PROFILING;

/* Globals declared in respective files */
extern EVENT_PROFILING db_event_profile;    /* dbmanger.c */
extern EVENT_PROFILING mf_event_profile;    /* smem.c     */
extern EVENT_PROFILING svc_event_profile;   /* svmtask.c  */
extern EVENT_PROFILING plb_event_profile;   /* plbtask.c  */
extern EVENT_PROFILING rec_event_profile;   /* rectask.c  */
extern EVENT_PROFILING lsd_event_profile;   /* low_spd.c  */
extern EVENT_PROFILING dld_event_profile;   /* ndldtask.c */
#ifdef ENABLE_SUBT_SUPPORT
extern EVENT_PROFILING sub_event_profile;   /* subtask.c  */
extern EVENT_PROFILING sdf_event_profile;   /* sdfbctl.c  */
#endif /* ENABLE_SUBT_SUPPORT */
extern EVENT_PROFILING pes_event_profile;   /* stpes.c    */
extern EVENT_PROFILING casm_event_profile;  /* casmtask.c */
extern EVENT_PROFILING app_event_profile;   /* engine.c   */

/* Function to display event profile events. This is define in corehdi.c */
extern void COREPrintEventProfiling();

#else/* !ENABLE_EVENT_PROFILING */
/* Macro to set event and start time */
#define EVENT_TRACE_SET_IN_TIME(event_profile, msg)
/* Macro to set out time */
#define EVENT_TRACE_SET_OUT_TIME(event_profile)

#endif /* ENABLE_EVENT_PROFILING */
#if (defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) || defined(CORE_IEX_DBG)) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
/* Mapping of Each Component     */

#define    CORE_XDBG_DEFAULT_COMP_ID_INDEX          (0)
#define    ASPECT_RATIO_DEBUG_COMP_ID_INDEX         (1)
#define    PF_DEBUG_COMP_ID_INDEX                   (2)
#define    API_DEBUG_COMP_ID_INDEX                  (3)
#define    DSMCC_DEBUG_COMP_ID_INDEX                (4)
#define    COPY_PROTECTION_COMP_ID_INDEX            (5)
#define    XCONN_DEBUG_COMP_ID_INDEX                (6)
#define    OTHER_DEBUG_COMP_ID_INDEX                (7)
#define    SCHEDULE_DEBUG_COMP_ID_INDEX             (8)
#define    DROID_DEBUG_COMP_ID_INDEX                (9)
#define    UTIL_DEBUG_COMP_ID_INDEX                 (10)
#define    PMT_DEBUG_COMP_ID_INDEX                  (11)
#define    WDT_DEBUG_COMP_ID_INDEX                  (12)
#define    MO_PPV_DEBUG_COMP_ID_INDEX               (13)
#define    TRECK_DEBUG_COMP_ID_INDEX                (14)
#define    PLAYER_DEBUG_COMP_ID_INDEX               (15)
#define    IPSTREAM_DEBUG_COMP_ID_INDEX             (16)
#define    NWFSTREAM_DEBUG_COMP_ID_INDEX            (17)
#define    CMDC_DEBUG_COMP_ID_INDEX                 (18)
#define    SVM_DEBUG_COMP_ID_INDEX                  (19)
#define    VCAL_DEBUG_COMP_ID_INDEX                 (20)
#define    OCT_DEBUG_COMP_ID_INDEX                  (21)
#define    BFS_DEBUG_COMP_ID_INDEX                  (22)
#define    PFM_DEBUG_COMP_ID_INDEX                  (23)
#define    NVM_DEBUG_COMP_ID_INDEX                  (24)
#define    AMS_DEBUG_COMP_ID_INDEX                  (25)
#define    AUDIO_DEBUG_COMP_ID_INDEX                (26)
#define    DVB_DEBUG_COMP_ID_INDEX                  (27)
#define    SEMS_DEBUG_COMP_ID_INDEX                 (28)
#define    SCRNMAN_DEBUG_COMP_ID_INDEX              (29)
#define    XSTREAM_DEBUG_COMP_ID_INDEX              (30)
#define    TTXT_DEBUG_COMP_ID_INDEX                 (31)
#define    TV_CORE_DEBUG_COMP_ID_INDEX              (32)
#define    SAL_DEBUG_COMP_ID_INDEX                  (33)
#define    RTC_DEBUG_COMP_ID_INDEX                  (34)
#define    HTTP_DEBUG_COMP_ID_INDEX                 (35)
#define    OFS_DEBUG_COMP_ID_INDEX                  (36)
#define    SERV_GRP_DISC_DEBUG_COMP_ID_INDEX        (37)
#define    CLOSED_CAPTION_DEBUG_COMP_ID_INDEX       (38)
#define    GFX_DEBUG_COMP_ID_INDEX                  (39)
#define    MEM_DEBUG_COMP_ID_INDEX                  (40)
#define    SUBTITLE_DEBUG_COMP_ID_INDEX             (41)
#define    NEG_FILTERING_DEBUG_COMP_ID_INDEX        (42)
#define    IEX_DEBUG_COMP_ID_INDEX                  (43)
#define    MHC_DEBUG_COMP_ID_INDEX                  (44)
#define    DOWNLOAD_DEBUG_COMP_ID_INDEX             (45)
#define    UAL_DEBUG_COMP_ID_INDEX                  (46)
#define    WIFI_DEBUG_COMP_ID_INDEX                 (47)
#define    CIRCULAR_GUIDE_DEBUG_COMP_ID_INDEX       (48)
#define    COMPANIONDEVICE_DEBUG_COMP_ID_INDEX      (49)
#define    CONTENT_UTIL_DEBUG_COMP_ID_INDEX         (50)
#define    STORAGE_UTIL_DEBUG_COMP_ID_INDEX         (51)
#define    ONDB_DEBUG_COMP_ID_INDEX                 (52)
#define    GPRSMM_DEBUG_COMP_ID_INDEX               (53)
#define    DUPM_DEBUG_COMP_ID_INDEX                 (54)
#define    ADVANCE_KEY_EVENT_DEBUG_COMP_ID_INDEX    (55)
#define    TRANSCODE_DEBUG_COMP_ID_INDEX            (56)
#define    DB_INFO_COMP_ID_INDEX                    (57)
#define    CAT_DEBUG_COMP_ID_INDEX                  (58)
#define    LPS_DEBUG_COMP_ID_INDEX                  (59)
#define    HNSM_DEBUG_COMP_ID_INDEX                 (60)
#define    STREAM_TO_VERTICAL_DEVICE_COMP_ID_INDEX  (61)
#define    STREAM_FROM_VERTICAL_DEVICE_COMP_ID_INDEX (62)
#define    CORE_XDBG_MAX_COMP_ID                    (63)
#define    IPC_MILESTONE_ID_INDEX                   (64)
#define    MGW_MILESTONE_ID_INDEX                   (65)
#define    FTM_DEBUG_COMP_ID_INDEX                  (66)
#define    TRANSCODED_SUBTITLE_COMP_ID_INDEX        (67)
#define    RAL_REF_COMP_ID_INDEX                    (68)
#define    SKEVTB_SCHEDULE_DEBUG_COMP_ID_INDEX      (69)

#endif  /* (CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT || CORE_IEX_DBG) && ENABLE_XDEBUG_SUPPORT && CDI */

/**************** SECTION 1 ***************/

/* THIS SECTION INCLUDES THE SEVERITY OF DEBUG MESSAGE AND THE
 * MODULE/FEATURE SPECIFIC COMPILATION OPTIONS TO ENABLE/DISABLE THEM */

/* Default severity level macros for CORE and CASM */
#define CORE_DEF_SEVERITY_LEVEL   CORE_SEVERITY_LEVEL_EVN
#define CASM_DEF_SEVERITY_LEVEL   CORE_SEVERITY_LEVEL_EVN

/* Macro to get the task id */
#define CORE_GET_TASK_ID OSGetTaskID()
#define INS_FILE_LINE __FILE__,__LINE__

/* CORE normal debug defined bacause CORE is using som otehr severity levels other than Xdebug uses */
#define CORE_NORMAL_DBG \
    (XDBG_BIT_ID(CORE_SEVERITY_CRITICAL) | XDBG_BIT_ID(CORE_SEVERITY_WARNING) | XDBG_BIT_ID(CORE_SEVERITY_CAUTION) | XDBG_BIT_ID(CORE_SEVERITY_MILESTONE) | XDBG_BIT_ID(CORE_SEVERITY_LOW_REPORT) | XDBG_BIT_ID(CORE_SEVERITY_HIGH_REPORT) | XDBG_BIT_ID(CORE_SEVERITY_LEVEL_ALL_OLD))

/* All the debug defines present in this file are moved to debug_defines.mk
    And the mapping of these defines will be done in core_4_0_libraries.mk */
/* APITRACES :: ENABLE/DISABLE (#define/#undef) THE MODULE SPECIFIC APITrace DEBUG OPTIONS HERE */

#undef CORE_API_SERVMON_DBG
#undef CORE_API_DVBSI_DBG

/*******************************************************************************************************/

/* PLEASE ENABLE/DISABLE (#define/#undef) THE MODULE SPECIFIC OR FEATURE SPECIFIC DEBUG OPTIONS HERE */
/*
#undef CORE_CGMS_DBG
#undef CORE_AMS_DBG
#undef CORE_CALLER_ID_DBG
#undef CORE_SCRNMAN_DBG
#undef CORE_AUDIO_DBG

#define CORE_XCONN_LEVEL1_DBG
#undef CORE_XCONN_LEVEL2_DBG
#undef CORE_XCONN_LEVEL3_DBG

#undef CORE_CRID_DBG
#undef CORE_PUSH_DBG
#undef CORE_EIT_PF_DBG
#undef CORE_EIT_DBG
#undef CORE_PSI_DBG
#undef CORE_PMT_DBG
#undef CORE_VOD_SERVMON_CHANGES_DBG
#undef CORE_DLD_DBG
#undef CORE_SEMS_DBG
#undef CORE_XTREAM_DBG
#undef CORE_SUPP_DBG
#undef CORE_TRIGGERS_DBG
#undef CORE_TTXT_IF_DBG
#undef CORE_TV_CORE_DBG
#undef CORE_TRECK_DBG
#define CORE_OIG_DBG
#undef CORE_SGW_DBG
#undef CORE_MEM_DBG
#undef CORE_DSMCC_DBG


#undef CORE_MACROVISION_DBG

#undef CORE_MOC_PPV_PRIMARY_DBG
#undef CORE_MOC_PPV_SECONDARY_DBG
#undef CORE_MOE_PPV_PRIMARY_DBG
#undef CORE_MOE_PPV_SECONDARY_DBG
#undef CORE_MOO_PPV_PRIMARY_DBG
#undef CORE_MOO_PPV_SECONDARY_DBG
#undef CORE_MOX_PPV_PRIMARY_DBG
#undef CORE_MOX_PPV_SECONDARY_DBG

#undef CORE_TEMP_DBG
#undef CORE_CDB_DBG
#undef CORE_TUNE_DBG
#undef CORE_FDCA_DBG
#undef CORE_SCAN_DBG
#undef CORE_SAL_DBG
#define CORE_HTTPC_DBG
#define CORE_OFS_DBG
#define CORE_SERVICE_GROUP_DISCOVERY_DBG
#define CORE_HOST_CONFIG_DBG

#undef CORE_SUB_DBG
#undef CORE_DVB_SUB_DBG
#undef CORE_TTML_SUB_DBG
#undef CORE_PES_DBG
#undef CORE_SDF_DBG
#undef CORE_TTXT_SUB_DBG

#undef CORE_NEGATIVE_FILTERING_DBG
#undef CORE_IEX_DBG

#define CORE_PFM_DBG
#define CORE_IPSTREAMING_DBG
#undef CORE_NWFSTREAMING_DBG
#define CORE_VCAL_DBG
#define CORE_PLAYER_DBG
#define CORE_OCT_TB_DBG
#define CORE_OCT_NQ_DBG
#define CORE_SVM_IPFE_DBG
#undef CORE_LAST_ERROR_DBG
*/
/* These defines are w.r.t DVB Extended Info.
 * 1. CORE_EXTENDED_INFO_STORE_DBG is in the flow of
 * parsing and storing.
 * 2. CORE_EXTENDED_INFO_STORE2_DBG can be enabled
 *    for more prints. TBD only for complex issues
 * 3. CORE_EXTENDED_INFO_CALL_DBG is in the flow of
 * the API when request by the Application
 */
/*
#undef CORE_EXTENDED_INFO_STORE_DBG
#undef CORE_EXTENDED_INFO_STORE2_DBG
#undef CORE_EXTENDED_INFO_RETRIEVE_DBG
*/



#ifdef CORE_XCONN_LEVEL1_DBG
/* Can individualy define/undefine function debug */
/* If all functions on, too much debug can crash box */
#define DEBUG_PlbGetPlaybackFile
#define DEBUG_GetFileByXconnection
#define DEBUG_ActionConfigPlayback
#define DEBUG_ActionStartPlayback
#define DEBUG_ActionStopPlayback
#define DEBUG_ActionEndPlayback
#define DEBUG_ActionSetPlayPosition
/* ActionGetPlayPosition creates lots of debug prints */
#define DEBUG_ActionGetPlayPosition
#define DEBUG_ActionSetPlaySpeed
#define DEBUG_ActionBeginningOfFile
#define DEBUG_ActionEndOfFile
#define DEBUG_ActionSimulatePlaySpeed
#define DEBUG_ActionPlayVideoStatus
#define DEBUG_ActionPlayAudioStatus
#define DEBUG_ActionNwReadTimeout
#if !defined(CORE_IEX_DBG) || defined(ENABLE_XDEBUG_SUPPORT)
#define PRINT_KEYS
#endif
#endif

/**************** SECTION 2 ***************/

/* THIS SECTION INCLUDES THE ACTUAL FEATURE/MODULE SPECIFIC DEBUG MACRO WHICH ARE USED IN THE SOURCE FILES */

#ifdef CORE_TRANSCODING_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TRANSCODE_MSG(X)   CoreDebugLogEx(TRANSCODE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TRANSCODE_MSG(X)              CORE_DBG(X)
#endif
#else
#define TRANSCODE_MSG(X)  /*no operation*/
#endif

#ifdef ENABLE_PLAY_TO_HTTP_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define PLAY_TO_HTTP_MSG(X)   CoreDebugLogEx(TRANSCODE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define PLAY_TO_HTTP_MSG(X)   CORE_DBG(X) /* printf X */
#endif
#else
#define PLAY_TO_HTTP_MSG(X)       /*no operation*/
#endif

#ifdef ENABLE_STREAM_TO_VERTICAL_DEVICE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define STREAM_TO_VERTICAL_DEVICE_DBG(X)   CoreDebugLogEx(STREAM_TO_VERTICAL_DEVICE_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define STREAM_TO_VERTICAL_DEVICE_DBG(X)   CORE_DBG(X) /* printf X */
#endif
#else
#define STREAM_TO_VERTICAL_DEVICE_DBG(X)       /*no operation*/
#endif

#ifdef ENABLE_STREAM_FROM_VERTICAL_DEVICE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define STREAM_FROM_VERTICAL_DEVICE_DBG(X)   CoreDebugLogEx(STREAM_TO_VERTICAL_DEVICE_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define STREAM_FROM_VERTICAL_DEVICE_DBG(X)   CORE_DBG(X) /* printf X */
#endif
#else
#define STREAM_FROM_VERTICAL_DEVICE_DBG(X)       /*no operation*/
#endif

#ifdef ENABLE_TRANSCODED_SUBT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TRANS_SUB_DBG (X)   CoreDebugLogEx(TRANSCODED_SUBTITLE_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TRANS_SUB_DBG(X)   CORE_DBG(X) /* printf X */
#endif
#else
#define TRANS_SUB_DBG(X)       /*no operation*/
#endif

#ifdef ENABLE_UMS_DM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define UMS_DM_MSG(X)   CoreDebugLogEx(COMPANIONDEVICE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define UMS_DM_MSG(X)   CORE_DBG(X)
#endif
#else
#define UMS_DM_MSG(X)   /*no operation*/
#endif

#ifdef ENABLE_UMS_SRS_DM_MSG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define UMS_SRS_DM_DBG(X)   CoreDebugLogEx(COMPANIONDEVICE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define UMS_SRS_DM_DBG(X)   CORE_DBG(X)
#endif
#else
#define UMS_SRS_DM_DBG(X)   /*no operation*/
#endif

#ifdef ENABLE_UMS_TFM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define UMS_TFM_DM_DBG(X)     CoreDebugLogEx(COMPANIONDEVICE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define UMS_TFM_DM_DBG(X)     CORE_DBG(X)
#endif
#else
#define UMS_TFM_DM_DBG(X)
#endif

#ifdef ENABLE_TUNERCONT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TUNERCONT_DBG(X)  CoreDebugLogEx(COMPANIONDEVICE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TUNERCONT_DBG(X)  CORE_DBG(X)
#endif
#else
#define TUNERCONT_DBG(X)  /*no operation*/
#endif

#ifdef ENABLE_EPGCONT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EPGCONT_DBG(X)   CoreDebugLogEx(COMPANIONDEVICE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EPGCONT_DBG(X)  CORE_DBG(X)
#endif
#else
#define EPGCONT_DBG(X)  /*no operation*/
#endif

/* CQ 1722581 */
#ifdef ENABLE_HN_CONT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define UMS_DM_HN_DBG(X)   CoreDebugLogEx(COMPANIONDEVICE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define UMS_DM_HN_DBG(X)  CORE_DBG(X)
#endif
#else
#define UMS_DM_HN_DBG(X)  /*no operation*/
#endif


#ifdef ENABLE_CONTENT_UTIL_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CONTENT_UTIL_DBG(X)  CoreDebugLogEx(CONTENT_UTIL_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CONTENT_UTIL_DBG(X)  CORE_DBG(X)
#endif
#else
#define CONTENT_UTIL_DBG(X)  /*no operation*/
#endif

#ifdef ENABLE_EITDB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EITDB_DBG(X)   CoreDebugLogEx(COMPANIONDEVICE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EITDB_DBG(X)    CORE_DBG(X)
#endif
#else
#define EITDB_DBG(X)    /*no operation*/
#endif

#ifdef CORE_ASPECT_RATIO_REFACTORING_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define AR_DEBUG(X)   CoreDebugLogEx(ASPECT_RATIO_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define AR_DEBUG(X)                 CORE_DBG(X)
#endif
#else
#define AR_DEBUG(X)       /*no operation*/
#endif

/**PANORAMA COREDIAG CORE CLIENT REMOTE DEBUGGING**/
#ifdef CORE_COREDIAG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define COREDIAG_CLIENT_DEBUG(X)   CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define COREDIAG_CLIENT_DEBUG(X)       CORE_DBG(X)
#endif
#else
#define COREDIAG_CLIENT_DEBUG(X)       /*no operation*/
#endif

#ifdef CORE_EITPFO_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EIT_PFO_DBG(X)   CoreDebugLogEx(PF_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EIT_PFO_DBG(X)              CORE_DBG(X)
#endif
#else
#define EIT_PFO_DBG(X)      /*no operation*/
#endif

#ifdef CORE_API_SYSTEM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define API_SYSTEM_DBG(X)   CoreDebugLogEx(API_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define API_SYSTEM_DBG(X)           CORE_DBG(X)
#endif
#else
#define API_SYSTEM_DBG(X)  /*no operation*/
#endif

#ifdef CORE_API_SERVMON_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define API_SERVMON_DBG(X)   CoreDebugLogEx(API_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define API_SERVMON_DBG(X)          CORE_DBG(X)
#endif
#else
#define API_SERVMON_DBG(X)  /*no operation*/
#endif

#ifdef CORE_API_DVBSI_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define API_DVBSI_DBG(X)   CoreDebugLogEx(API_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define API_DVBSI_DBG(X)            CORE_DBG(X)
#endif
#else
#define API_DVBSI_DBG(X)    /*no operation*/
#endif

#ifdef CORE_DSMCC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define DSMCC_TRACE(X)   CoreDebugLogEx(DSMCC_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define DSMCC_TRACE(X)              CORE_DBG(X)
#endif
#else
#define DSMCC_TRACE(X)  /*no operation*/
#endif

#ifdef CORE_CONTEXT_DBG
#define CONTEXT_DBG(X)      CORE_DBG(X)
#else
#define CONTEXT_DBG(X)  /*no operation*/
#endif
#ifdef CORE_MACROVISION_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MACROVISION_DEBUG(X)   CoreDebugLogEx(COPY_PROTECTION_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define MACROVISION_DEBUG(X)        CORE_DBG(X)
#endif
#else
#define MACROVISION_DEBUG(X)        /*no operation*/
#endif

#ifdef CORE_TUNE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TUNE_DEBUG(X)   CoreDebugLogEx(XCONN_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TUNE_DEBUG(X)               CORE_DBG(X)
#endif
#else
#define TUNE_DEBUG(X)       /*no operation*/
#endif

#ifdef CORE_FDCA_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define FDCA_DEBUG(X)   CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define FDCA_DEBUG(X)               CORE_DBG(X)
#endif
#else
#define FDCA_DEBUG(X)       /*no operation*/
#endif

#ifdef CORE_SCAN_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SCAN_DEBUG(X)   CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SCAN_DEBUG(X)               CORE_DBG(X)
#endif
#else
#define SCAN_DEBUG(X)       /*no operation*/
#endif

#ifdef CORE_EITSC_SCAN_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EITSCAN_DBG(X)   CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EITSCAN_DBG(X)              CORE_DBG(X)
#endif
#else
#define EITSCAN_DBG(X)      /*no operation*/
#endif

#ifdef CORE_DROID_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define DROID_CORE_DEBUG(X)   CoreDebugLogEx(DROID_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define DROID_CORE_DEBUG(X)       CoreDebugLog X
#endif
#else
#define DROID_CORE_DEBUG(X)      /*no operation*/
#endif

#ifdef GENIE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define GENIE_DEBUG(X)   CoreDebugLogEx(CORE_XDBG_DEFAULT_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define GENIE_DEBUG(X)       CoreDebugLog X
#endif
#else
#define GENIE_DEBUG(X)      /*no operation*/
#endif

#ifdef CORE_UTIL_PING_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define UTIL_PING_DBG(X)   CoreDebugLogEx(UTIL_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define UTIL_PING_DBG(X)            CORE_DBG(X)
#endif
#else
#define UTIL_PING_DBG(X)      /*no operation*/
#endif

#ifdef CORE_PMT_CACHE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define PMT_CACHE_DBG(X)   CoreDebugLogEx(PMT_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define PMT_CACHE_DBG(X)            CORE_DBG(X)
#endif
#else
#define PMT_CACHE_DBG(X)    /* no operation */
#endif

#ifdef CORE_NIT_DB_INFO_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define NIT_DB_INFO_DBG(X)   CoreDebugLogEx(DB_INFO_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define NIT_DB_INFO_DBG(X)   CORE_DBG(X)
#endif
#else
#define NIT_DB_INFO_DBG(X)    /* no operation */
#endif

#ifdef CORE_BAT_DB_INFO_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define BAT_DB_INFO_DBG(X)   CoreDebugLogEx(DB_INFO_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define BAT_DB_INFO_DBG(X)   CORE_DBG(X)
#endif
#else
#define BAT_DB_INFO_DBG(X)    /* no operation */
#endif

#ifdef CORE_SDT_DB_INFO_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SDT_DB_INFO_DBG(X)   CoreDebugLogEx(DB_INFO_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SDT_DB_INFO_DBG(X)   CORE_DBG(X)
#endif
#else
#define SDT_DB_INFO_DBG(X)    /* no operation */
#endif

#ifdef CORE_EITSC_DB_INFO_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EITSC_DB_INFO_DBG(X)   CoreDebugLogEx(DB_INFO_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EITSC_DB_INFO_DBG(X)   CORE_DBG(X)
#endif
#else
#define EITSC_DB_INFO_DBG(X)    /* no operation */
#endif

#ifdef CORE_SI_TABLE_ERR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SI_TABLE_ERR_DBG(X)   CoreDebugLogEx(DB_INFO_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SI_TABLE_ERR_DBG(X)   CORE_DBG(X)
#endif
#else
#define SI_TABLE_ERR_DBG(X)    /* no operation */
#endif

#ifdef CORE_SARFT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SARFT_DBG(X)   CoreDebugLogEx(DB_INFO_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SARFT_DBG(X)   CORE_DBG(X)
#endif
#else
#define SARFT_DBG(X)    /* no operation */
#endif

#ifdef CORE_EIT_CIRCULAR_LEVEL1_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EIT_CIRCULAR_LEVEL1_DBG(X)   CoreDebugLogEx(CIRCULAR_GUIDE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EIT_CIRCULAR_LEVEL1_DBG(X)      CORE_DBG(X)
#endif
#else
#define EIT_CIRCULAR_LEVEL1_DBG(X)    /* no operation */
#endif

#ifdef CORE_EIT_CIRCULAR_LEVEL2_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EIT_CIRCULAR_LEVEL2_DBG(X)   CoreDebugLogEx(CIRCULAR_GUIDE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EIT_CIRCULAR_LEVEL2_DBG(X)      CORE_DBG(X)
#endif
#else
#define EIT_CIRCULAR_LEVEL2_DBG(X)    /* no operation */
#endif

#ifdef CORE_EIT_CIRCULAR_ERR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EIT_CIRCULAR_ERR_DBG(X)   CoreDebugLogEx(CIRCULAR_GUIDE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EIT_CIRCULAR_ERR_DBG(X)         CORE_DBG(X)
#endif
#else
#define EIT_CIRCULAR_ERR_DBG(X)    /* no operation */
#endif

#ifdef CORE_SW_WDT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SW_WDT_DBG(X)   CoreDebugLogEx(WDT_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SW_WDT_DBG(X)               CORE_DBG(X)
#endif
#else
#define SW_WDT_DBG(X)           /*no operation*/
#endif

#ifdef CORE_UTIL_ADNS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define UTIL_ADNS_DBG(X)        CoreDebugLogEx(UTIL_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define UTIL_ADNS_DBG(X)            CORE_DBG(X)
#endif
#else
#define UTIL_ADNS_DBG(X)      /*no operation*/
#endif

#ifdef CORE_POWER_MGR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define PWR_MGR_DEBUG(X)        CoreDebugLogEx(CORE_XDBG_DEFAULT_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define PWR_MGR_DEBUG(X)        CORE_DBG(X)
#endif
#else
#define PWR_MGR_DEBUG(X)        /*no operation*/
#endif

/********************************************/
/* Multi Offer Control Debugging   */
/********************************************/

#ifdef CORE_MOC_PPV_PRIMARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MOC_TB_DEBUG(X)                 CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOC_LOCK_DEBUG(X)               CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define MOC_TB_DEBUG(X)                    CORE_DBG(X)
#define MOC_LOCK_DEBUG(X)                  CORE_DBG(X)
#endif
#else
#define MOC_TB_DEBUG(X)                      /*no operation*/
#define MOC_LOCK_DEBUG(X)                 /*no operation*/
#endif

#ifdef CORE_MOC_PPV_SECONDARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MOC_ST_DEBUG(X)                 CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOC_DEBUG(X)                    CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOC_PARSE_DEBUG(X)              CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define MOC_ST_DEBUG(X)                  CORE_DBG(X)
#define MOC_DEBUG(X)                     CORE_DBG(X)
#define MOC_PARSE_DEBUG(X)               CORE_DBG(X)
#endif
#else
#define MOC_ST_DEBUG(X)                  /*no operation*/
#define MOC_DEBUG(X)                     /*no operation*/
#define MOC_PARSE_DEBUG(X)               /*no operation*/
#endif

/********************************************/
/* Multi Offer Event Debugging   */
/********************************************/

#ifdef CORE_MOE_PPV_PRIMARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MOE_TB_DEBUG(X)                    CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOE_DUMP_DEBUG(X)                  CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define MOE_TB_DEBUG(X)                   CORE_DBG(X)
#define MOE_DUMP_DEBUG(X)                 CORE_DBG(X)
#endif
#else
#define MOE_TB_DEBUG(X)                   /*no operation*/
#define MOE_DUMP_DEBUG(X)                 /*no operation*/
#endif

#ifdef CORE_MOE_PPV_SECONDARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MOE_ST_DEBUG(X)                CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOE_CALL_DEBUG(X)              CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOE_PARSE_DEBUG(X)             CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOE_MEM_DEBUG(X)               CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOE_STORAGE_DEBUG(X)           CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define MOE_ST_DEBUG(X)                    CORE_DBG(X)
#define MOE_CALL_DEBUG(X)                  CORE_DBG(X)
#define MOE_PARSE_DEBUG(X)                 CORE_DBG(X)
#define MOE_MEM_DEBUG(X)                   CORE_DBG(X)
#define MOE_STORAGE_DEBUG(X)               CORE_DBG(X)
#endif
#else
#define MOE_ST_DEBUG(X)                    /*no operation*/
#define MOE_CALL_DEBUG(X)                  /*no operation*/
#define MOE_PARSE_DEBUG(X)                 /*no operation*/
#define MOE_MEM_DEBUG(X)                   /*no operation*/
#define MOE_STORAGE_DEBUG(X)               /*no operation*/
#endif

/********************************************/
/*  Multioffer offer  Debugging   */
/********************************************/

#ifdef CORE_MOO_PPV_PRIMARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MOO_CALL_DEBUG(X)              CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOO_TB_DEBUG(X)                CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOO_OFFERDB_DBG(X)             CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define  MOO_CALL_DEBUG(X)          CORE_DBG(X)
#define  MOO_TB_DEBUG(X)            CORE_DBG(X)
#define  MOO_OFFERDB_DBG(X)         CORE_DBG(X)
#endif /* CORE_MOO_PPV_PRIMARY_DBG */
#else
#define  MOO_CALL_DEBUG(X)          /*no operation*/
#define  MOO_TB_DEBUG(X)            /*no operation*/
#define  MOO_OFFERDB_DBG(X)         /*no operation*/
#endif /* CORE_MOO_PPV_PRIMARY_DBG */

#ifdef CORE_MOO_PPV_SECONDARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MOO_PARSE_DEBUG(X)                 CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOO_STORAGE_DEBUG(X)               CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOO_MEM_DEBUG(X)                   CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOO_ST_DEBUG(X)                    CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define  MOO_PARSE_DEBUG(X)          CORE_DBG(X)
#define  MOO_STORAGE_DEBUG(X)        CORE_DBG(X)
#define  MOO_MEM_DEBUG(X)            CORE_DBG(X)
#define  MOO_ST_DEBUG(X)             CORE_DBG(X)
#endif /* CORE_MOO_PPV_SECONDARY_DBG */
#else
#define  MOO_PARSE_DEBUG(X)          /*no operation*/
#define  MOO_STORAGE_DEBUG(X)        /*no operation*/
#define  MOO_MEM_DEBUG(X)            /*no operation*/
#define  MOO_ST_DEBUG(X)             /*no operation*/
#endif /* CORE_MOO_PPV_SECONDARY_DBG */

/********************************************/
/*  Multioffer extended  Debugging   */
/********************************************/

#ifdef CORE_MOX_PPV_PRIMARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MOX_TB_DEBUG(X)                    CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOX_DUMP_DEBUG(X)                  CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define MOX_TB_DEBUG(X)             CORE_DBG(X)
#define MOX_DUMP_DEBUG(X)           CORE_DBG(X)
#endif  /* CORE_MOX_PPV_PRIMARY_DBG */
#else
#define MOX_TB_DEBUG(X)             /*no operation*/
#define MOX_DUMP_DEBUG(X)           /*no operation*/
#endif  /* CORE_MOX_PPV_PRIMARY_DBG */

#ifdef CORE_MOX_PPV_SECONDARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MOX_ST_DEBUG(X)                CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define MOX_PARSE_DEBUG(X)             CoreDebugLogEx(MO_PPV_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define MOX_ST_DEBUG(X)             CORE_DBG(X)
#define MOX_PARSE_DEBUG(X)          CORE_DBG(X)
#endif  /* CORE_MOX_PPV_SECONDARY_DBG */
#else
#define MOX_ST_DEBUG(X)          /*no operation*/
#define MOX_PARSE_DEBUG(X)    /*no operation*/
#endif  /* CORE_MOX_PPV_SECONDARY_DBG */

/********************************************/
/* Treck                                    */
/********************************************/
#ifdef CORE_TRECK_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TRECK_MSG(X)           CoreDebugLogEx(TRECK_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TRECK_MSG(X)                CORE_DBG(X)
#endif /*  CORE_TRECK_DBG */
#else
#define TRECK_MSG(X)        /*no operation*/
#endif /*  CORE_TRECK_DBG */

#ifdef CORE_TRECK_EXTENDED_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TRECK_EXTENDED_MSG(X)      CoreDebugLogEx(TRECK_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TRECK_EXTENDED_MSG(X)       CORE_DBG(X)
#endif /* CORE_TRECK_EXTENDED_DBG */
#else
#define TRECK_EXTENDED_MSG(X)       /*no operation*/
#endif /* CORE_TRECK_EXTENDED_DBG */


/********************************************/
/* Player Debugging                         */
/********************************************/
#ifdef CORE_PLAYER_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define PLAYER_MSG(X)      CoreDebugLogEx(PLAYER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define PLAYER_MSG(X)               CORE_DBG(X)
#endif
#else
#define PLAYER_MSG(X)       /*no operation*/
#endif

/********************************************/
/* IP Streaming Debugging                   */
/********************************************/
#ifdef CORE_IPSTREAMING_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define IP_STREAMING_MSG(X)      CoreDebugLogEx(IPSTREAM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define IP_STREAMING_MSG(X)         CORE_DBG(X)
#endif
#else
#define IP_STREAMING_MSG(X)     /*no operation*/
#endif

/********************************************/
/* HTTP Streaming Debugging                   */
/********************************************/
#ifdef CORE_NWFSTREAMING_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define NWF_STREAMING_MSG(X)      CoreDebugLogEx(NWFSTREAM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define NWF_STREAMING_MSG(X)        CORE_DBG(X)
#endif
#else
#define NWF_STREAMING_MSG(X)        /*no operation*/
#endif

#ifdef CORE_NWF_SI_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define NWF_SI_MSG(X)      CoreDebugLogEx(NWFSTREAM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else /* !CORE_NWF_SI_DBG */
#define NWF_SI_MSG(X)               CORE_DBG(X)
#endif /* CORE_NWF_SI_DBG */
#else /* !CORE_NWF_SI_DBG */
#define NWF_SI_MSG(X)               /*no operation*/
#endif /* CORE_NWF_SI_DBG */

/********************************************/
/* Streaming Diagnostics Debug              */
/********************************************/
//#define CORE_NWF_DIAG_DBG

#ifdef CORE_NWF_DIAG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define NWF_DIAG_MSG(X)      CoreDebugLogEx(NWFSTREAM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define NWF_DIAG_MSG(X)             CORE_DBG(X)
#endif /*CORE_NWF_DIAG_DBG*/
#else
#define NWF_DIAG_MSG(X)
#endif /*CORE_NWF_DIAG_DBG*/

/********************************************/
/* CAL Debugging                   */
/********************************************/
#ifdef CORE_CMDC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CAL_MSG(X)      CoreDebugLogEx(CMDC_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else /* !CORE_CMDC_DBG */
#define CAL_MSG(X)                  CORE_DBG(X)
#endif/* CORE_CMDC_DBG */
#else /* !CORE_CMDC_DBG */
#define CAL_MSG(X)        /*no operation*/
#endif/* CORE_CMDC_DBG */

#ifdef CORE_CMDC_DBG_L2
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CAL_MSG_L2(X)      CoreDebugLogEx(CMDC_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else /* !CORE_CMDC_DBG */
#define CAL_MSG_L2(X)               CORE_DBG(X)
#endif/* CORE_CMDC_DBG */
#else /* !CORE_CMDC_DBG */
#define CAL_MSG_L2(X)        /*no operation*/
#endif/* CORE_CMDC_DBG */

#ifdef CORE_CMDC_DBG_L3
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CAL_MSG_L3(X)  CoreDebugLogEx(CMDC_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CAL_MSG_L3(X)  CORE_DBG(X)
#endif
#else /* !CORE_CMDC_DBG_L3 */
#define CAL_MSG_L3(X) /*No Operation */
#endif


#ifdef CORE_CMDC_CAL_TIME_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CAL_TIME_MSG(X)             CoreDebugLogEx(CMDC_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CAL_TIME_MSG(X)             CORE_DBG(X)
#endif /*CORE_CMDC_CAL_TIME_DBG*/
#else
#define CAL_TIME_MSG(X) /*no operation*/
#endif /*CORE_CMDC_CAL_TIME_DBG*/

#ifdef CORE_CONTENT_LIST_DBG
#define CONTENT_LIST_MSG(X) CORE_DBG(X)
#else /* !CORE_CONTENT_LIST_DBG */
#define CONTENT_LIST_MSG(X)
#endif /* CORE_CONTENT_LIST_DBG */

#ifdef CORE_CONTENT_LIST_DBG_EX
#define CONTENT_LIST_MSG_EX(X) CORE_DBG(X)
#else /* !CORE_CONTENT_LIST_DBG */
#define CONTENT_LIST_MSG_EX(X)
#endif /* CORE_CONTENT_LIST_DBG */

#ifdef CORE_CONTENT_LIST_DBG_EX2
#define CONTENT_LIST_MSG_EX2(X) CORE_DBG(X)
#else /* !CORE_CONTENT_LIST_DBG */
#define CONTENT_LIST_MSG_EX2(X)
#endif /* CORE_CONTENT_LIST_DBG */

#ifdef CORE_EVENT_PROPERTY_DBG
#define EVENT_PROP_DBG(X) CORE_DBG(X)
#else /* !CORE_EVENT_PROPERTY_DBG */
#define EVENT_PROP_DBG(X)
#endif /* CORE_EVENT_PROPERTY_DBG */

#ifdef CORE_REGION_INFO_DBG
#define REGION_INFO_MSG(X) CORE_DBG(X)
#else /* !CORE_REGION_INFO_DBG */
#define REGION_INFO_MSG(X)
#endif /* CORE_REGION_INFO_DBG */

#ifdef NWF_SEM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define NWF_SEM_DBG(X)               CoreDebugLogEx(CMDC_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define NWF_SEM_DBG(X) CORE_DBG(X)
#endif
#else /* !NWF_SEM_DBG */
#define NWF_SEM_DBG(X)  /*No Operation */
#endif /* !NWF_SEM_DBG */

#ifdef CAL_SEM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CAL_SEM_DBG(X)                CoreDebugLogEx(CMDC_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CAL_SEM_DBG(X) CORE_DBG(X)
#endif
#else /* !CAL_SEM_DBG */
#define CAL_SEM_DBG(X) /*No Operation */
#endif /* !CAL_SEM_DBG */

/********************************************/
/* RAL Debugging                   */
/********************************************/
#ifdef CORE_REF_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define RAL_MSG(X)      CoreDebugLogEx(RAL_REF_COMP_ID_INDEX, DEBUG_MSG X)
#else /* !CORE_REF_DBG */
#define RAL_MSG(X)                  CORE_DBG(X)
#endif/* CORE_REF_DBG */
#else /* !CORE_REF_DBG */
#define RAL_MSG(X)        /*no operation*/
#endif/* CORE_REF_DBG */

#ifdef CORE_REF_DBG_L2
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define RAL_MSG_L2(X)      CoreDebugLogEx(RAL_REF_COMP_ID_INDEX, DEBUG_MSG X)
#else /* !CORE_REF_DBG */
#define RAL_MSG_L2(X)               CORE_DBG(X)
#endif/* CORE_REF_DBG */
#else /* !CORE_REF_DBG */
#define RAL_MSG_L2(X)        /*no operation*/
#endif/* CORE_REF_DBG */

#ifdef CORE_REF_DBG_L3
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define RAL_MSG_L3(X)  CoreDebugLogEx(RAL_REF_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define RAL_MSG_L3(X)  CORE_DBG(X)
#endif
#else /* !CORE_REF_DBG_L3 */
#define RAL_MSG_L3(X) /*No Operation */
#endif


#ifdef CORE_REF_RAL_TIME_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define RAL_TIME_MSG(X)             CoreDebugLogEx(RAL_REF_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define RAL_TIME_MSG(X)             CORE_DBG(X)
#endif /*CORE_REF_RAL_TIME_DBG*/
#else
#define RAL_TIME_MSG(X) /*no operation*/
#endif /*CORE_REF_RAL_TIME_DBG*/

#ifdef RAL_SEM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define RAL_SEM_DBG(X)                CoreDebugLogEx(RAL_REF_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define RAL_SEM_DBG(X) CORE_DBG(X)
#endif
#else /* !RAL_SEM_DBG */
#define RAL_SEM_DBG(X) /*No Operation */
#endif /* !RAL_SEM_DBG */

/********************************************/
/* IPTV Debugging                           */
/********************************************/
#ifdef CORE_SVM_IPSTATUS_HDLR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SVM_IPSTATUS_HDLR_MSG(X)            CoreDebugLogEx(SVM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SVM_IPSTATUS_HDLR_MSG(X)     CORE_DBG(X)
#endif
#else
#define SVM_IPSTATUS_HDLR_MSG(X)     /*no operation*/
#endif
#ifdef CFGDOC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CFGDOC_MSG(X)           CoreDebugLogEx(IPSTREAM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CFGDOC_MSG(X)                CORE_DBG(X)
#endif
#else
#define CFGDOC_MSG(X)     /*no operation*/
#endif
/* VOD Client Abstraction Layer Debugging   */
/********************************************/
#ifdef CORE_VCAL_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define VCAL_MSG(X)             CoreDebugLogEx(VCAL_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define VCAL_MSG(X)                   CORE_DBG(X)
#endif
#else
#define VCAL_MSG(X)     /*no operation*/
#endif

#ifdef  CORE_OCT_TB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define OCT_TB_MSG(X)           CoreDebugLogEx(OCT_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define OCT_TB_MSG(X)                  CORE_DBG(X)
#endif
#else
#define OCT_TB_MSG(X)    /*no operation*/
#endif

#ifdef CORE_OCT_NQ_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define OCT_NQ_MSG(X)           CoreDebugLogEx(OCT_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define OCT_NQ_MSG(X)                   CORE_DBG(X)
#endif
#else
#define OCT_NQ_MSG(X)    /*no operation*/
#endif

#ifdef CORE_SVM_IPFE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SVM_IPFE_MSG(X)             CoreDebugLogEx(SVM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SVM_IPFE_MSG(X)                 CORE_DBG(X)
#endif
#else
#define SVM_IPFE_MSG(X)     /*no operation*/
#endif


#ifdef CORE_OIG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define OIG_MSG(X)              CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define OIG_MSG(X)                      CORE_DBG(X)
#endif
#else
#define OIG_MSG(X)      /*no operation*/
#endif

#ifdef CORE_OOB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define OOB_MSG(X)              CoreDebugLogEx(IPSTREAM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define OOB_MSG(X)                      CORE_DBG(X)
#endif
#else
#define OOB_MSG(X)              /*no operation*/
#endif
/*******End of VOD related debugging**********/

#ifdef CORE_TEMP_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TEMP_DEBUG(X)           CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TEMP_DEBUG(X)                   CORE_DBG(X)
#endif
#else
#define TEMP_DEBUG(X)       /*no operation*/
#endif

#ifdef CORE_CDB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CDB_DBG(X)              CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CDB_DBG(X)                      CORE_DBG(X)
#endif
#else
#define CDB_DBG(X)      /*no operation*/
#endif

#ifdef CORE_BFS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define BFS_DBG(X)              CoreDebugLogEx(BFS_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define BFS_DBG(X)                      CORE_DBG(X)
#endif
#else
#define BFS_DBG(X)      /*no operation*/
#endif
#ifdef CORE_EMD_EVENT_DBG_INFO
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EMDE_DBG_I(X)              CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EMDE_DBG_I(X)                      CORE_DBG(X)
#endif
#else
#define EMDE_DBG_I(X)      /*no operation*/
#endif

#ifdef CORE_EMD_EVENT_DBG_MSG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EMDE_DBG_M(X)              CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EMDE_DBG_M(X)                      CORE_DBG(X)
#endif
#else
#define EMDE_DBG_M(X)      /*no operation*/
#endif


#ifdef CORE_EMD_EVENT_DBG_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EMDE_DBG_E(X)              CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EMDE_DBG_E(X)                      CORE_DBG(X)
#endif
#else
#define EMDE_DBG_E(X)      /*no operation*/
#endif

#ifdef CORE_EMD_DBG_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EMD_DBG_ERR(X)              CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EMD_DBG_ERR(X)                      CORE_DBG(X)
#endif
#else
#define EMD_DBG_ERR(X)      /*no operation*/
#endif

#ifdef CORE_EMD_DBG_INFO
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EMD_DBG_INFO(X)              CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EMD_DBG_INFO(X)                      CORE_DBG(X)
#endif
#else
#define EMD_DBG_INFO(X)      /*no operation*/
#endif

/**********************************************
 *
**********************************************/
#ifdef CORE_CAT_DBG

#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CAT_DBG(X)              CoreDebugLogEx(CAT_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CAT_DBG(X)              CORE_DBG(X)
#endif
#else
#define CAT_DBG(X) /* no operation */

#endif


/********************************************/
/* Play From Memory Task Debugging          */
/********************************************/
#ifdef CORE_PFM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define PFM_MSG(X)              CoreDebugLogEx(PFM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define PFM_MSG(X)                      CORE_DBG(X)
#endif
#else
#define PFM_MSG(X)      /*no operation*/
#endif

/* Debug print define */
#ifdef CORE_NVM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define NVM_DBG(X)              CoreDebugLogEx(NVM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#define NVM_MSG(X)              CoreDebugLogEx(NVM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define NVM_DBG(X)                      CORE_DBG(X)
#define NVM_MSG(X)                      CORE_DBG(X)
#endif /* CORE_NVM_DBG */
#else
#define NVM_DBG(X)  /*no operation*/
#define NVM_MSG(X)  /*no operation*/
#endif /* CORE_NVM_DBG */

#ifdef ENABLE_PROFILING
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CORE_PROF_DBG(X)         CoreDebugLogEx(CORE_XDBG_DEFAULT_COMP_ID_INDEX, DEBUG_MSG X)
#else
/*
 * core_dbg_comp_id is unused if XDebug is not used,as we register core as a single component
 */
#define CORE_PROF_DBG(X)         CORE_DBG(X)
#endif
#else
#define CORE_PROF_DBG(X)  /*no operation*/
#endif /* ENABLE_PROFILING */

#ifdef CORE_JFFS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define JFFS_DBG(X)        CoreDebugLogEx(CORE_XDBG_DEFAULT_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define JFFS_DBG(X)        CORE_DBG(X)
#endif
#else
#define JFFS_DBG(X)        /*no operation*/
#endif



#ifdef CORE_CGMS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CGMS_DBG(X)             CoreDebugLogEx(COPY_PROTECTION_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CGMS_DBG(X)                     CORE_DBG(X)
#endif
#else
#define CGMS_DBG(X) /*no operation*/
#endif

#ifdef CORE_AMS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define AMS_DBG(X)              CoreDebugLogEx(AMS_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define AMS_DBG(X)                      CORE_DBG(X)
#endif
#else
#define AMS_DBG(X) /*no operation*/
#endif

#ifdef CORE_AUDIO_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define AUDIO_DBG(X)            CoreDebugLogEx(AUDIO_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define AUDIO_DBG(X)                    CORE_DBG(X)
#endif
#else
#define AUDIO_DBG(X) /*no operation*/
#endif

#if defined(CORE_RADIO_DATA_DBG)
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define USER_PRIVATE_DATA_DBG(X)            CoreDebugLogEx(AUDIO_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define USER_PRIVATE_DATA_DBG(X)                    CORE_DBG(X)
#endif
#else
#define USER_PRIVATE_DATA_DBG(X) /*no operation*/
#endif


#ifdef CORE_CALLER_ID_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CALLER_ID_DBG(X)            CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CALLER_ID_DBG(X)                CORE_DBG(X)
#endif
#else
#define CALLER_ID_DBG(X) /*no operation*/
#endif

/********************************************/
/* HNSM compont*/
/********************************************/
#ifdef CORE_HNSM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define HNSM_LOG_TRACE(X)            CoreDebugLogEx(HNSM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define HNSM_LOG_TRACE(X)                CORE_DBG(X)
#endif
#else
#define HNSM_LOG_TRACE(X) /*no operation*/
#endif

/********************************************/
/* LIVE Streaming Milestones */
/********************************************/
#ifdef LIVE_STREAMING_MILESTONE_DBG

 #if defined ENABLE_MEDIA_GATEWAY_CLIENT
   #if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
   #define IPC_MILESTONE_CORE_LOG(X)           CoreDebugLogEx(IPC_MILESTONE_ID_INDEX, DEBUG_MSG X)
   #else
   #define IPC_MILESTONE_CORE_LOG(X)           CORE_DBG(X)
   #endif
   #define MGW_MILESTONE_CORE_LOG(X) /* no operation */
   #define MGW_MILESTONE_CASM_LOG(X) /* no operation */
 #elif defined ENABLE_MEDIA_GATEWAY
   #if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
   #define MGW_MILESTONE_CORE_LOG(X) 		   CoreDebugLogEx(MGW_MILESTONE_ID_INDEX, DEBUG_MSG X)
   #else
   #define MGW_MILESTONE_CORE_LOG(X)           CORE_DBG(X)
   #endif
   #define MGW_MILESTONE_CASM_LOG(X)		   CASM_DBG(X);
   #define IPC_MILESTONE_CORE_LOG(X) /* no operation */
 #endif

#else
#define IPC_MILESTONE_CORE_LOG(X) /* no operation */
#define MGW_MILESTONE_CORE_LOG(X) /* no operation */
#define MGW_MILESTONE_CASM_LOG(X) /* no operation */
#endif


/**********************************************************
*        xconn level debugs
*XCONN_LEVEL1_DBG -xconnection(creation)related debugs
*XCONN_LEVEL2_DBG -channel change analysis debugs
*XCONN_LEVEL3_DBG -producer, consumer, demux related debugs
***********************************************************/



#ifdef CORE_XCONN_LEVEL1_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define XCONN_LEVEL1_DBG(X)             CoreDebugLogEx(XCONN_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define XCONN_LEVEL1_DBG(X)             CORE_DBG(X)

#endif
#else
#define XCONN_LEVEL1_DBG(X) /*no operation*/
#endif

#ifdef CORE_XCONN_LEVEL2_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define XCONN_LEVEL2_DBG(X)             CoreDebugLogEx(XCONN_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define XCONN_LEVEL2_DBG(X)             CORE_DBG(X)
#endif
#else
#define XCONN_LEVEL2_DBG(X) /*no operation*/
#endif

#ifdef CORE_XCONN_LEVEL3_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define XCONN_LEVEL3_DBG(X)             CoreDebugLogEx(XCONN_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define XCONN_LEVEL3_DBG(X)             CORE_DBG(X)

#endif
#else
#define XCONN_LEVEL3_DBG(X) /*no operation*/
#endif

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Enabling extra debugs for SCD based on xconn */
#ifdef CORE_XCON_RESMON_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define XCON_RESMON_DBG(X)              CoreDebugLogEx(XCONN_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define XCON_RESMON_DBG(X)              CORE_DBG(X)
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#endif
#else
#define XCON_RESMON_DBG(X) /*no operation*/
#endif

#ifdef CORE_COMMON_XCONN_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define COMMON_XCONN_DBG(X)             CoreDebugLogEx(XCONN_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define COMMON_XCONN_DBG(X)             CORE_DBG(X)
#endif
#else
#define COMMON_XCONN_DBG(X) /*no operation*/
#endif

#ifdef CORE_CRID_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CRID_DBG(X)                     CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CRID_DBG(X)                     CORE_DBG(X)
#endif
#else
#define CRID_DBG(X) /*no operation*/
#endif

#ifdef CORE_PUSH_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define PUSH_DBG(X)                     CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define PUSH_DBG(X)                     CORE_DBG(X)
#endif
#else
#define PUSH_DBG(X) /*no operation*/
#endif

#ifdef CORE_EIT_PF_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EIT_PF_DBG(X)                   CoreDebugLogEx(PF_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EIT_PF_DBG(X)                   CORE_DBG(X)
#endif
#else
#define EIT_PF_DBG(X) /*no operation*/
#endif

#ifdef CORE_EIT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EIT_DBG(X)                      CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EIT_DBG(X)                      CORE_DBG(X)
#endif
#else
#define EIT_DBG(X) /*no operation*/
#endif

#ifdef CORE_SKEVT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SKEVT_DBG(X)                      CoreDebugLogEx(SKEVTB_SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SKEVT_DBG(X)                      CORE_DBG(X)
#endif
#else
#define SKEVT_DBG(X) /*no operation*/
#endif

#ifdef CORE_SKEVT_PARSING_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SKEVT_PARSING_DBG(X)                      CoreDebugLogEx(SKEVTB_SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SKEVT_PARSING_DBG(X)                      CORE_DBG(X)
#endif
#else
#define SKEVT_PARSING_DBG(X) /*no operation*/
#endif

#ifdef CORE_TVCT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TVCT_DBG(X)                      CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TVCT_DBG(X)                      CORE_DBG(X)
#endif
#else
#define TVCT_DBG(X) /*no operation*/
#endif

#ifdef CORE_EITSC_OFM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EITSC_OFM_DBG(X)                      CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EITSC_OFM_DBG(X) CORE_DBG(X)
#endif
#else
#define EITSC_OFM_DBG(X) /*no operation*/
#endif

#ifdef CORE_TS_DB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TS_DB_DBG(X)                      CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TS_DB_DBG(X) CORE_DBG(X)
#endif
#else
#define TS_DB_DBG(X) /*no operation*/
#endif

#ifdef CORE_SVC_DB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SVC_DB_DBG(X)                      CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SVC_DB_DBG(X) CORE_DBG(X)
#endif
#else
#define SVC_DB_DBG(X) /*no operation*/
#endif

#ifdef CORE_TRUST_EIT_FLAG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EITSCFLG_SDT_DBG(X)             CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EITSCFLG_SDT_DBG(X)             CORE_DBG(X)
#endif
#else
#define EITSCFLG_SDT_DBG(X) /*no operation*/
#endif

#ifdef CORE_SDT_OFM_DBG
#define SDT_OFM_DBG(X) CORE_DBG(X)
#else
#define SDT_OFM_DBG(X) /*no operation*/
#endif

#ifdef CORE_PSI_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define PSI_DBG(X)                      CoreDebugLogEx(DVB_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define PSI_DBG(X)                      CORE_DBG(X)
#endif
#else
#define PSI_DBG(X) /*no operation*/
#endif

#ifdef CORE_PMT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define PMT_DBG(X)                      CoreDebugLogEx(PMT_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define PMT_DBG(X)                      CORE_DBG(X)
#endif
#else
#define PMT_DBG(X) /*no operation*/
#endif

#ifdef CORE_VOD_SERVMON_CHANGES_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define VOD_SERVMON_CHANGES_DBG(X)      CoreDebugLogEx(SVM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define VOD_SERVMON_CHANGES_DBG(X)      CORE_DBG(X)
#endif
#else
#define VOD_SERVMON_CHANGES_DBG(X) /*no operation*/
#endif

#ifdef CORE_DLD_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define DLD_DBG(X)                      CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define DLD_DBG(X)                      CORE_DBG(X)
#endif
#else
#define DLD_DBG(X) /*no operation*/
#endif

#ifdef CORE_SEMS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SEMS_DBG(X)                     CoreDebugLogEx(SEMS_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SEMS_DBG(X)                     CORE_DBG(X)
#endif
#else
#define SEMS_DBG(X) /*no operation*/
#endif

#ifdef CORE_SCRNMAN_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SCRNMAN_DBG(X)                  CoreDebugLogEx(SCRNMAN_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SCRNMAN_DBG(X)                  CORE_DBG(X)
#endif
#else
#define SCRNMAN_DBG(X) /*no operation*/
#endif

#ifdef CORE_XTREAM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define XTREAM_DBG(X)                   CoreDebugLogEx(SCRNMAN_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define XTREAM_DBG(X)                   CORE_DBG(X)
#endif
#else
#define XTREAM_DBG(X) /*no operation*/
#endif

#ifdef CORE_SUPP_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SUPP_DBG(X)                     CoreDebugLogEx(DVB_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SUPP_DBG(X)                     CORE_DBG(X)
#endif
#else
#define SUPP_DBG(X) /*no operation*/
#endif

#ifdef CORE_TRIGGERS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TRIGGERS_DBG(X)                 CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TRIGGERS_DBG(X)                 CORE_DBG(X)
#endif
#else
#define TRIGGERS_DBG(X) /*no operation*/
#endif

/*************************************
    DVB Extended Info Store Debugs
*************************************/
#ifdef CORE_EXTENDED_INFO_STORE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EXT_INFO_STORE_DBG(X)           CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EXT_INFO_STORE_DBG(X)           CORE_DBG(X)
#endif
#else
#define EXT_INFO_STORE_DBG(X) /*no operation*/
#endif

#ifdef CORE_EXTENDED_INFO_STORE2_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EXT_INFO_STORE2_DBG(X)          CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EXT_INFO_STORE2_DBG(X)          CORE_DBG(X)
#endif
#else
#define EXT_INFO_STORE2_DBG(X) /* no operation */
#endif

/*************************************
  DVB Extended Info Retrieval Debugs
*************************************/
#ifdef CORE_EXTENDED_INFO_RETRIEVE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EXT_INFO_CALL_DBG(X)            CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EXT_INFO_CALL_DBG(X)            CORE_DBG(X)
#endif
#else
#define EXT_INFO_CALL_DBG(X) /*no operation*/
#endif

#ifdef CORE_TTXT_IF_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TTXT_IF_DBG(X)                  CoreDebugLogEx(TTXT_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TTXT_IF_DBG(X)                  CORE_DBG(X)
#endif
#else
#define TTXT_IF_DBG(X) /*no operation*/
#endif

#ifdef CORE_TV_CORE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TV_CORE_DBG(X)                  CoreDebugLogEx(TV_CORE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TV_CORE_DBG(X)                  CORE_DBG(X)
#endif
#else
#define TV_CORE_DBG(X) /*no operation*/
#endif

#ifdef CORE_SAL_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SAL_MSG(X)                      CoreDebugLogEx(SAL_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SAL_MSG(X)                      CORE_DBG(X)
#endif /* CORE_SAL_DBG */
#else
#define SAL_MSG(X)              /*no operation*/
#endif /* CORE_SAL_DBG */

#ifdef CORE_RTC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define RTC_MSG(X)                      CoreDebugLogEx(RTC_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define RTC_MSG(X)                       CORE_DBG(X)
#endif
#else
#define RTC_MSG(X)              /*no operation*/
#endif



#ifdef CORE_HTTPC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define HTTPC_MSG(X)                    CoreDebugLogEx(HTTP_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define HTTPC_MSG(X)                    CORE_DBG(X)
#endif
#else
#define HTTPC_MSG(X)            /*no operation*/
#endif

#ifdef CORE_HTTPC_EXT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define HTTPC_EXT_MSG(X)                CoreDebugLogEx(OFS_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define HTTPC_EXT_MSG(X)                CORE_DBG(X)
#endif
#else
#define HTTPC_EXT_MSG(X)        /*no operation*/
#endif




#ifdef CORE_OFS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define OFS_MSG(X)                      CoreDebugLogEx(OFS_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define OFS_MSG(X)                      CORE_DBG(X)
#endif
#else
#define OFS_MSG(X)              /*no operation*/
#endif

#ifdef CORE_NSA_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define NSA_MSG(X)                      CoreDebugLogEx(OFS_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define NSA_MSG(X)                      CORE_DBG(X)
#endif
#else
#define NSA_MSG(X)              /*no operation*/
#endif

#ifdef CORE_SERVICE_GROUP_DISCOVERY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CORE_SERVICE_GROUP_MSG(X)       CoreDebugLogEx(SERV_GRP_DISC_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CORE_SERVICE_GROUP_MSG(X)       CORE_DBG(X)
#endif
#else
#define CORE_SERVICE_GROUP_MSG(X)  /*no operation*/
#endif

#ifdef CORE_HOST_CONFIG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CORE_HOST_CONFIG_MSG(X)         CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CORE_HOST_CONFIG_MSG(X)         CORE_DBG(X)
#endif
#else
#define CORE_HOST_CONFIG_MSG(X)  /*no operation*/
#endif


#ifdef CC_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CC_DBG(X)                       CoreDebugLogEx(CLOSED_CAPTION_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CC_DBG(X)                       CORE_DBG(X)
#endif
#else
#define CC_DBG(X)  /*no operation*/
#endif

#ifdef CC_MEM_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CC_MEM_DBG(X)                   CoreDebugLogEx(CLOSED_CAPTION_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CC_MEM_DBG(X)                   CORE_DBG(X)
#endif
#else
#define CC_MEM_DBG(X)  /*no operation*/
#endif

#ifdef CC_GFX_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CC_GFX_DBG(X)                   CoreDebugLogEx(GFX_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CC_GFX_DBG(X)                   CORE_DBG(X)
#endif
#else
#define CC_GFX_DBG(X)  /*no operation*/
#endif

#ifdef CCIF_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CC_IF_DBG(X)                    CoreDebugLogEx(CLOSED_CAPTION_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CC_IF_DBG(X)                    CORE_DBG(X)
#endif
#else
#define CC_IF_DBG(X)  /*no operation*/
#endif

/************************* ATSC Closed Captions related debug macros **********************/

#ifdef CORE_CCDISPLAY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CCDISP_DBG(X)               CoreDebugLogEx(CLOSED_CAPTION_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CCDISP_DBG(X)               CORE_DBG(X)
#endif
#else
#define CCDISP_DBG(X)
#endif

#ifdef CORE_CCTRANSCODE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CCTRANS_DBG(X)              CoreDebugLogEx(CLOSED_CAPTION_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CCTRANS_DBG(X)              CORE_DBG(X)
#endif
#else
#define CCTRANS_DBG(X)
#endif

#ifdef CORE_CCDECODE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CCDEC_DBG(X)                CoreDebugLogEx(CLOSED_CAPTION_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CCDEC_DBG(X)                CORE_DBG(X)
#endif
#else
#define CCDEC_DBG(X)
#endif

#ifdef CORE_SGW_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SGW_DBG_MSG(X)              CoreDebugLogEx(IPSTREAM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SGW_DBG_MSG(X)              CORE_DBG(X)
#endif
#else
#define SGW_DBG_MSG(X)          /*no operation*/
#endif

#ifdef CORESYS_DBG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CORESYS_MSG(X)              CoreDebugLogEx(IPSTREAM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CORESYS_MSG(X)              CORE_DBG(X)
#endif
#else
#define CORESYS_MSG(X)
#endif

#ifdef CORE_MEM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MEM_DBG(X)                    CoreDebugLogEx(MEM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define MEM_DBG(X)                    CORE_DBG(X)
#endif
#else
#define MEM_DBG(X)          /*no operation*/
#endif

/******************************* Subtitle related debug macros *************************/

/* Debug prints common for DVB Subtitles and Teletext subtitles */
#ifdef CORE_SUB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SUB_DBG(X)              CoreDebugLogEx(SUBTITLE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SUB_DBG(X)              CORE_DBG(X)
#endif
#else
#define SUB_DBG(X)      /*no operation*/
#endif

/* Debug prints for DVB Subtitles */
#ifdef CORE_DVB_SUB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define DVB_SUB_DBG(X)          CoreDebugLogEx(SUBTITLE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define DVB_SUB_DBG(X)          CORE_DBG(X)
#endif
#else
#define DVB_SUB_DBG(X)      /*no operation*/
#endif

/* Debug prints for TTML Subtitles */
#ifdef CORE_TTML_SUB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TTML_SUB_DBG(X)          CoreDebugLogEx(SUBTITLE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TTML_SUB_DBG(X)          CORE_DBG(X)
#endif
#else
#define TTML_SUB_DBG(X)      /*no operation*/
#endif

/* Top level debug prints for PES process task like event postings
   in normal scenario for both DVB subtitles and Teletext subtitles */
#ifdef CORE_PES_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define PES_DBG(X)              CoreDebugLogEx(SUBTITLE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define PES_DBG(X)              CORE_DBG(X)
#endif
#else
#define PES_DBG(X)      /*no operation*/
#endif

/* Top level debug prints for SDF task like event postings in
   normal scenario for both DVB subtitles and Teletext subtitles*/
#ifdef CORE_SDF_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SDF_DBG(X)              CoreDebugLogEx(SUBTITLE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SDF_DBG(X)              CORE_DBG(X)
#endif
#else
#define SDF_DBG(X)      /*no operation*/
#endif

/* Debug prints for Teletext subtitles */
#ifdef CORE_TTXT_SUB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define TTXT_SUB_DBG(X)         CoreDebugLogEx(SUBTITLE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define TTXT_SUB_DBG(X)         CORE_DBG(X)
#endif
#else
#define TTXT_SUB_DBG(X) /*no operation*/
#endif

/***********************************************
              Negative Filtering debugging
 **********************************************/
#ifdef CORE_NEGATIVE_FILTERING_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define NEG_FILT_DBG(X)         CoreDebugLogEx(NEG_FILTERING_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define NEG_FILT_DBG(X)         CORE_DBG(X)
#endif
#else
#define NEG_FILT_DBG(X) /*no operation*/
#endif


/**********************************************
              IEX LOGGER
**********************************************/
#ifdef CORE_IEX_DBG
#if (defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) || defined(CORE_IEX_DBG)) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define IEX_DBG(X)              CoreDebugLogEx(IEX_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define IEX_DBG(X)              CORE_DBG(X)
#endif
#else
#define IEX_DBG(X) /* no operation */
#endif

/**********************************************
 *             RCDB Debug
**********************************************/
#ifdef CORE_RCDB_DBG
#define RCDB_DBG(X) CORE_DBG(X)
#else
#define RCDB_DBG(X) /* no operation */
#endif

/**********************************************
    Box boot performance measurement debug
**********************************************/
#ifdef CORE_BOX_BOOT_PERFORMANCE_MEASUREMENT
/* CQ:1922315*/
#ifndef ENABLE_FAST_DEBUG_TRACES
#define PERF_DBG(a) printf a
#else
#define PERF_DBG(a)
#endif
#else
#define PERF_DBG(a)
#endif

/**********************************************
 *             IP Debug
**********************************************/
#ifdef CORE_IPDBG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define IPDBG_DBG(X)            CoreDebugLogEx(IPSTREAM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define IPDBG_DBG(X)            CORE_DBG(X)
#endif
#else
#define IPDBG_DBG(X) /* no operation */
#endif
/******************************* End of subtitle related debug macros *************************/

#ifdef CORE_LAST_ERROR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define LAST_ERROR_DBG(X)       CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define LAST_ERROR_DBG(X)       CORE_DBG(X)
#endif
#else
#define LAST_ERROR_DBG(X) /* no operation */
#endif

#ifdef CORE_FM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define FM_DBG(X)               CoreDebugLogEx(MEM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define FM_DBG(X)               CORE_DBG(X)
#endif
#else
#define FM_DBG(X) /* no operation */
#endif

/**********************************************
              MHC DEBUG
**********************************************/
#ifdef ENABLE_MHC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MHC_DBG(X)              CoreDebugLogEx(MHC_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define MHC_DBG(X)              CORE_DBG(X)
#endif
#else
#define MHC_DBG(X) /*no operation*/
#endif
/**********************************************
 *
**********************************************/
#ifdef ENABLE_BAT_SSU_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define BAT_SSU_DBG(X)          CoreDebugLogEx(DVB_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define BAT_SSU_DBG(X)          CORE_DBG(X)
#endif
#else
#define BAT_SSU_DBG(X) /*no operation*/
#endif

/**********************************************
              BDL DEBUG
**********************************************/

#ifdef CORE_BDL_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define BDL_DBG(X)              CoreDebugLogEx(DOWNLOAD_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define BDL_DBG(X)              CORE_DBG(X)
#endif
#else
#define BDL_DBG(X) /* no operation */
#endif

/**********************************************
            SDT DEBUG
**********************************************/
#ifdef CORE_SDT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SDT_DBG(X)              CoreDebugLogEx(DVB_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SDT_DBG(X)              CORE_DBG(X)
#endif
#else
#define SDT_DBG(X)      /*no operation*/
#endif
/*********************************************
*           EITSC_FLASH_STORAGE
*********************************************/
#ifdef CORE_EIT_FLASH_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EIT_FLASH_DBG(X)        CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EIT_FLASH_DBG(X)        CORE_DBG(X)
#endif
#else
#define EIT_FLASH_DBG(X) /*no operation*/
#endif

#ifdef CORE_ONDB_FS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define ONDB_FS_DBG(X)        CoreDebugLogEx(ONDB_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define ONDB_FS_DBG(X)        CORE_DBG(X)
#endif
#else
#define ONDB_FS_DBG(X) /*no operation*/
#endif

#ifdef CORE_ONDB_QUERY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define ONDB_Q_DBG(X)        CoreDebugLogEx(ONDB_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define ONDB_Q_DBG(X)        CORE_DBG(X)
#endif
#else
#define ONDB_Q_DBG(X) /*no operation*/
#endif

#ifdef CORE_CDB_MSG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CDB_MSG(X)          CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CDB_MSG(X)          CORE_DBG(X)
#endif
#else
#define CDB_MSG(X)
#endif

#ifdef CORE_CDB_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CDB_ERR(X)          CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define CDB_ERR(X)          CORE_DBG(X)
#endif
#else
#define CDB_ERR(X)
#endif

/*********************************************
*           USB ADOPTATION LAYER
*********************************************/
#ifdef CORE_UAL_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define UAL_DBG(X)              CoreDebugLogEx(UAL_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define UAL_DBG(X)              CORE_DBG(X)
#endif
#else
#define UAL_DBG(X)      /*no operation*/
#endif

#ifdef CORE_UAL_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define UAL_ERR(X)              CoreDebugLogEx(UAL_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define UAL_ERR(X)              CORE_DBG(X)
#endif
#else
#define UAL_ERR(X)    /*no operation*/
#endif

/*********************************************
*           TRECK WIFI
*********************************************/
#ifdef CORE_WIFI_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define WIFI_DBG(X)             CoreDebugLogEx(WIFI_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define WIFI_DBG(X)             CORE_DBG(X)
#endif
#else
#define WIFI_DBG(X)      /*no operation*/
#endif

#ifdef CORE_WIFI_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define WIFI_ERR(X)             CoreDebugLogEx(WIFI_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define WIFI_ERR(X)             CORE_DBG(X)
#endif
#else
#define WIFI_ERR(X)    /*no operation*/
#endif

/*********************************************
*           RESOURCE MANAGER
*********************************************/
#ifdef CORE_RESMGR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define RESMGR_DBG(X)               CoreDebugLogEx(SVM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define RESMGR_DBG(X)               CORE_DBG(X)
#endif
#else
#define RESMGR_DBG(X)      /*no operation*/
#endif

#ifdef CORE_RESMGR_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define RESMGR_ERR(X)               CoreDebugLogEx(SVM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define RESMGR_ERR(X)               CORE_DBG(X)
#endif
#else
#define RESMGR_ERR(X)    /*no operation*/
#endif

/*********************************************
*           INTEFACE TYPE
*********************************************/
#ifdef CORE_IFTYPE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define IFTYPE_DBG(X)               CoreDebugLogEx(TRECK_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define IFTYPE_DBG(X)               CORE_DBG(X)
#endif
#else
#define IFTYPE_DBG(X)      /*no operation*/
#endif

#ifdef CORE_IFTYPE_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define IFTYPE_ERR(X)               CoreDebugLogEx(TRECK_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define IFTYPE_ERR(X)               CORE_DBG(X)
#endif
#else
#define IFTYPE_ERR(X)    /*no operation*/
#endif

/*********************************************
*           BCA INFO DEBUG
*********************************************/
#ifdef  CORE_BCA_INFO_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define BCA_INFO_DBG(X)             CoreDebugLogEx(NVM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define BCA_INFO_DBG(X)             CORE_DBG(X)
#endif
#else
#define BCA_INFO_DBG(X)    /* no operation */
#endif

#ifdef CORE_MHSI_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define MHSI_DBG(X)                 CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define MHSI_DBG(X)                 CORE_DBG(X)
#endif
#else
#define MHSI_DBG(X)
#endif


#ifdef CORE_SDLM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SDLM_DBG(X)                 CoreDebugLogEx(SCHEDULE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SDLM_DBG(X)                 CORE_DBG(X)
#endif
#else
#define SDLM_DBG(X)
#endif



#ifdef CORE_HTTP_REQUESTOR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define HTTP_REQUESTOR_MSG(X)       CoreDebugLogEx(HTTP_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define HTTP_REQUESTOR_MSG(X)       CORE_DBG(X)
#endif
#else
#define HTTP_REQUESTOR_MSG(X)
#endif

#ifdef CORE_ACS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define ACS_MSG(X)                  CoreDebugLogEx(HTTP_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define ACS_MSG(X)                  CORE_DBG(X)
#endif
#else
#define ACS_MSG(X)
#endif

#ifdef CORE_EXECREQ_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define EXECREQ_MSG(X)              CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define EXECREQ_MSG(X)              CORE_DBG(X)
#endif
#else
#define EXECREQ_MSG(X)
#endif

#ifdef CORE_DM_PVR_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define UMS_DM_PVR_DEBUG(X)         CoreDebugLogEx(COMPANIONDEVICE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define UMS_DM_PVR_DEBUG(X)     CORE_DBG(X)
#endif
#else
#define UMS_DM_PVR_DEBUG(X)
#endif

#ifdef ENABLE_DUPM_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define DUPM_DBG(X)     CoreDebugLogEx(DUPM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define DUPM_DBG(X)     CORE_DBG(X)
#endif
#else
#define DUPM_DBG(X)
#endif

/* CQ 1262685 */
#ifdef ENABLE_UMR_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define UMR_DBG(X)     CoreDebugLogEx(COMPANIONDEVICE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define UMR_DBG(X)     CORE_DBG(X)
#endif
#else
#define UMR_DBG(X)
#endif

/*********************************************
*           Storing EIT-PF in HDD.
*********************************************/
#ifdef CORE_STORE_EITPF_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define STORE_EITPF_DBG(X)          CoreDebugLogEx(PF_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define STORE_EITPF_DBG(X)          CORE_DBG(X)
#endif
#else
#define STORE_EITPF_DBG(X) /* no operation */
#endif

#ifdef CORE_SCTE_SUB_LEVEL1_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SCTE_SUB_LEVEL1_DBG(X)  CoreDebugLogEx(SUBTITLE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SCTE_SUB_LEVEL1_DBG(X)  CORE_DBG(X)
#endif
#else
#define SCTE_SUB_LEVEL1_DBG(X)
#endif

#ifdef CORE_SCTE_SUB_LEVEL2_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SCTE_SUB_LEVEL2_DBG(X)  CoreDebugLogEx(SUBTITLE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SCTE_SUB_LEVEL2_DBG(X) CORE_DBG(X)
#endif
#else
#define SCTE_SUB_LEVEL2_DBG(X)
#endif

#ifdef CORE_SCTE_SUB_CRITICAL_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SCTE_SUB_CRITICAL_DBG(X)    CoreDebugLogEx(SUBTITLE_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define SCTE_SUB_CRITICAL_DBG(X) CORE_DBG(X)
#endif
#else
#define SCTE_SUB_CRITICAL_DBG(X)
#endif

#ifdef CORE_ENABLE_SDBM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define SDBM_DBG(X)         CoreDebugLogEx(CORE_XDBG_DEFAULT_COMP_ID_INDEX, DEBUG_MSG X)
#else
 #define SDBM_DBG(X)        CORE_DBG(X)
#endif
#else
 #define SDBM_DBG(X)
#endif

#ifdef ENABLE_STORAGE_UTIL_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define STORAGE_UTIL_DBG(X)   CoreDebugLogEx(STORAGE_UTIL_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define STORAGE_UTIL_DBG(X)   CORE_DBG(X)
#endif
#else
#define STORAGE_UTIL_DBG(X)    /*no operation*/
#endif

#ifdef FEATURE_REMOTE_PREVIEW
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define REMOTE_PREVIEW_DBG(X)   CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define REMOTE_PREVIEW_DBG(X)   CORE_DBG(X) /* printf X */
#endif
#else
#define REMOTE_PREVIEW_DBG(X)       /*no operation*/
#endif

#ifdef CORE_ENABLE_ADVANCE_KEY_EVENT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define KEYHANDLING_DBG(X)   CoreDebugLogEx(ADVANCE_KEY_EVENT_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define KEYHANDLING_DBG(X)   CORE_DBG(X)
#endif
#else
#define KEYHANDLING_DBG(X)      /*no operation*/
#endif

/********************************************/
/* GPRSMM Debugging                         */
/********************************************/
#ifdef CORE_GPRSM_MGR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define GPRSMM_MSG(X)      CoreDebugLogEx(GPRSMM_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define GPRSMM_MSG(X)               CORE_DBG(X)
#endif
#else
#define GPRSMM_MSG(X)       /*no operation*/
#endif


#ifdef CORE_ENABLE_TABLE_CACHING_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define NIT_BAT_CACHING_DBG(X)         CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define NIT_BAT_CACHING_DBG(X)        CORE_DBG(X)
#endif
#else
#define NIT_BAT_CACHING_DBG(X)
#endif

#ifdef CORE_ES_INFO_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define ES_INFO_DBG(X)   CoreDebugLogEx(OTHER_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define ES_INFO_DBG(X)   CORE_DBG(X) /* printf X */
#endif
#else
#define ES_INFO_DBG(X)       /*no operation*/
#endif

#ifdef ENABLE_LPS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define LPS_DBG(X)   CoreDebugLogEx(LPS_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define LPS_DBG(X)   CORE_DBG(X)
#endif
#else
#define LPS_DBG(X)    /*no operation*/
#endif

#ifdef ENABLE_FTM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define FTM_DBG(X)                 CORE_DBG_LOG(X,FTM_DEBUG_COMP_ID_INDEX)
#else
#define FTM_DBG(X)                 CORE_DBG(X)
#endif
#endif

#ifdef ENABLE_SWUPGRADE_DBG
#define SWUPGRADE_DBG(X)        CORE_DBG(X)
#else
#define SWUPGRADE_DBG(X)  /*no operation*/
#endif /*ENABLE_SWUPGRADE_DBG*/

#ifdef CORE_RF4CEOTA_DBG
#define RF4CEOTA_DBG(X)        CORE_DBG(X)
#else
#define RF4CEOTA_DBG(X)  /*no operation*/
#endif /*CORE_RF4CEOTA_DBG*/

#ifdef CORE_VOICE_DBG
#define VOICE_DBG(X)      CORE_DBG(X)
#else
#define VOICE_DBG(X)  /*no operation*/
#endif /*CORE_VOICE_DBG*/

#ifdef ENABLE_VOICE_DBG_LEVEL_1
#define VOICE_DBG_L1(X) CORE_DBG(X);
#else
#define VOICE_DBG_L1(X) VOICE_DBG(X);
#endif /* ENABLE_AUDIO_DS_DBG_LEVEL_1 */

#ifdef ENABLE_VOICE_ERROR_DBG
#define VOICE_DBG_ERR(X) CORE_DBG(X);
#else
#define VOICE_DBG_ERR(X) VOICE_DBG(X);
#endif /* ENABLE_AUDIO_DS_ERROR_DBG */

#ifdef CORE_AUDIO_DS_DBG
#define ADS_DBG(X) CORE_DBG(X)
#else
#define ADS_DBG(X)  /*no operation*/
#endif /*CORE_AUDIO_DS_DBG*/

#ifdef ENABLE_AUDIO_DS_DBG_LEVEL_1
#define ADS_DBG_L1(X) CORE_DBG(X);
#else
#define ADS_DBG_L1(X) ADS_DBG(X);
#endif /* ENABLE_AUDIO_DS_DBG_LEVEL_1 */

#ifdef ENABLE_AUDIO_DS_ERROR_DBG
#define ADS_DBG_ERR(X) CORE_DBG(X);
#else
#define ADS_DBG_ERR(X) ADS_DBG(X);
#endif /* ENABLE_AUDIO_DS_ERROR_DBG */

#ifdef ENABLE_ENC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define ENC_DBG(X)                 CORE_DBG_LOG(X,ENC_DEBUG_COMP_ID_INDEX)
#else
#define ENC_DBG(X)                 CORE_DBG(X)
#endif
#else
#define ENC_DBG(X)
#endif

#ifdef ENABLE_LDAI_DBG
#define LDAI_DBG(X)     CORE_DBG(X)
#else
#define LDAI_DBG(X)
#endif

#ifdef ENABLE_MOCA_DBG
#define MOCA_DBG(X)      CORE_DBG(X)
#else
#define MOCA_DBG(X)  /*no operation*/
#endif /*CORE_MOCA_DBG*/

#ifdef ENABLE_BRIDGE_DBG
#define BRIDGE_DBG(X)      CORE_DBG(X)
#else
#define BRIDGE_DBG(X)  /*no operation*/
#endif /*CORE_BRIDGE_DBG*/

#ifdef CORE_HMC_NWMGR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define HMC_NWMGR_MSG(X)                      CoreDebugLogEx(OFS_DEBUG_COMP_ID_INDEX, DEBUG_MSG X)
#else
#define HMC_NWMGR_MSG(X)                      CORE_DBG(X)
#endif
#else
#define HMC_NWMGR_MSG(X)              /*no operation*/
#endif

#ifdef CORE_PROVMGR_DBG
#define PROV_MGR_DBG(X)        CORE_DBG(X)
#else
#define PROV_MGR_DBG(X)  /*no operation*/
#endif /*CORE_PROVMGR_DBG*/

/**************** SECTION 3 ***************/

/* THIS SECTION FORMATS THE DEBUG MESSGAGE TO NDS STANDARD AND ROUTES THE PRINTS TO SERIAL PORT OR HDD */

#ifdef ENABLE_CORE_DBG

#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
#define CORE_DBG(X)         CoreDebugLogEx(CORE_XDBG_DEFAULT_COMP_ID_INDEX, DEBUG_MSG X)
#else
/*
 * core_dbg_comp_id is unused if XDebug is not used, as we register core as a single component
 */
#define CORE_DBG(X) CoreDebugLog X
#endif

#else

#define CORE_DBG(X) /*no operation*/

#endif

#ifdef ENABLE_CASM_DBG

#define CASM_DBG(X) CasmDebugLog X

#else

#define CASM_DBG(X) /*no operation*/

#endif

/*********************************************
*           SAC-Support Debug
*********************************************/
#ifdef ENABLE_SAC_DBG

#define SAC_DBG(X) CasmDebugLog X

#else

#define SAC_DBG(X) /*no operation*/

#endif

/*********************************************
*           PXM-Support Debug
*********************************************/
#ifdef ENABLE_PXM_DBG
#define PXM_DBG(X) CasmDebugLog X
#else
#define PXM_DBG(X) /*no operation*/
#endif

/*********************************************
*           VG Session Support Debug
*********************************************/
#ifdef CASM_VGSS_DBG
#define VGSS_DBG(X)        CASM_DBG(X)
#else
#define VGSS_DBG(X) /*no operation*/
#endif

#ifdef ENABLE_HEP_DBG

#define HEP_DBG(X) CasmDebugLog X

#else

#define HEP_DBG(X) /*no operation*/

#endif

#ifdef ENABLE_CI_CAM_DBG

#define CASM_CI_DBG(X) CasmDebugLog X

#else

#define CASM_CI_DBG(X) /*no operation*/

#endif

#ifdef BOOTUP_PROFILING_ENABLED

#define BOOTUP_DBG(X)               ProfilingDebugLog X

#else

#define BOOTUP_DBG(X) /*No operation*/

#endif

/*********************************************
*           IP Heartbeat Support Debug
*********************************************/
#ifdef CORE_SVM_IPHEARTBEAT_DBG
#define CORE_DBG_HB(X)     CORE_DBG(X)
#else
#define CORE_DBG_HB(X)     /*no operation*/
#endif

/*****************************************************
*          Memory usage and free memory analysis Debug
******************************************************/

#ifdef ENABLE_RAM_ANALYSIS
void HEAPSIZE_PoolBreakup (void);
void HEAP_SIZE_PoolBreakup (void);
void Section_PoolBreakup(void);

#ifdef MEM_LOGS_TO_FILE 
#define MEMORY_ANALYSIS_LOG_FILE_NAME "/mnt/flash/memoryanalysis.log"
#define MEM_ANALYSIS_LOG_TO_FILE(msg, ...)   do {\
                                                void *fp = NULL; \
                                                fp = fopen(MEMORY_ANALYSIS_LOG_FILE_NAME, "ab"); \
                                                if(fp!=NULL){ \
                                                    fprintf( \
                                                        fp, \
                                                       msg "\n",\
                                                       ##__VA_ARGS__);\
                                                    fclose(fp);\
                                                } \
                                            } while (0);

#define MEM_ANALYSIS_LOG(param) MEM_ANALYSIS_LOG_TO_FILE param
#else
#define MEM_ANALYSIS_LOG(param) printf param; printf("\n");fflush(0);
#endif
#else
#define MEM_ANALYSIS_LOG(param) /*no operation*/
#endif


ULONG GetCMMMemUsage(void);

#ifdef BOOTUP_PROFILING_ENABLED

#define BOOTUP_PROFILING_INIT()\
                                                                ULONG start_time=0;\
                                                                ULONG end_time=0;\
                                                                ULONG diff_time=0;\
                                                                UBYTE* taskname = NULL;

#define BOOTUP_PROFILING_GET_START_TIME()                       APIGetTimeInMS(&start_time);

#define BOOTUP_PROFILING_UPDATE_TIME_TAKEN(taskname)            APIGetTimeInMS(&end_time);\
                                                                diff_time = (end_time-start_time);\
                                                                UpdateInitimeTaken(diff_time,taskname);\
                                                                start_time=0;\
                                                                end_time=0;\
                                                                diff_time=0;

#else

#define BOOTUP_PROFILING_INIT()                                 /*Do Nothing*/

#define BOOTUP_PROFILING_GET_START_TIME()                       /*Do Nothing*/

#define BOOTUP_PROFILING_UPDATE_TIME_TAKEN(taskname)            /*Do Nothing*/

#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* __COREDBG_H__ */
