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
#define PRINT_KEYS
#endif

/**************** SECTION 2 ***************/

/* THIS SECTION INCLUDES THE ACTUAL FEATURE/MODULE SPECIFIC DEBUG MACRO WHICH ARE USED IN THE SOURCE FILES */



#ifdef CORE_EITPFO_DBG
#define EIT_PFO_DBG(X)      CORE_DBG(X)
#else
#define EIT_PFO_DBG(X)      /*no operation*/
#endif

#ifdef CORE_API_SYSTEM_DBG
#define API_SYSTEM_DBG(X)      CORE_DBG(X)
#else
#define API_SYSTEM_DBG(X)  /*no operation*/
#endif

#ifdef CORE_API_SERVMON_DBG
#define API_SERVMON_DBG(X)      CORE_DBG(X)
#else
#define API_SERVMON_DBG(X)  /*no operation*/
#endif

#ifdef CORE_API_DVBSI_DBG
#define API_DVBSI_DBG(X)      CORE_DBG(X)
#else
#define API_DVBSI_DBG(X)    /*no operation*/
#endif

#ifdef CORE_DSMCC_DBG
#define DSMCC_TRACE(X)      CORE_DBG(X)
#else
#define DSMCC_TRACE(X)  /*no operation*/
#endif

#ifdef CORE_MACROVISION_DBG
#define MACROVISION_DEBUG(X)		CORE_DBG(X)
#else
#define MACROVISION_DEBUG(X)		/*no operation*/
#endif

#ifdef CORE_TUNE_DBG
#define TUNE_DEBUG(X)		CORE_DBG(X)
#else
#define TUNE_DEBUG(X)		/*no operation*/
#endif

#ifdef CORE_FDCA_DBG
#define FDCA_DEBUG(X)		CORE_DBG(X)
#else
#define FDCA_DEBUG(X)		/*no operation*/
#endif

#ifdef CORE_SCAN_DBG
#define SCAN_DEBUG(X)		CORE_DBG(X)
#else
#define SCAN_DEBUG(X)		/*no operation*/
#endif

#ifdef CORE_EITSC_SCAN_DBG
#define EITSCAN_DBG(X)      CORE_DBG(X)
#else
#define EITSCAN_DBG(X)      /*no operation*/
#endif

#ifdef CORE_UTIL_PING_DBG
#define UTIL_PING_DBG(X)      CORE_DBG(X)
#else
#define UTIL_PING_DBG(X)      /*no operation*/
#endif
/********************************************/
/* Multi Offer Control Debugging   */
/********************************************/

#ifdef CORE_MOC_PPV_PRIMARY_DBG
#define MOC_TB_DEBUG(X)                      CORE_DBG(X)
#define MOC_LOCK_DEBUG(X)                  CORE_DBG(X)
#else
#define MOC_TB_DEBUG(X)                      /*no operation*/
#define MOC_LOCK_DEBUG(X)                 /*no operation*/
#endif

#ifdef CORE_MOC_PPV_SECONDARY_DBG
#define MOC_ST_DEBUG(X)                     CORE_DBG(X)
#define MOC_DEBUG(X)                           CORE_DBG(X)
#define MOC_PARSE_DEBUG(X)               CORE_DBG(X)
#else
#define MOC_ST_DEBUG(X)                  /*no operation*/
#define MOC_DEBUG(X)                            /*no operation*/
#define MOC_PARSE_DEBUG(X)   /*no operation*/
#endif

/********************************************/
/* Multi Offer Event Debugging   */
/********************************************/

#ifdef CORE_MOE_PPV_PRIMARY_DBG
#define MOE_TB_DEBUG(X)                      CORE_DBG(X)
#define MOE_DUMP_DEBUG(X)                 CORE_DBG(X)
#else
#define MOE_TB_DEBUG(X)                      /*no operation*/
#define MOE_DUMP_DEBUG(X)     /*no operation*/
#endif

