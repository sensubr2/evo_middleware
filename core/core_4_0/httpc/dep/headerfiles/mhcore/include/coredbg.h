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

extern void CoreDebug(const char *msg_str, ...);
extern void CoreDebugLog ( ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);
extern void CasmDebugLog ( ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
void Core_PendOnCoreXDebugSemaphore(UBYTE core_dbg_comp_id);
void Core_PostCoreXDebugSemaphore(void);
#endif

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
extern EVENT_PROFILING sub_event_profile;   /* subtask.c  */
extern EVENT_PROFILING sdf_event_profile;   /* sdfbctl.c  */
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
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
#define    CORE_XDBG_MAX_COMP_ID                    (50)

#endif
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

#ifdef ENABLE_BDL_SUPPORT
/* Currently enabling for BDL testing */
#define CORE_BDL_DBG
#endif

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
#define PRINT_KEYS
#endif

/**************** SECTION 2 ***************/

/* THIS SECTION INCLUDES THE ACTUAL FEATURE/MODULE SPECIFIC DEBUG MACRO WHICH ARE USED IN THE SOURCE FILES */

#ifdef ENABLE_UMS_DM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define UMS_DM_MSG(X)   CORE_DBG_LOG(X,COMPANIONDEVICE_DEBUG_COMP_ID_INDEX)
#else
#define UMS_DM_MSG(X)   CORE_DBG(X)
#endif
#else
#define UMS_DM_MSG(X)   /*no operation*/
#endif

#ifdef ENABLE_UMS_SRS_DM_MSG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define UMS_SRS_DM_DBG(X)   CORE_DBG_LOG(X,COMPANIONDEVICE_DEBUG_COMP_ID_INDEX)
#else
#define UMS_SRS_DM_DBG(X)   CORE_DBG(X)
#endif
#else
#define UMS_SRS_DM_DBG(X)   /*no operation*/
#endif

#ifdef ENABLE_EPGCONT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EPGCONT_DBG(X)  CORE_DBG_LOG(X,COMPANIONDEVICE_DEBUG_COMP_ID_INDEX)
#else
#define EPGCONT_DBG(X)  CORE_DBG(X)
#endif
#else
#define EPGCONT_DBG(X)  /*no operation*/
#endif

#ifdef ENABLE_EITDB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EITDB_DBG(X)    CORE_DBG_LOG(X,COMPANIONDEVICE_DEBUG_COMP_ID_INDEX)
#else
#define EITDB_DBG(X)    CORE_DBG(X)
#endif
#else
#define EITDB_DBG(X)    /*no operation*/
#endif

#ifdef CORE_ASPECT_RATIO_REFACTORING_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define AR_DEBUG(X)                 CORE_DBG_LOG(X,ASPECT_RATIO_DEBUG_COMP_ID_INDEX)
#else
#define AR_DEBUG(X)                 CORE_DBG(X)
#endif
#else
#define AR_DEBUG(X)       /*no operation*/
#endif

/**PANORAMA COREDIAG CORE CLIENT REMOTE DEBUGGING**/
#ifdef CORE_COREDIAG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define COREDIAG_CLIENT_DEBUG(X)       CORE_DBG_LOG(X,OTHER_DEBUG_COMP_ID_INDEX)
#else
#define COREDIAG_CLIENT_DEBUG(X)       CORE_DBG(X)
#endif
#else
#define COREDIAG_CLIENT_DEBUG(X)       /*no operation*/
#endif

#ifdef CORE_EITPFO_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EIT_PFO_DBG(X)              CORE_DBG_LOG(X,PF_DEBUG_COMP_ID_INDEX)
#else
#define EIT_PFO_DBG(X)              CORE_DBG(X)
#endif
#else
#define EIT_PFO_DBG(X)      /*no operation*/
#endif

#ifdef CORE_API_SYSTEM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define API_SYSTEM_DBG(X)           CORE_DBG_LOG(X,API_DEBUG_COMP_ID_INDEX)
#else
#define API_SYSTEM_DBG(X)           CORE_DBG(X)
#endif
#else
#define API_SYSTEM_DBG(X)  /*no operation*/
#endif

#ifdef CORE_API_SERVMON_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define API_SERVMON_DBG(X)          CORE_DBG_LOG(X,API_DEBUG_COMP_ID_INDEX)
#else
#define API_SERVMON_DBG(X)          CORE_DBG(X)
#endif
#else
#define API_SERVMON_DBG(X)  /*no operation*/
#endif

#ifdef CORE_API_DVBSI_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define API_DVBSI_DBG(X)            CORE_DBG_LOG(X,API_DEBUG_COMP_ID_INDEX)
#else
#define API_DVBSI_DBG(X)            CORE_DBG(X)
#endif
#else
#define API_DVBSI_DBG(X)    /*no operation*/
#endif

#ifdef CORE_DSMCC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define DSMCC_TRACE(X)              CORE_DBG_LOG(X,DSMCC_DEBUG_COMP_ID_INDEX)
#else
#define DSMCC_TRACE(X)              CORE_DBG(X)
#endif
#else
#define DSMCC_TRACE(X)  /*no operation*/
#endif

#ifdef CORE_MACROVISION_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define MACROVISION_DEBUG(X)        CORE_DBG_LOG(X,COPY_PROTECTION_COMP_ID_INDEX)
#else
#define MACROVISION_DEBUG(X)        CORE_DBG(X)
#endif
#else
#define MACROVISION_DEBUG(X)        /*no operation*/
#endif

#ifdef CORE_TUNE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define TUNE_DEBUG(X)               CORE_DBG_LOG(X,XCONN_DEBUG_COMP_ID_INDEX)
#else
#define TUNE_DEBUG(X)               CORE_DBG(X)
#endif
#else
#define TUNE_DEBUG(X)       /*no operation*/
#endif

#ifdef CORE_FDCA_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define FDCA_DEBUG(X)               CORE_DBG_LOG(X,OTHER_DEBUG_COMP_ID_INDEX)
#else
#define FDCA_DEBUG(X)               CORE_DBG(X)
#endif
#else
#define FDCA_DEBUG(X)       /*no operation*/
#endif

#ifdef CORE_SCAN_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SCAN_DEBUG(X)               CORE_DBG_LOG(X,OTHER_DEBUG_COMP_ID_INDEX)
#else
#define SCAN_DEBUG(X)               CORE_DBG(X)
#endif
#else
#define SCAN_DEBUG(X)       /*no operation*/
#endif

#ifdef CORE_EITSC_SCAN_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EITSCAN_DBG(X)              CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define EITSCAN_DBG(X)              CORE_DBG(X)
#endif
#else
#define EITSCAN_DBG(X)      /*no operation*/
#endif

#ifdef CORE_DROID_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define DROID_CORE_DEBUG(X)         CORE_DBG_LOG(X,DROID_DEBUG_COMP_ID_INDEX)
#else
#define DROID_CORE_DEBUG(X)         CORE_DBG(X)
#endif
#else
#define DROID_CORE_DEBUG(X)      /*no operation*/
#endif

#ifdef CORE_UTIL_PING_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define UTIL_PING_DBG(X)            CORE_DBG_LOG(X,UTIL_DEBUG_COMP_ID_INDEX)
#else
#define UTIL_PING_DBG(X)            CORE_DBG(X)
#endif
#else
#define UTIL_PING_DBG(X)      /*no operation*/
#endif

#ifdef CORE_PMT_CACHE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define PMT_CACHE_DBG(X)            CORE_DBG_LOG(X,PMT_DEBUG_COMP_ID_INDEX)
#else
#define PMT_CACHE_DBG(X)            CORE_DBG(X)
#endif
#else
#define PMT_CACHE_DBG(X)    /* no operation */
#endif

#ifdef CORE_EIT_CIRCULAR_LEVEL1_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EIT_CIRCULAR_LEVEL1_DBG(X)      CORE_DBG_LOG(X,CIRCULAR_GUIDE_DEBUG_COMP_ID_INDEX)
#else
#define EIT_CIRCULAR_LEVEL1_DBG(X)      CORE_DBG(X)
#endif
#else
#define EIT_CIRCULAR_LEVEL1_DBG(X)    /* no operation */
#endif

#ifdef CORE_EIT_CIRCULAR_LEVEL2_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EIT_CIRCULAR_LEVEL2_DBG(X)      CORE_DBG_LOG(X,CIRCULAR_GUIDE_DEBUG_COMP_ID_INDEX)
#else
#define EIT_CIRCULAR_LEVEL2_DBG(X)      CORE_DBG(X)
#endif
#else
#define EIT_CIRCULAR_LEVEL2_DBG(X)    /* no operation */
#endif

#ifdef CORE_EIT_CIRCULAR_ERR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EIT_CIRCULAR_ERR_DBG(X)         CORE_DBG_LOG(X,CIRCULAR_GUIDE_DEBUG_COMP_ID_INDEX)
#else
#define EIT_CIRCULAR_ERR_DBG(X)         CORE_DBG(X)
#endif
#else
#define EIT_CIRCULAR_ERR_DBG(X)    /* no operation */
#endif

#ifdef CORE_SW_WDT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SW_WDT_DBG(X)               CORE_DBG_LOG(X,WDT_DEBUG_COMP_ID_INDEX)
#else
#define SW_WDT_DBG(X)               CORE_DBG(X)
#endif
#else
#define SW_WDT_DBG(X)           /*no operation*/
#endif

#ifdef CORE_UTIL_ADNS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define UTIL_ADNS_DBG(X)            CORE_DBG_LOG(X,UTIL_DEBUG_COMP_ID_INDEX)
#else
#define UTIL_ADNS_DBG(X)            CORE_DBG(X)
#endif
#else
#define UTIL_ADNS_DBG(X)      /*no operation*/
#endif
/********************************************/
/* Multi Offer Control Debugging   */
/********************************************/

#ifdef CORE_MOC_PPV_PRIMARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define MOC_TB_DEBUG(X)                    CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define MOC_LOCK_DEBUG(X)                  CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#else
#define MOC_TB_DEBUG(X)                    CORE_DBG(X)
#define MOC_LOCK_DEBUG(X)                  CORE_DBG(X)
#endif
#else
#define MOC_TB_DEBUG(X)                      /*no operation*/
#define MOC_LOCK_DEBUG(X)                 /*no operation*/
#endif

#ifdef CORE_MOC_PPV_SECONDARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define MOC_ST_DEBUG(X)                  CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define MOC_DEBUG(X)                     CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define MOC_PARSE_DEBUG(X)               CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define MOE_TB_DEBUG(X)                   CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define MOE_DUMP_DEBUG(X)                 CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#else
#define MOE_TB_DEBUG(X)                   CORE_DBG(X)
#define MOE_DUMP_DEBUG(X)                 CORE_DBG(X)
#endif
#else
#define MOE_TB_DEBUG(X)                   /*no operation*/
#define MOE_DUMP_DEBUG(X)                 /*no operation*/
#endif

#ifdef CORE_MOE_PPV_SECONDARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define MOE_ST_DEBUG(X)                    CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define MOE_CALL_DEBUG(X)                  CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define MOE_PARSE_DEBUG(X)                 CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define MOE_MEM_DEBUG(X)                   CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define MOE_STORAGE_DEBUG(X)               CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define  MOO_CALL_DEBUG(X)          CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define  MOO_TB_DEBUG(X)            CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define  MOO_OFFERDB_DBG(X)         CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define  MOO_PARSE_DEBUG(X)          CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define  MOO_STORAGE_DEBUG(X)        CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define  MOO_MEM_DEBUG(X)            CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define  MOO_ST_DEBUG(X)             CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define MOX_TB_DEBUG(X)             CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define MOX_DUMP_DEBUG(X)           CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#else
#define MOX_TB_DEBUG(X)             CORE_DBG(X)
#define MOX_DUMP_DEBUG(X)           CORE_DBG(X)
#endif  /* CORE_MOX_PPV_PRIMARY_DBG */
#else
#define MOX_TB_DEBUG(X)             /*no operation*/
#define MOX_DUMP_DEBUG(X)           /*no operation*/
#endif  /* CORE_MOX_PPV_PRIMARY_DBG */

#ifdef CORE_MOX_PPV_SECONDARY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define MOX_ST_DEBUG(X)             CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
#define MOX_PARSE_DEBUG(X)          CORE_DBG_LOG(X,MO_PPV_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define TRECK_MSG(X)                CORE_DBG_LOG(X,TRECK_DEBUG_COMP_ID_INDEX)
#else
#define TRECK_MSG(X)                CORE_DBG(X)
#endif /*  CORE_TRECK_DBG */
#else
#define TRECK_MSG(X)        /*no operation*/
#endif /*  CORE_TRECK_DBG */

#ifdef CORE_TRECK_EXTENDED_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define TRECK_EXTENDED_MSG(X)       CORE_DBG_LOG(X,TRECK_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define PLAYER_MSG(X)               CORE_DBG_LOG(X,PLAYER_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define IP_STREAMING_MSG(X)         CORE_DBG_LOG(X,IPSTREAM_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define NWF_STREAMING_MSG(X)        CORE_DBG_LOG(X,NWFSTREAM_DEBUG_COMP_ID_INDEX)
#else
#define NWF_STREAMING_MSG(X)        CORE_DBG(X)
#endif
#else
#define NWF_STREAMING_MSG(X)        /*no operation*/
#endif

#ifdef CORE_NWF_SI_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define NWF_SI_MSG(X)               CORE_DBG_LOG(X,NWFSTREAM_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define NWF_DIAG_MSG(X)             CORE_DBG_LOG(X,NWFSTREAM_DEBUG_COMP_ID_INDEX)
#else
#define NWF_DIAG_MSG(X)             CORE_DBG(X)
#endif /*CORE_NWF_DIAG_DBG*/
#else
#define NWF_DIAG_MSG(X)
#endif /*CORE_NWF_DIAG_DBG*/

/********************************************/
/* CMDC Debugging                   */
/********************************************/
//#define CORE_CMDC_DBG

#ifdef CORE_CMDC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CAL_MSG(X)                  CORE_DBG_LOG(X,CMDC_DEBUG_COMP_ID_INDEX)
#else /* !CORE_CMDC_DBG */
#define CAL_MSG(X)                  CORE_DBG(X)
#endif/* CORE_CMDC_DBG */
#else /* !CORE_CMDC_DBG */
#define CAL_MSG(X)        /*no operation*/
#endif/* CORE_CMDC_DBG */


//#define CORE_CMDC_DBG_L2
#ifdef CORE_CMDC_DBG_L2
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CAL_MSG_L2(X)               CORE_DBG_LOG(X,CMDC_DEBUG_COMP_ID_INDEX)
#else /* !CORE_CMDC_DBG */
#define CAL_MSG_L2(X)               CORE_DBG(X)
#endif/* CORE_CMDC_DBG */
#else /* !CORE_CMDC_DBG */
#define CAL_MSG_L2(X)        /*no operation*/
#endif/* CORE_CMDC_DBG */

#ifdef CORE_CMDC_CAL_TIME_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CAL_TIME_MSG(X)             CORE_DBG_LOG(X,CMDC_DEBUG_COMP_ID_INDEX)
#else
#define CAL_TIME_MSG(X)             CORE_DBG(X)
#endif /*CORE_CMDC_CAL_TIME_DBG*/
#else
#define CAL_TIME_MSG(X) /*no operation*/
#endif /*CORE_CMDC_CAL_TIME_DBG*/

/********************************************/
/* IPTV Debugging                           */
/********************************************/
#ifdef CORE_SVM_IPSTATUS_HDLR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SVM_IPSTATUS_HDLR_MSG(X)     CORE_DBG_LOG(X,SVM_DEBUG_COMP_ID_INDEX)
#else
#define SVM_IPSTATUS_HDLR_MSG(X)     CORE_DBG(X)
#endif
#else
#define SVM_IPSTATUS_HDLR_MSG(X)     /*no operation*/
#endif
#ifdef CFGDOC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CFGDOC_MSG(X)                CORE_DBG_LOG(X,IPSTREAM_DEBUG_COMP_ID_INDEX)
#else
#define CFGDOC_MSG(X)                CORE_DBG(X)
#endif
#else
#define CFGDOC_MSG(X)     /*no operation*/
#endif
/* VOD Client Abstraction Layer Debugging   */
/********************************************/
#ifdef CORE_VCAL_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define VCAL_MSG(X)                   CORE_DBG_LOG(X,VCAL_DEBUG_COMP_ID_INDEX)
#else
#define VCAL_MSG(X)                   CORE_DBG(X)
#endif
#else
#define VCAL_MSG(X)     /*no operation*/
#endif

#ifdef  CORE_OCT_TB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define OCT_TB_MSG(X)                  CORE_DBG_LOG(X,OCT_DEBUG_COMP_ID_INDEX)
#else
#define OCT_TB_MSG(X)                  CORE_DBG(X)
#endif
#else
#define OCT_TB_MSG(X)    /*no operation*/
#endif

#ifdef CORE_OCT_NQ_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define OCT_NQ_MSG(X)                   CORE_DBG_LOG(X,OCT_DEBUG_COMP_ID_INDEX)
#else
#define OCT_NQ_MSG(X)                   CORE_DBG(X)
#endif
#else
#define OCT_NQ_MSG(X)    /*no operation*/
#endif

#ifdef CORE_SVM_IPFE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SVM_IPFE_MSG(X)                 CORE_DBG_LOG(X,SVM_DEBUG_COMP_ID_INDEX)
#else
#define SVM_IPFE_MSG(X)                 CORE_DBG(X)
#endif
#else
#define SVM_IPFE_MSG(X)     /*no operation*/
#endif


#ifdef CORE_OIG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define OIG_MSG(X)                      CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define OIG_MSG(X)                      CORE_DBG(X)
#endif
#else
#define OIG_MSG(X)      /*no operation*/
#endif

#ifdef CORE_OOB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define OOB_MSG(X)                      CORE_DBG_LOG(X,IPSTREAM_DEBUG_COMP_ID_INDEX)
#else
#define OOB_MSG(X)                      CORE_DBG(X)
#endif
#else
#define OOB_MSG(X)              /*no operation*/
#endif
/*******End of VOD related debugging**********/

#ifdef CORE_TEMP_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define TEMP_DEBUG(X)                   CORE_DBG_LOG(X,OTHER_DEBUG_COMP_ID_INDEX)
#else
#define TEMP_DEBUG(X)                   CORE_DBG(X)
#endif
#else
#define TEMP_DEBUG(X)       /*no operation*/
#endif

#ifdef CORE_CDB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CDB_DBG(X)                      CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define CDB_DBG(X)                      CORE_DBG(X)
#endif
#else
#define CDB_DBG(X)      /*no operation*/
#endif

#ifdef CORE_BFS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define BFS_DBG(X)                      CORE_DBG_LOG(X,BFS_DEBUG_COMP_ID_INDEX)
#else
#define BFS_DBG(X)                      CORE_DBG(X)
#endif
#else
#define BFS_DBG(X)      /*no operation*/
#endif

/********************************************/
/* Play From Memory Task Debugging          */
/********************************************/
#ifdef CORE_PFM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define PFM_MSG(X)                      CORE_DBG_LOG(X,PFM_DEBUG_COMP_ID_INDEX)
#else
#define PFM_MSG(X)                      CORE_DBG(X)
#endif
#else
#define PFM_MSG(X)      /*no operation*/
#endif

/* Debug print define */
#define NVM_MSG(X)  CORE_DBG(X)
#ifdef CORE_NVM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define NVM_DBG(X)                      CORE_DBG_LOG(X,NVM_DEBUG_COMP_ID_INDEX)
#else
#define NVM_DBG(X)                      CORE_DBG(X)
#endif /* CORE_NVM_DBG */
#else
#define NVM_DBG(X)  /*no operation*/
#endif /* CORE_NVM_DBG */


#ifdef CORE_CGMS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CGMS_DBG(X)                     CORE_DBG_LOG(X,COPY_PROTECTION_COMP_ID_INDEX)
#else
#define CGMS_DBG(X)                     CORE_DBG(X)
#endif
#else
#define CGMS_DBG(X) /*no operation*/
#endif

#ifdef CORE_AMS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define AMS_DBG(X)                      CORE_DBG_LOG(X,AMS_DEBUG_COMP_ID_INDEX)
#else
#define AMS_DBG(X)                      CORE_DBG(X)
#endif
#else
#define AMS_DBG(X) /*no operation*/
#endif

#ifdef CORE_AUDIO_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define AUDIO_DBG(X)                    CORE_DBG_LOG(X,AUDIO_DEBUG_COMP_ID_INDEX)
#else
#define AUDIO_DBG(X)                    CORE_DBG(X)
#endif
#else
#define AUDIO_DBG(X) /*no operation*/
#endif

#ifdef CORE_CALLER_ID_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CALLER_ID_DBG(X)                CORE_DBG_LOG(X,OTHER_DEBUG_COMP_ID_INDEX)
#else
#define CALLER_ID_DBG(X)                CORE_DBG(X)
#endif
#else
#define CALLER_ID_DBG(X) /*no operation*/
#endif

/**********************************************************
*        xconn level debugs
*XCONN_LEVEL1_DBG -xconnection(creation)related debugs
*XCONN_LEVEL2_DBG -channel change analysis debugs
*XCONN_LEVEL3_DBG -producer, consumer, demux related debugs
***********************************************************/


#ifdef CORE_XCONN_LEVEL1_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define XCONN_LEVEL1_DBG(X)             CORE_DBG_LOG(X,XCONN_DEBUG_COMP_ID_INDEX)
#else
#define XCONN_LEVEL1_DBG(X)             CORE_DBG(X)
#endif
#else
#define XCONN_LEVEL1_DBG(X) /*no operation*/
#endif

#ifdef CORE_XCONN_LEVEL2_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define XCONN_LEVEL2_DBG(X)             CORE_DBG_LOG(X,XCONN_DEBUG_COMP_ID_INDEX)
#else
#define XCONN_LEVEL2_DBG(X)             CORE_DBG(X)
#endif
#else
#define XCONN_LEVEL2_DBG(X) /*no operation*/
#endif

#ifdef CORE_XCONN_LEVEL3_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define XCONN_LEVEL3_DBG(X)             CORE_DBG_LOG(X,XCONN_DEBUG_COMP_ID_INDEX)
#else
#define XCONN_LEVEL3_DBG(X)             CORE_DBG(X)
#endif
#else
#define XCONN_LEVEL3_DBG(X) /*no operation*/
#endif

#ifdef CORE_COMMON_XCONN_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define COMMON_XCONN_DBG(X)             CORE_DBG_LOG(X,XCONN_DEBUG_COMP_ID_INDEX)
#else
#define COMMON_XCONN_DBG(X)             CORE_DBG(X)
#endif
#else
#define COMMON_XCONN_DBG(X) /*no operation*/
#endif

#ifdef CORE_CRID_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CRID_DBG(X)                     CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define CRID_DBG(X)                     CORE_DBG(X)
#endif
#else
#define CRID_DBG(X) /*no operation*/
#endif

#ifdef CORE_PUSH_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define PUSH_DBG(X)                     CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define PUSH_DBG(X)                     CORE_DBG(X)
#endif
#else
#define PUSH_DBG(X) /*no operation*/
#endif

#ifdef CORE_EIT_PF_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EIT_PF_DBG(X)                   CORE_DBG_LOG(X,PF_DEBUG_COMP_ID_INDEX)
#else
#define EIT_PF_DBG(X)                   CORE_DBG(X)
#endif
#else
#define EIT_PF_DBG(X) /*no operation*/
#endif

#ifdef CORE_EIT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EIT_DBG(X)                      CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define EIT_DBG(X)                      CORE_DBG(X)
#endif
#else
#define EIT_DBG(X) /*no operation*/
#endif

#ifdef CORE_TRUST_EIT_FLAG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EITSCFLG_SDT_DBG(X)             CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define EITSCFLG_SDT_DBG(X)             CORE_DBG(X)
#endif
#else
#define EITSCFLG_SDT_DBG(X) /*no operation*/
#endif

#ifdef CORE_PSI_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define PSI_DBG(X)                      CORE_DBG_LOG(X,DVB_DEBUG_COMP_ID_INDEX)
#else
#define PSI_DBG(X)                      CORE_DBG(X)
#endif
#else
#define PSI_DBG(X) /*no operation*/
#endif

#ifdef CORE_PMT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define PMT_DBG(X)                      CORE_DBG_LOG(X,PMT_DEBUG_COMP_ID_INDEX)
#else
#define PMT_DBG(X)                      CORE_DBG(X)
#endif
#else
#define PMT_DBG(X) /*no operation*/
#endif

#ifdef CORE_VOD_SERVMON_CHANGES_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define VOD_SERVMON_CHANGES_DBG(X)      CORE_DBG_LOG(X,SVM_DEBUG_COMP_ID_INDEX)
#else
#define VOD_SERVMON_CHANGES_DBG(X)      CORE_DBG(X)
#endif
#else
#define VOD_SERVMON_CHANGES_DBG(X) /*no operation*/
#endif

#ifdef CORE_DLD_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define DLD_DBG(X)                      CORE_DBG_LOG(X,OTHER_DEBUG_COMP_ID_INDEX)
#else
#define DLD_DBG(X)                      CORE_DBG(X)
#endif
#else
#define DLD_DBG(X) /*no operation*/
#endif

#ifdef CORE_SEMS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SEMS_DBG(X)                     CORE_DBG_LOG(X,SEMS_DEBUG_COMP_ID_INDEX)
#else
#define SEMS_DBG(X)                     CORE_DBG(X)
#endif
#else
#define SEMS_DBG(X) /*no operation*/
#endif

#ifdef CORE_SCRNMAN_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SCRNMAN_DBG(X)                  CORE_DBG_LOG(X,SCRNMAN_DEBUG_COMP_ID_INDEX)
#else
#define SCRNMAN_DBG(X)                  CORE_DBG(X)
#endif
#else
#define SCRNMAN_DBG(X) /*no operation*/
#endif

#ifdef CORE_XTREAM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define XTREAM_DBG(X)                   CORE_DBG_LOG(X,SCRNMAN_DEBUG_COMP_ID_INDEX)
#else
#define XTREAM_DBG(X)                   CORE_DBG(X)
#endif
#else
#define XTREAM_DBG(X) /*no operation*/
#endif

#ifdef CORE_SUPP_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SUPP_DBG(X)                     CORE_DBG_LOG(X,DVB_DEBUG_COMP_ID_INDEX)
#else
#define SUPP_DBG(X)                     CORE_DBG(X)
#endif
#else
#define SUPP_DBG(X) /*no operation*/
#endif

#ifdef CORE_TRIGGERS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define TRIGGERS_DBG(X)                 CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EXT_INFO_STORE_DBG(X)           CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define EXT_INFO_STORE_DBG(X)           CORE_DBG(X)
#endif
#else
#define EXT_INFO_STORE_DBG(X) /*no operation*/
#endif

#ifdef CORE_EXTENDED_INFO_STORE2_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EXT_INFO_STORE2_DBG(X)          CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EXT_INFO_CALL_DBG(X)            CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define EXT_INFO_CALL_DBG(X)            CORE_DBG(X)
#endif
#else
#define EXT_INFO_CALL_DBG(X) /*no operation*/
#endif

#ifdef CORE_TTXT_IF_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define TTXT_IF_DBG(X)                  CORE_DBG_LOG(X,TTXT_DEBUG_COMP_ID_INDEX)
#else
#define TTXT_IF_DBG(X)                  CORE_DBG(X)
#endif
#else
#define TTXT_IF_DBG(X) /*no operation*/
#endif

#ifdef CORE_TV_CORE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define TV_CORE_DBG(X)                  CORE_DBG_LOG(X,TV_CORE_DEBUG_COMP_ID_INDEX)
#else
#define TV_CORE_DBG(X)                  CORE_DBG(X)
#endif
#else
#define TV_CORE_DBG(X) /*no operation*/
#endif

#ifdef CORE_SAL_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SAL_MSG(X)                      CORE_DBG_LOG(X,SAL_DEBUG_COMP_ID_INDEX)
#else
#define SAL_MSG(X)                      CORE_DBG(X)
#endif /* CORE_SAL_DBG */
#else
#define SAL_MSG(X)              /*no operation*/
#endif /* CORE_SAL_DBG */

#ifdef CORE_RTC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define RTC_MSG(X)                       CORE_DBG_LOG(X,RTC_DEBUG_COMP_ID_INDEX)
#else
#define RTC_MSG(X)                       CORE_DBG(X)
#endif
#else
#define RTC_MSG(X)              /*no operation*/
#endif

#ifdef CORE_HTTPC_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define HTTPC_MSG(X)                    CORE_DBG_LOG(X,HTTP_DEBUG_COMP_ID_INDEX)
#else
#define HTTPC_MSG(X)                    CORE_DBG(X)
#endif
#else
#define HTTPC_MSG(X)            /*no operation*/
#endif

#ifdef CORE_HTTPC_EXT_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define HTTPC_EXT_MSG(X)                CORE_DBG_LOG(X,OFS_DEBUG_COMP_ID_INDEX)
#else
#define HTTPC_EXT_MSG(X)                CORE_DBG(X)
#endif
#else
#define HTTPC_EXT_MSG(X)        /*no operation*/
#endif


#ifdef CORE_OFS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define OFS_MSG(X)                      CORE_DBG_LOG(X,OFS_DEBUG_COMP_ID_INDEX)
#else
#define OFS_MSG(X)                      CORE_DBG(X)
#endif
#else
#define OFS_MSG(X)              /*no operation*/
#endif

#ifdef CORE_NSA_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define NSA_MSG(X)                      CORE_DBG_LOG(X,OFS_DEBUG_COMP_ID_INDEX)
#else
#define NSA_MSG(X)                      CORE_DBG(X)
#endif
#else
#define NSA_MSG(X)              /*no operation*/
#endif

#ifdef CORE_SERVICE_GROUP_DISCOVERY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CORE_SERVICE_GROUP_MSG(X)       CORE_DBG_LOG(X,SERV_GRP_DISC_DEBUG_COMP_ID_INDEX)
#else
#define CORE_SERVICE_GROUP_MSG(X)       CORE_DBG(X)
#endif
#else
#define CORE_SERVICE_GROUP_MSG(X)  /*no operation*/
#endif

#ifdef CORE_HOST_CONFIG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CORE_HOST_CONFIG_MSG(X)         CORE_DBG_LOG(X,OTHER_DEBUG_COMP_ID_INDEX)
#else
#define CORE_HOST_CONFIG_MSG(X)         CORE_DBG(X)
#endif
#else
#define CORE_HOST_CONFIG_MSG(X)  /*no operation*/
#endif


#ifdef CC_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CC_DBG(X)                       CORE_DBG_LOG(X,CLOSED_CAPTION_DEBUG_COMP_ID_INDEX)
#else
#define CC_DBG(X)                       CORE_DBG(X)
#endif
#else
#define CC_DBG(X)  /*no operation*/
#endif

#ifdef CC_MEM_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CC_MEM_DBG(X)                   CORE_DBG_LOG(X,CLOSED_CAPTION_DEBUG_COMP_ID_INDEX)
#else
#define CC_MEM_DBG(X)                   CORE_DBG(X)
#endif
#else
#define CC_MEM_DBG(X)  /*no operation*/
#endif

#ifdef CC_GFX_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CC_GFX_DBG(X)                   CORE_DBG_LOG(X,GFX_DEBUG_COMP_ID_INDEX)
#else
#define CC_GFX_DBG(X)                   CORE_DBG(X)
#endif
#else
#define CC_GFX_DBG(X)  /*no operation*/
#endif

#ifdef CCIF_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CC_IF_DBG(X)                    CORE_DBG_LOG(X,CLOSED_CAPTION_DEBUG_COMP_ID_INDEX)
#else
#define CC_IF_DBG(X)                    CORE_DBG(X)
#endif
#else
#define CC_IF_DBG(X)  /*no operation*/
#endif

#if 0
#ifdef CLOSED_CAPTION_USED
/* Closed Caption debug macro */
#ifdef CC_DEBUG
extern BOOLEAN g_cc_debug_enabled;

#define CC_DBG(X) \
    do { \
        if (g_cc_debug_enabled == TRUE) \
            CORE_DBG(X) ;\
    }while(0)
#else
#define CC_DBG(X)   /*no operation*/
#endif

/* Closed Caption memory debug macro */
#ifdef CC_MEM_DEBUG
extern BOOLEAN g_cc_mem_debug_enabled;

#define CC_MEM_DBG(X) \
    do { \
        if (g_cc_mem_debug_enabled == TRUE) \
            CORE_DBG(X) ;\
    }while(0)
#else
#define CC_MEM_DBG(X)   /*no operation*/
#endif

/* Closed Caption gfx debug macro */
#ifdef CC_GFX_DEBUG
extern BOOLEAN g_cc_gfx_debug_enabled;

#define CC_GFX_DBG(X) \
    do { \
        if (g_cc_gfx_debug_enabled == TRUE) \
            CORE_DBG(X) ;\
    }while(0)
#else
#define CC_GFX_DBG(X)   /*no operation*/
#endif

/* Closed Caption interface debug macro */
#ifdef CCIF_DEBUG
extern BOOLEAN g_ccif_debug_enabled;

#define CC_IF_DBG(X) \
    do { \
        if (g_ccif_debug_enabled == TRUE) \
            CORE_DBG(X) ;\
    }while(0)
#else
#define CC_IF_DBG(X) /*no operation*/
#endif
#endif /* CLOSED_CAPTION_USED */

#endif

/************************* ATSC Closed Captions related debug macros **********************/

#ifdef CORE_CCDISPLAY_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CCDISP_DBG(X)               CORE_DBG_LOG(X,CLOSED_CAPTION_DEBUG_COMP_ID_INDEX)
#else
#define CCDISP_DBG(X)               CORE_DBG(X)
#endif
#else
#define CCDISP_DBG(X)
#endif

#ifdef CORE_CCTRANSCODE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CCTRANS_DBG(X)              CORE_DBG_LOG(X,CLOSED_CAPTION_DEBUG_COMP_ID_INDEX)
#else
#define CCTRANS_DBG(X)              CORE_DBG(X)
#endif
#else
#define CCTRANS_DBG(X)
#endif

#ifdef CORE_CCDECODE_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CCDEC_DBG(X)                CORE_DBG_LOG(X,CLOSED_CAPTION_DEBUG_COMP_ID_INDEX)
#else
#define CCDEC_DBG(X)                CORE_DBG(X)
#endif
#else
#define CCDEC_DBG(X)
#endif

#ifdef CORE_SGW_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SGW_DBG_MSG(X)              CORE_DBG_LOG(X,IPSTREAM_DEBUG_COMP_ID_INDEX)
#else
#define SGW_DBG_MSG(X)              CORE_DBG(X)
#endif
#else
#define SGW_DBG_MSG(X)          /*no operation*/
#endif

#ifdef CORESYS_DBG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CORESYS_MSG(X)               CORE_DBG_LOG(X,IPSTREAM_DEBUG_COMP_ID_INDEX)
#else
#define CORESYS_MSG(X)               CORE_DBG(X)
#endif
#else
#define CORESYS_MSG(X)
#endif

#ifdef CORE_MEM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define MEM_DBG(X)                    CORE_DBG_LOG(X,MEM_DEBUG_COMP_ID_INDEX)
#else
#define MEM_DBG(X)                    CORE_DBG(X)
#endif
#else
#define MEM_DBG(X)          /*no operation*/
#endif

/******************************* Subtitle related debug macros *************************/

/* Debug prints common for DVB Subtitles and Teletext subtitles */
#ifdef CORE_SUB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SUB_DBG(X)              CORE_DBG_LOG(X,SUBTITLE_DEBUG_COMP_ID_INDEX)
#else
#define SUB_DBG(X)              CORE_DBG(X)
#endif
#else
#define SUB_DBG(X)      /*no operation*/
#endif

/* Debug prints for DVB Subtitles */
#ifdef CORE_DVB_SUB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define DVB_SUB_DBG(X)          CORE_DBG_LOG(X,SUBTITLE_DEBUG_COMP_ID_INDEX)
#else
#define DVB_SUB_DBG(X)          CORE_DBG(X)
#endif
#else
#define DVB_SUB_DBG(X)      /*no operation*/
#endif

/* Top level debug prints for PES process task like event postings
   in normal scenario for both DVB subtitles and Teletext subtitles */
#ifdef CORE_PES_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define PES_DBG(X)              CORE_DBG_LOG(X,SUBTITLE_DEBUG_COMP_ID_INDEX)
#else
#define PES_DBG(X)              CORE_DBG(X)
#endif
#else
#define PES_DBG(X)      /*no operation*/
#endif

/* Top level debug prints for SDF task like event postings in
   normal scenario for both DVB subtitles and Teletext subtitles*/
#ifdef CORE_SDF_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SDF_DBG(X)              CORE_DBG_LOG(X,SUBTITLE_DEBUG_COMP_ID_INDEX)
#else
#define SDF_DBG(X)              CORE_DBG(X)
#endif
#else
#define SDF_DBG(X)      /*no operation*/
#endif

/* Debug prints for Teletext subtitles */
#ifdef CORE_TTXT_SUB_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define TTXT_SUB_DBG(X)         CORE_DBG_LOG(X,SUBTITLE_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define NEG_FILT_DBG(X)         CORE_DBG_LOG(X,NEG_FILTERING_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define IEX_DBG(X)              CORE_DBG_LOG(X,IEX_DEBUG_COMP_ID_INDEX)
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
#define PERF_DBG(a) printf a
#else
#define PERF_DBG(a)
#endif
/**********************************************
 *             IP Debug
**********************************************/
#ifdef CORE_IPDBG_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define IPDBG_DBG(X)            CORE_DBG_LOG(X,IPSTREAM_DEBUG_COMP_ID_INDEX)
#else
#define IPDBG_DBG(X)            CORE_DBG(X)
#endif
#else
#define IPDBG_DBG(X) /* no operation */
#endif
/******************************* End of subtitle related debug macros *************************/

#ifdef CORE_LAST_ERROR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define LAST_ERROR_DBG(X)       CORE_DBG_LOG(X,OTHER_DEBUG_COMP_ID_INDEX)
#else
#define LAST_ERROR_DBG(X)       CORE_DBG(X)
#endif
#else
#define LAST_ERROR_DBG(X) /* no operation */
#endif

#ifdef CORE_FM_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define FM_DBG(X)               CORE_DBG_LOG(X,MEM_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define MHC_DBG(X)              CORE_DBG_LOG(X,MHC_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define BAT_SSU_DBG(X)          CORE_DBG_LOG(X,DVB_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define BDL_DBG(X)              CORE_DBG_LOG(X,DOWNLOAD_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define SDT_DBG(X)              CORE_DBG_LOG(X,DVB_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EIT_FLASH_DBG(X)        CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define EIT_FLASH_DBG(X)        CORE_DBG(X)
#endif
#else
#define EIT_FLASH_DBG(X) /*no operation*/
#endif

#ifdef CORE_CDB_MSG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CDB_MSG(X)        CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define CDB_MSG(X)        CORE_DBG(X)
#endif
#else
#define CDB_MSG(X)
#endif

#ifdef CORE_CDB_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CDB_ERR(X)        CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define CDB_ERR(X)        CORE_DBG(X)
#endif
#else
#define CDB_ERR(X)
#endif

/*********************************************
*           USB ADOPTATION LAYER
*********************************************/
#ifdef CORE_UAL_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define UAL_DBG(X)              CORE_DBG_LOG(X,UAL_DEBUG_COMP_ID_INDEX)
#else
#define UAL_DBG(X)              CORE_DBG(X)
#endif
#else
#define UAL_DBG(X)      /*no operation*/
#endif

#ifdef CORE_UAL_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define UAL_ERR(X)              CORE_DBG_LOG(X,UAL_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define WIFI_DBG(X)             CORE_DBG_LOG(X,WIFI_DEBUG_COMP_ID_INDEX)
#else
#define WIFI_DBG(X)             CORE_DBG(X)
#endif
#else
#define WIFI_DBG(X)      /*no operation*/
#endif

#ifdef CORE_WIFI_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define WIFI_ERR(X)             CORE_DBG_LOG(X,WIFI_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define RESMGR_DBG(X)               CORE_DBG_LOG(X,SVM_DEBUG_COMP_ID_INDEX)
#else
#define RESMGR_DBG(X)               CORE_DBG(X)
#endif
#else
#define RESMGR_DBG(X)      /*no operation*/
#endif

#ifdef CORE_RESMGR_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define RESMGR_ERR(X)               CORE_DBG_LOG(X,SVM_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define IFTYPE_DBG(X)               CORE_DBG_LOG(X,TRECK_DEBUG_COMP_ID_INDEX)
#else
#define IFTYPE_DBG(X)               CORE_DBG(X)
#endif
#else
#define IFTYPE_DBG(X)      /*no operation*/
#endif

#ifdef CORE_IFTYPE_ERR
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define IFTYPE_ERR(X)               CORE_DBG_LOG(X,TRECK_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define BCA_INFO_DBG(X)             CORE_DBG_LOG(X,NVM_DEBUG_COMP_ID_INDEX)
#else
#define BCA_INFO_DBG(X)             CORE_DBG(X)
#endif
#else
#define BCA_INFO_DBG(X)    /* no operation */
#endif

#ifdef CORE_MHSI_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define MHSI_DBG(X)                 CORE_DBG_LOG(X,SCHEDULE_DEBUG_COMP_ID_INDEX)
#else
#define MHSI_DBG(X)                 CORE_DBG(X)
#endif
#else
#define MHSI_DBG(X)
#endif

#ifdef CORE_HTTP_REQUESTOR_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define HTTP_REQUESTOR_MSG(X)       CORE_DBG_LOG(X,HTTP_DEBUG_COMP_ID_INDEX)
#else
#define HTTP_REQUESTOR_MSG(X)       CORE_DBG(X)
#endif
#else
#define HTTP_REQUESTOR_MSG(X)
#endif

#ifdef CORE_ACS_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define ACS_MSG(X)                  CORE_DBG_LOG(X,HTTP_DEBUG_COMP_ID_INDEX)
#else
#define ACS_MSG(X)                  CORE_DBG(X)
#endif
#else
#define ACS_MSG(X)
#endif

#ifdef CORE_EXECREQ_DBG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define EXECREQ_MSG(X)              CORE_DBG_LOG(X,OTHER_DEBUG_COMP_ID_INDEX)
#else
#define EXECREQ_MSG(X)              CORE_DBG(X)
#endif
#else
#define EXECREQ_MSG(X)
#endif

#ifdef CORE_DM_PVR_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define UMS_DM_PVR_DEBUG(X)     CORE_DBG_LOG(X,COMPANIONDEVICE_DEBUG_COMP_ID_INDEX)
#else
#define UMS_DM_PVR_DEBUG(X)     CORE_DBG(X)
#endif
#else
#define UMS_DM_PVR_DEBUG(X)
#endif

/* CQ 1262685 */
#ifdef ENABLE_UMR_DEBUG
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define UMR_DBG(X)     CORE_DBG_LOG(X,COMPANIONDEVICE_DEBUG_COMP_ID_INDEX)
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
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define STORE_EITPF_DBG(X)          CORE_DBG_LOG(X,PF_DEBUG_COMP_ID_INDEX)
#else
#define STORE_EITPF_DBG(X)          CORE_DBG(X)
#endif
#else
#define STORE_EITPF_DBG(X) /* no operation */
#endif

/*********************************************
*           Common Core Debug Log.
*********************************************/
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#ifdef ENABLE_COMMON_CORE_DBG
#define CORE_DBG(X)                 CORE_DBG_LOG(X,CORE_XDBG_DEFAULT_COMP_ID_INDEX)
#else
#define CORE_DBG(X) /*no operation*/
#endif
#endif


#ifdef CORE_SCTE_SUB_LEVEL1_DBG
#define SCTE_SUB_LEVEL1_DBG(X) CORE_DBG(X)
#else
#define SCTE_SUB_LEVEL1_DBG(X)
#endif

#ifdef CORE_SCTE_SUB_LEVEL2_DBG
#define SCTE_SUB_LEVEL2_DBG(X) CORE_DBG(X)
#else
#define SCTE_SUB_LEVEL2_DBG(X)
#endif

#ifdef CORE_SCTE_SUB_CRITICAL_DBG
#define SCTE_SUB_CRITICAL_DBG(X) CORE_DBG(X)
#else
#define SCTE_SUB_CRITICAL_DBG(X)
#endif


/**************** SECTION 3 ***************/

/* THIS SECTION FORMATS THE DEBUG MESSGAGE TO NDS STANDARD AND ROUTES THE PRINTS TO SERIAL PORT OR HDD */

#ifdef ENABLE_CORE_DBG

/*
 * Lock the core xdebug semaphore and then update the global variable as we update here and use
 * in CoreDebugLog(). CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT is enabled only if
 * XDebug support is already enabled
 */
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT)
#define CORE_DBG_LOG(X,core_dbg_comp_id) \
                { \
                    Core_PendOnCoreXDebugSemaphore(core_dbg_comp_id); \
                    CoreDebugLog X ; \
                    Core_PostCoreXDebugSemaphore(); \
                }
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

ULONG GetCMMMemUsage(void);


#endif /* __COREDBG_H__ */