#ifdef CORE_MOE_PPV_SECONDARY_DBG
#define MOE_ST_DEBUG(X)                      CORE_DBG(X)
#define MOE_CALL_DEBUG(X)                  CORE_DBG(X)
#define MOE_PARSE_DEBUG(X)                CORE_DBG(X)
#define MOE_MEM_DEBUG(X)                   CORE_DBG(X)
#define MOE_STORAGE_DEBUG(X)           CORE_DBG(X)
#else
#define MOE_ST_DEBUG(X)                 /*no operation*/
#define MOE_CALL_DEBUG(X)             /*no operation*/
#define MOE_PARSE_DEBUG(X)          /*no operation*/
#define MOE_MEM_DEBUG(X)                  /*no operation*/
#define MOE_STORAGE_DEBUG(X)    /*no operation*/
#endif

/********************************************/
/*  Multioffer offer  Debugging   */
/********************************************/

#ifdef CORE_MOO_PPV_PRIMARY_DBG
#define  MOO_CALL_DEBUG(X)           CORE_DBG(X)
#define  MOO_TB_DEBUG(X)               CORE_DBG(X)
#define  MOO_OFFERDB_DBG(X)         CORE_DBG(X)
#else
#define  MOO_CALL_DEBUG(X)     /*no operation*/
#define  MOO_TB_DEBUG(X)        /*no operation*/
#define  MOO_OFFERDB_DBG(X)  /*no operation*/
#endif /* CORE_MOO_PPV_PRIMARY_DBG */

#ifdef CORE_MOO_PPV_SECONDARY_DBG
#define  MOO_PARSE_DEBUG(X)             CORE_DBG(X)
#define  MOO_STORAGE_DEBUG(X)         CORE_DBG(X)
#define  MOO_MEM_DEBUG(X)                 CORE_DBG(X)
#define  MOO_ST_DEBUG(X)                    CORE_DBG(X)
#else
#define  MOO_PARSE_DEBUG(X)          /*no operation*/
#define  MOO_STORAGE_DEBUG(X)      /*no operation*/
#define  MOO_MEM_DEBUG(X)              /*no operation*/
#define  MOO_ST_DEBUG(X)                 /*no operation*/
#endif /* CORE_MOO_PPV_SECONDARY_DBG */

/********************************************/
/*  Multioffer extended  Debugging   */
/********************************************/

#ifdef CORE_MOX_PPV_PRIMARY_DBG
#define MOX_TB_DEBUG(X)           CORE_DBG(X)
#define MOX_DUMP_DEBUG(X)      CORE_DBG(X)
#else
#define MOX_TB_DEBUG(X)     /*no operation*/
#define MOX_DUMP_DEBUG(X)    /*no operation*/
#endif  /* CORE_MOX_PPV_PRIMARY_DBG */

#ifdef CORE_MOX_PPV_SECONDARY_DBG
#define MOX_ST_DEBUG(X)         CORE_DBG(X)
#define MOX_PARSE_DEBUG(X)   CORE_DBG(X)
#else
#define MOX_ST_DEBUG(X)          /*no operation*/
#define MOX_PARSE_DEBUG(X)    /*no operation*/
#endif  /* CORE_MOX_PPV_SECONDARY_DBG */

/********************************************/
/* Treck                                    */
/********************************************/
#ifdef CORE_TRECK_DBG
#define TRECK_MSG(X)		CORE_DBG(X)
#else
#define TRECK_MSG(X)		/*no operation*/
#endif /*  CORE_TRECK_DBG */

#ifdef CORE_TRECK_EXTENDED_DBG
#define TRECK_EXTENDED_MSG(X)		CORE_DBG(X)
#else
#define TRECK_EXTENDED_MSG(X)		/*no operation*/
#endif /* CORE_TRECK_EXTENDED_DBG */


/********************************************/
/* Player Debugging                         */
/********************************************/
#ifdef CORE_PLAYER_DBG
#define PLAYER_MSG(X)		CORE_DBG(X)
#else
#define PLAYER_MSG(X)		/*no operation*/
#endif

/********************************************/
/* IP Streaming Debugging                   */
/********************************************/
#ifdef CORE_IPSTREAMING_DBG
#define IP_STREAMING_MSG(X)		CORE_DBG(X)
#else
#define IP_STREAMING_MSG(X)		/*no operation*/
#endif

/********************************************/
/* HTTP Streaming Debugging                   */
/********************************************/
#ifdef CORE_NWFSTREAMING_DBG
#define NWF_STREAMING_MSG(X)		CORE_DBG(X)
#else
#define NWF_STREAMING_MSG(X)		/*no operation*/
#endif

/********************************************/
/* IPTV Debugging                           */
/********************************************/
#ifdef CORE_SVM_IPSTATUS_HDLR_DBG
#define SVM_IPSTATUS_HDLR_MSG(X)     CORE_DBG(X)
#else
#define SVM_IPSTATUS_HDLR_MSG(X)     /*no operation*/
#endif
#ifdef CFGDOC_DBG
#define CFGDOC_MSG(X)     CORE_DBG(X)
#else
#define CFGDOC_MSG(X)     /*no operation*/
#endif
/* VOD Client Abstraction Layer Debugging   */
/********************************************/
#ifdef CORE_VCAL_DBG
#define VCAL_MSG(X)		CORE_DBG(X)
#else
#define VCAL_MSG(X)		/*no operation*/
#endif

#ifdef  CORE_OCT_TB_DBG
#define OCT_TB_MSG(X)    CORE_DBG(X)
#else
#define OCT_TB_MSG(X)    /*no operation*/
#endif

#ifdef CORE_OCT_NQ_DBG
#define OCT_NQ_MSG(X)    CORE_DBG(X)
#else
#define OCT_NQ_MSG(X)    /*no operation*/
#endif

#ifdef CORE_SVM_IPFE_DBG
#define SVM_IPFE_MSG(X)          CORE_DBG(X)
#else
#define SVM_IPFE_MSG(X)
#endif


#ifdef CORE_OIG_DBG
#define OIG_MSG(X)       CORE_DBG(X)
#else
#define OIG_MSG(X)      /*no operation*/
#endif

#ifdef CORE_OOB_DBG
#define OOB_MSG(X)              CORE_DBG(X)
#else
#define OOB_MSG(X)              /*no operation*/
#endif
/*******End of VOD related debugging**********/

#ifdef CORE_TEMP_DBG
#define TEMP_DEBUG(X)		CORE_DBG(X)
#else
#define TEMP_DEBUG(X)		/*no operation*/
#endif

#ifdef CORE_CDB_DBG
#define CDB_DBG(X)		CORE_DBG(X)
#else
#define CDB_DBG(X)		/*no operation*/
#endif

#ifdef CORE_BFS_DBG
#define BFS_DBG(X)      CORE_DBG(X)
#else
#define BFS_DBG(X)      /*no operation*/
#endif

/********************************************/
/* Play From Memory Task Debugging          */
/********************************************/
#ifdef CORE_PFM_DBG
#define PFM_MSG(X)		CORE_DBG(X)
#else
#define PFM_MSG(X)		/*no operation*/
#endif

/* Debug print define */
#ifdef CORE_NVM_DBG
#define NVM_DBG(X)  CORE_DBG(X)
#else
#define NVM_DBG(X)  /*no operation*/
#endif /* CORE_NVM_DBG */


#ifdef CORE_CGMS_DBG
#define CGMS_DBG(X) CORE_DBG(X)
#else
#define CGMS_DBG(X) /*no operation*/
#endif

#ifdef CORE_AMS_DBG
#define AMS_DBG(X) CORE_DBG(X)
#else
#define AMS_DBG(X) /*no operation*/
#endif

#ifdef CORE_AUDIO_DBG
#define AUDIO_DBG(X) CORE_DBG(X)
#else
#define AUDIO_DBG(X) /*no operation*/
#endif

#ifdef CORE_CALLER_ID_DBG
#define CALLER_ID_DBG(X) CORE_DBG(X)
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
#define XCONN_LEVEL1_DBG(X) CORE_DBG(X)
#else
#define XCONN_LEVEL1_DBG(X) /*no operation*/
#endif

#ifdef CORE_XCONN_LEVEL2_DBG
#define XCONN_LEVEL2_DBG(X) CORE_DBG(X)
#else
#define XCONN_LEVEL2_DBG(X) /*no operation*/
#endif

#ifdef CORE_XCONN_LEVEL3_DBG
#define XCONN_LEVEL3_DBG(X) CORE_DBG(X)
#else
#define XCONN_LEVEL3_DBG(X) /*no operation*/
#endif

#ifdef CORE_CRID_DBG
#define CRID_DBG(X) CORE_DBG(X)
#else
#define CRID_DBG(X) /*no operation*/
#endif

#ifdef CORE_PUSH_DBG
#define PUSH_DBG(X) CORE_DBG(X)
#else
#define PUSH_DBG(X) /*no operation*/
#endif

#ifdef CORE_EIT_PF_DBG
#define EIT_PF_DBG(X) CORE_DBG(X)
#else
#define EIT_PF_DBG(X) /*no operation*/
#endif

#ifdef CORE_EIT_DBG
#define EIT_DBG(X) CORE_DBG(X)
#else
#define EIT_DBG(X) /*no operation*/
#endif

#ifdef CORE_PSI_DBG
#define PSI_DBG(X) CORE_DBG(X)
#else
#define PSI_DBG(X) /*no operation*/
#endif

#ifdef CORE_PMT_DBG
#define PMT_DBG(X) CORE_DBG(X)
#else
#define PMT_DBG(X) /*no operation*/
#endif

#ifdef CORE_VOD_SERVMON_CHANGES_DBG
#define VOD_SERVMON_CHANGES_DBG(X) CORE_DBG(X)
#else
#define VOD_SERVMON_CHANGES_DBG(X) /*no operation*/
#endif

#ifdef CORE_DLD_DBG
#define DLD_DBG(X) CORE_DBG(X)
#else
#define DLD_DBG(X) /*no operation*/
#endif

#ifdef CORE_SEMS_DBG
#define SEMS_DBG(X) CORE_DBG(X)
#else
#define SEMS_DBG(X) /*no operation*/
#endif

#ifdef CORE_SCRNMAN_DBG
#define SCRNMAN_DBG(X) CORE_DBG(X)
#else
#define SCRNMAN_DBG(X) /*no operation*/
#endif

#ifdef CORE_XTREAM_DBG
#define XTREAM_DBG(X) CORE_DBG(X)
#else
#define XTREAM_DBG(X) /*no operation*/
#endif

#ifdef CORE_SUPP_DBG
#define SUPP_DBG(X) CORE_DBG(X)
#else
#define SUPP_DBG(X) /*no operation*/
#endif

#ifdef CORE_TRIGGERS_DBG
#define TRIGGERS_DBG(X) CORE_DBG(X)
#else
#define TRIGGERS_DBG(X) /*no operation*/
#endif

/*************************************
    DVB Extended Info Store Debugs
*************************************/
#ifdef CORE_EXTENDED_INFO_STORE_DBG
#define EXT_INFO_STORE_DBG(X) CORE_DBG(X)
#else
#define EXT_INFO_STORE_DBG(X) /*no operation*/
#endif

#ifdef CORE_EXTENDED_INFO_STORE2_DBG
#define EXT_INFO_STORE2_DBG(X) CORE_DBG(X)
#else
#define EXT_INFO_STORE2_DBG(X) /* no operation */
#endif

/*************************************
  DVB Extended Info Retrieval Debugs
*************************************/
#ifdef CORE_EXTENDED_INFO_RETRIEVE_DBG
#define EXT_INFO_CALL_DBG(X) CORE_DBG(X)
#else
#define EXT_INFO_CALL_DBG(X) /*no operation*/
#endif

#ifdef CORE_TTXT_IF_DBG
#define TTXT_IF_DBG(X) CORE_DBG(X)
#else
#define TTXT_IF_DBG(X) /*no operation*/
#endif

#ifdef CORE_TV_CORE_DBG
#define TV_CORE_DBG(X) CORE_DBG(X)
#else
#define TV_CORE_DBG(X) /*no operation*/
#endif

#ifdef CORE_SAL_DBG
#define SAL_MSG(X)         CORE_DBG(X)
#else
#define SAL_MSG(X)              /*no operation*/
#endif /* CORE_SAL_DBG */

#ifdef CORE_RTC_DBG
#define RTC_MSG(X)              CORE_DBG(X)
#else
#define RTC_MSG(X)              /*no operation*/
#endif

#ifdef CORE_HTTPC_DBG
#define HTTPC_MSG(X)            CORE_DBG(X)
#else
#define HTTPC_MSG(X)            /*no operation*/
#endif

#ifdef CORE_OFS_DBG
#define OFS_MSG(X)              CORE_DBG(X)
#else
#define OFS_MSG(X)              /*no operation*/
#endif

#ifdef CORE_NSA_DBG
#define NSA_MSG(X)              CORE_DBG(X)
#else
#define NSA_MSG(X)              /*no operation*/
#endif

#ifdef CORE_SERVICE_GROUP_DISCOVERY_DBG
#define CORE_SERVICE_GROUP_MSG(X)  CORE_DBG(X)
#else
#define CORE_SERVICE_GROUP_MSG(X)  /*no operation*/
#endif

#ifdef CORE_HOST_CONFIG_DBG
#define CORE_HOST_CONFIG_MSG(X)  CORE_DBG(X)
#else
#define CORE_HOST_CONFIG_MSG(X)  /*no operation*/
#endif


#ifdef CC_DEBUG
#define CC_DBG(X)  CORE_DBG(X)
#else
#define CC_DBG(X)  /*no operation*/
#endif

#ifdef CC_MEM_DEBUG
#define CC_MEM_DBG(X)  CORE_DBG(X)
#else
#define CC_MEM_DBG(X)  /*no operation*/
#endif

#ifdef CC_GFX_DEBUG
#define CC_GFX_DBG(X)  CORE_DBG(X)
#else
#define CC_GFX_DBG(X)  /*no operation*/
#endif

#ifdef CCIF_DEBUG
#define CC_IF_DBG(X)  CORE_DBG(X)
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
#define CCDISP_DBG(X) CORE_DBG(X)
#else
#define CCDISP_DBG(X)
#endif

#ifdef CORE_CCTRANSCODE_DBG
#define CCTRANS_DBG(X) CORE_DBG(X)
#else
#define CCTRANS_DBG(X)
#endif

#ifdef CORE_CCDECODE_DBG
#define CCDEC_DBG(X) CORE_DBG(X)
#else
#define CCDEC_DBG(X)
#endif

#ifdef CORE_SGW_DBG
#define SGW_DBG_MSG(X)          CORE_DBG(X)
#else
#define SGW_DBG_MSG(X)          /*no operation*/
#endif

#ifdef CORESYS_DBG_DBG
#define CORESYS_MSG(a)               CORE_DBG(X)
#else
#define CORESYS_MSG(a)
#endif

#ifdef CORE_MEM_DBG
#define MEM_DBG(X)          CORE_DBG(X)
#else
#define MEM_DBG(X)          /*no operation*/
#endif

/******************************* Subtitle related debug macros *************************/

/* Debug prints common for DVB Subtitles and Teletext subtitles */
#ifdef CORE_SUB_DBG
#define SUB_DBG(X)      CORE_DBG(X)
#else
#define SUB_DBG(X)      /*no operation*/
#endif

/* Debug prints for DVB Subtitles */
#ifdef CORE_DVB_SUB_DBG
#define DVB_SUB_DBG(X)      CORE_DBG(X)
#else
#define DVB_SUB_DBG(X)      /*no operation*/
#endif

/* Top level debug prints for PES process task like event postings
   in normal scenario for both DVB subtitles and Teletext subtitles */
#ifdef CORE_PES_DBG
#define PES_DBG(X)      CORE_DBG(X)
#else
#define PES_DBG(X)      /*no operation*/
#endif

/* Top level debug prints for SDF task like event postings in
   normal scenario for both DVB subtitles and Teletext subtitles*/
#ifdef CORE_SDF_DBG
#define SDF_DBG(X)      CORE_DBG(X)
#else
#define SDF_DBG(X)      /*no operation*/
#endif

/* Debug prints for Teletext subtitles */
#ifdef CORE_TTXT_SUB_DBG
#define TTXT_SUB_DBG(X) CORE_DBG(X)
#else
#define TTXT_SUB_DBG(X) /*no operation*/
#endif

/***********************************************
              Negative Filtering debugging
 **********************************************/
#ifdef CORE_NEGATIVE_FILTERING_DBG
#define NEG_FILT_DBG(X) CORE_DBG(X)
#else
#define NEG_FILT_DBG(X)    /*no operation*/
#endif

/**********************************************
              IEX LOGGER
**********************************************/
#ifdef CORE_IEX_DBG
#define IEX_DBG(X) CORE_DBG(X)
#else
#define IEX_DBG(X) /* no operation */
#endif

/**********************************************
 *
**********************************************/
#ifdef CORE_IPDBG_DBG
#define IPDBG_DBG(X) CORE_DBG(X)
#else
#define IPDBG_DBG(X) /* no operation */
#endif
/******************************* End of subtitle related debug macros *************************/

#ifdef CORE_LAST_ERROR_DBG
#define LAST_ERROR_DBG(X) CORE_DBG(X)
#else
#define LAST_ERROR_DBG(X) /* no operation */
#endif

#ifdef CORE_FM_DBG
#define FM_DBG(X) CORE_DBG(X)
#else
#define FM_DBG(X) /* no operation */
#endif

/**********************************************
              MHC DEBUG
**********************************************/
#ifdef ENABLE_MHC_DBG
#define MHC_DBG(X) CORE_DBG(X)
#else
#define MHC_DBG(X)
#endif
/**********************************************
 *
**********************************************/
#ifdef ENABLE_BAT_SSU_DBG
#define BAT_SSU_DBG(X)     CORE_DBG(X)
#else
#define BAT_SSU_DBG(X)
#endif

/**********************************************
              BDL DEBUG
**********************************************/

#ifdef CORE_BDL_DBG
#define BDL_DBG(X) CORE_DBG(X)
#else
#define BDL_DBG(X) /* no operation */
#endif

/**********************************************
            SDT DEBUG
**********************************************/
#ifdef CORE_SDT_DBG
#define SDT_DBG(X)      CORE_DBG(X)
#else
#define SDT_DBG(X)      /*no operation*/
#endif
/*********************************************
*           EITSC_FLASH_STORAGE
*********************************************/
#ifdef CORE_EIT_FLASH_DBG
#define EIT_FLASH_DBG(X)    CORE_DBG(X)
#else
#define EIT_FLASH_DBG(X)
#endif

#ifdef CORE_CDB_MSG
#define CDB_MSG(__MSG__)    CORE_DBG(__MSG__)
#else
#define CDB_MSG(__MSG__)
#endif

#ifdef CORE_CDB_ERR
#define CDB_ERR(__MSG__)    CORE_DBG(__MSG__)
#else
#define CDB_ERR(__MSG__)
#endif


/**************** SECTION 3 ***************/

/* THIS SECTION FORMATS THE DEBUG MESSGAGE TO NDS STANDARD AND ROUTES THE PRINTS TO SERIAL PORT OR HDD */

#ifdef ENABLE_CORE_DBG

#define CORE_DBG(X) CoreDebugLog X

#else

#define CORE_DBG(X) /*no operation*/

#endif

#ifdef ENABLE_CASM_DBG

#define CASM_DBG(X) CasmDebugLog X

#else

#define CASM_DBG(X) /*no operation*/

#endif

#ifdef ENABLE_CASM_DBG

#define CONTENT_UTIL_DBG(X) CoreDebugLog X

#else

#define CONTENT_UTIL_DBG(X) /*no operation*/

#endif

#endif /* __COREDBG_H__ */
