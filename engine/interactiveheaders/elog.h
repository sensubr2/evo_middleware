/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name         :  AppEngine                                          *
*  Task/Module Name     :  Engine Debug Macros                                *
*  File Name            :  Elog.h                                             *
*  Author               :  Pramod K                                           *
*  Originated           :  Feb 24 2009                                        *
*                                                                             *
*  Description          :  Interface to define macros for logging             *
*                       :                                                     *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:          $$Date:                              *
*                                                                             *
******************************************************************************/

#ifdef DROID_DEBUG
#include"memtracer.h"
#endif

typedef enum
{
    ELOG_SEVERITY_FATAL     = 0,  /* Anything from which the STB cannot recover */
    ELOG_SEVERITY_ERROR     = 1,  /* Critical errors from which there is no recovery code */
    ELOG_SEVERITY_WARNING   = 2,  /* Intended for errors from which the component can recover */
    ELOG_SEVERITY_CAUTION   = 3,  /* Should be used for any unexpected flow */
    ELOG_SEVERITY_NOTICE    = 4,  /* To report major events in normal flow (this is called NOTICE) */
    ELOG_SEVERITY_DEBUG     = 5,  /* For normal trace messages (this is called DEBUG) */
    ELOG_SEVERITY_API       = 6,
    ELOG_SEVERITY_NONE      = 7
}ELOG_SEVERITY;

#define ENGINE_RAW_MSG_FLAG               (0x02000000uL)    /* This msg shuld be printed RAW - This value is in sync with CORE_RAW_MSG_FLAG in apixbg.h */

#define ELOG_NORMAL_DBG \
    (XDBG_BIT_ID(ELOG_SEVERITY_ERROR) | XDBG_BIT_ID(ELOG_SEVERITY_WARNING) | XDBG_BIT_ID(ELOG_SEVERITY_CAUTION) | XDBG_BIT_ID(ELOG_SEVERITY_NOTICE) | XDBG_BIT_ID(ELOG_SEVERITY_DEBUG) | XDBG_BIT_ID(ELOG_SEVERITY_API) | XDBG_BIT_ID(ELOG_SEVERITY_NONE))

extern UBYTE    g_epge_comp_id;     /*EPGE component id */
extern UBYTE    g_appmgr_comp_id;   /*AppManager component id */
extern UBYTE    g_iengine_comp_id;  /*IEngine component id */
extern UBYTE 	g_gim_comp_id;  	/*Girgit Manager component id */
extern UBYTE 	g_respool_comp_id;  	/*Girgit Manager component id */

extern UBYTE    g_vdgd_comp_id;   /*Videoguard component id */
extern UBYTE    g_xtvrcm_comp_id;   /*Xtvrcm component id */
extern UBYTE    g_xtvrb_comp_id;   /*XtvReviewBuffer component id */
extern UBYTE    g_smst_comp_id;   /*Streamstate component id */
extern UBYTE    g_strm_comp_id;   /*Stream component id */
extern UBYTE    g_xtveim_comp_id;   /*Xtveim component id */
extern UBYTE    g_xtvsim_comp_id;   /*Xtvsim component id */
extern UBYTE    g_biss_comp_id;   /*Biss component id */
extern UBYTE    g_nfx_comp_id;  /*Netflix Component id*/
extern UBYTE    g_purchase_comp_id;   /*Purchase  & NatPurchase component id */
extern UBYTE    g_storage_comp_id;   /*storage component id */
extern UBYTE    g_gsearch_comp_id;   /*global search component id */
extern UBYTE    g_gsearchreq_comp_id;   /*global search request component id */
extern UBYTE    g_mdm_comp_id;   /*metadata MDM  & NatMDM component id */
extern UBYTE    g_appm_comp_id;   /*AppManager component id */
extern UBYTE    g_dcssprgm_comp_id;   /*DCSS component id */

extern UBYTE    g_transportStream_comp_id;   /*transport Stream component id */
extern UBYTE    g_player_comp_id;   /*Player component id */
extern UBYTE    g_ip_comp_id;   /*IP component id */
extern UBYTE    g_xtvsignup_comp_id;   /*XTVSignup component id */
extern UBYTE    g_dlna_comp_id;   /*DLNA & NatDLNA component id */
extern UBYTE    g_plug_comp_id;   /*pluggable Device component id */
extern UBYTE    g_xdev_comp_id;   /*XTV Device validation component id */
extern UBYTE    g_push_vod_comp_id;   /*XPush & VOD component id */
extern UBYTE    g_dvbsi_comp_id;   /*DVB SI component id */
extern UBYTE    g_ifcc_comp_id;   /*IFCC component id */

/*
Purchase (+NatPurchase)  "PURC:EPGE"
Storage                             "STOR:EPGE"
GlobalSearch (+NatGlobalSearch)  "GSRC:EPGE"
Global_search_Request,      "GSRR:EPGE"
MDM_Util (+ NatMDM), "MDMU:EPGE"
AppManager,   "APPM:EPGE"
AppState,   "EPGE"
TransportStream, "TRST:EPGE"
Player,         "PLYR:EPGE"
IP,                "IPLG:EPGE"
XTVSignup,    "XSIN:EPGE"
DLNA(+NatDLNA),"DLNA:EPGE"
pluggableDevice, "PLUG:EPGE"
XTVDeviceValidation. "XDEV:EPGE"
XPUSH + VOD : "PUVD:EPGE"
DVBSI : "DVBS:EPGE"
*/

#ifdef ENABLE_FAST_DEBUG_TRACES
#define T_DBG(X) LOG_DBG_1(X)
#define LOG_DBG_1(X) LOG_DBG_2 X
#define LOG_DBG_2(X) LogDataToRAM  X
extern void LogDataToRAM(unsigned long  int filter, unsigned long  int parameter_def, const unsigned long  int key_identifier,  ... );
#endif

/*   Error and Fatal logs are needed to be enabled for all the modules all the time */
/*  hence putting them if the compiler option is in debug mode. */
/*   FATAL LOGS refers to some wrong memory allocation etc . */

#if (defined _DEBUG || defined LIVESTREAMING_MILESTONE_DEBUG)

    #define APPENG_INFO_HDR             EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
    #define APPENG_ERROR_HDR            EngineDebugHeader(ELOG_SEVERITY_ERROR,COMP_ID,__FILE__,"",__LINE__)
    #define APPENG_FATAL_HDR            EngineDebugHeader(ELOG_SEVERITY_FATAL,COMP_ID,__FILE__,"",__LINE__)
    #define APPENG_RAW_HDR              EngineDebugHeader(ENGINE_RAW_MSG_FLAG,COMP_ID,__FILE__,"",__LINE__)
    #define APPENG_ERROR_DBG(params)    EngineDebug params
    #define APPENG_FATAL_DBG(params)    EngineDebug params
    #define APPENG_RAW_DBG(params)      EngineDebug params

    #ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT

    #define APPENG_VDGD_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_vdgd_comp_id,__FILE__,"",__LINE__)
    #define APPENG_XTVRCM_INFO_HDR             EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_xtvrcm_comp_id,__FILE__,"",__LINE__)
    #define APPENG_XTVRB_INFO_HDR              EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_xtvrb_comp_id,__FILE__,"",__LINE__)
    #define APPENG_SMST_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_smst_comp_id,__FILE__,"",__LINE__)
    #define APPENG_STREAM_INFO_HDR             EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_strm_comp_id,__FILE__,"",__LINE__)
    #define APPENG_XTVEIM_INFO_HDR             EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_xtveim_comp_id,__FILE__,"",__LINE__)
    #define APPENG_XTVSIM_INFO_HDR             EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_xtvsim_comp_id,__FILE__,"",__LINE__)
    #define APPENG_BISS_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_biss_comp_id,__FILE__,"",__LINE__)
    #define APPENG_NFX_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_nfx_comp_id,__FILE__,"",__LINE__)
    #define APPENG_PURC_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_purchase_comp_id,__FILE__,"",__LINE__)
    #define APPENG_STOR_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_storage_comp_id,__FILE__,"",__LINE__)
    #define APPENG_GSRC_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_gsearch_comp_id,__FILE__,"",__LINE__)
    #define APPENG_GSRR_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_gsearchreq_comp_id,__FILE__,"",__LINE__)
    #define APPENG_MDMU_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_mdm_comp_id,__FILE__,"",__LINE__)
    #define APPENG_APPM_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_appm_comp_id,__FILE__,"",__LINE__)
    #define APPENG_EPGE_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_epge_comp_id,__FILE__,"",__LINE__)
    #define APPENG_TRST_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_transportStream_comp_id,__FILE__,"",__LINE__)
    #define APPENG_PLYR_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_player_comp_id,__FILE__,"",__LINE__)
    #define APPENG_IPLG_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_ip_comp_id,__FILE__,"",__LINE__)
    #define APPENG_XSIN_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_xtvsignup_comp_id,__FILE__,"",__LINE__)
    #define APPENG_DLNA_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_dlna_comp_id,__FILE__,"",__LINE__)
    #define APPENG_PLUG_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_plug_comp_id,__FILE__,"",__LINE__)
    #define APPENG_XDEV_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_xdev_comp_id,__FILE__,"",__LINE__)
    #define APPENG_PUVD_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_push_vod_comp_id,__FILE__,"",__LINE__)
    #define APPENG_DVBS_INFO_HDR               EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_dvbsi_comp_id,__FILE__,"",__LINE__)
    #define APPENG_PREINTOTTAPP_INFO_HDR       EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_nfx_comp_id,__FILE__,"",__LINE__)
    #define APPENG_DCSSPRGM_INFO_HDR           EngineDebugHeader(ELOG_SEVERITY_DEBUG,g_dcssprgm_comp_id,__FILE__,"",__LINE__)

	#else

    #define APPENG_VDGD_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_XTVRCM_INFO_HDR             APPENG_INFO_HDR
    #define APPENG_XTVRB_INFO_HDR              APPENG_INFO_HDR
    #define APPENG_SMST_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_STREAM_INFO_HDR             APPENG_INFO_HDR
    #define APPENG_XTVEIM_INFO_HDR             APPENG_INFO_HDR
    #define APPENG_XTVSIM_INFO_HDR             APPENG_INFO_HDR
    #define APPENG_BISS_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_NFX_INFO_HDR               APPENG_INFO_HDR

    #define APPENG_PURC_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_STOR_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_GSRC_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_GSRR_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_MDMU_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_APPM_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_EPGE_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_TRST_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_PLYR_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_IPLG_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_XSIN_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_DLNA_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_PLUG_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_XDEV_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_PUVD_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_DVBS_INFO_HDR               APPENG_INFO_HDR
    #define APPENG_PREINTOTTAPP_INFO_HDR       APPENG_INFO_HDR
    #define APPENG_DCSSPRGM_INFO_HDR           APPENG_INFO_HDR
	#endif /*FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT*/

/** ITVENGINE SPECIFIC **/
#define IENGINE_INFO_HDR            EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
#define IENGINE_ERROR_HDR           EngineDebugHeader(ELOG_SEVERITY_ERROR,COMP_ID,__FILE__,"",__LINE__)
#define IENGINE_FATAL_HDR           EngineDebugHeader(ELOG_SEVERITY_FATAL,COMP_ID,__FILE__,"",__LINE__)
#define IENGINE_ERROR_DBG(params)   EngineDebug params
#define IENGINE_FATAL_DBG(params)   EngineDebug params

/** APPMGR SPECIFIC **/
#define APPMANAGER_INFO_HDR             EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
#define APPMANAGER_ERROR_HDR            EngineDebugHeader(ELOG_SEVERITY_ERROR,COMP_ID,__FILE__,"",__LINE__)
#define APPMANAGER_FATAL_HDR            EngineDebugHeader(ELOG_SEVERITY_FATAL,COMP_ID,__FILE__,"",__LINE__)
#define APPMANAGER_ERROR_DBG(params)    EngineDebug params
#define APPMANAGER_FATAL_DBG(params)    EngineDebug params

/** Girgit Manager SPECIFIC **/
#define GIRGITMGR_INFO_HDR 			EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
#define GIRGITMGR_ERROR_HDR			EngineDebugHeader(ELOG_SEVERITY_ERROR,COMP_ID,__FILE__,"",__LINE__)
#define GIRGITMGR_FATAL_HDR			EngineDebugHeader(ELOG_SEVERITY_FATAL,COMP_ID,__FILE__,"",__LINE__)
#define GIRGITMGR_ERROR_DBG(params)	EngineDebug params
#define GIRGITMGR_FATAL_DBG(params)	EngineDebug params

/** Resource Pool SPECIFIC **/
#define RESPOOL_INFO_HDR 			EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
#define RESPOOL_ERROR_HDR			EngineDebugHeader(ELOG_SEVERITY_ERROR,COMP_ID,__FILE__,"",__LINE__)
#define RESPOOL_FATAL_HDR			EngineDebugHeader(ELOG_SEVERITY_FATAL,COMP_ID,__FILE__,"",__LINE__)
#define RESPOOL_ERROR_DBG(params)	EngineDebug params
#define RESPOOL_FATAL_DBG(params)	EngineDebug params

/** IFCC Specific **/
#define IFCC_INFO_HDR 			EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
#define IFCC_ERROR_HDR			EngineDebugHeader(ELOG_SEVERITY_ERROR,COMP_ID,__FILE__,"",__LINE__)
#define IFCC_FATAL_HDR			EngineDebugHeader(ELOG_SEVERITY_FATAL,COMP_ID,__FILE__,"",__LINE__)
#define IFCC_ERROR_DBG(params)	EngineDebug params
#define IFCC_FATAL_DBG(params)	EngineDebug params

#elif ( (defined _WIN32) && (defined NDEBUG) )  /*These changes are for enabling java call stack for MHDK in release mode */
    #define APPENG_INFO_HDR
    #define APPENG_ERROR_HDR
    #define APPENG_FATAL_HDR
    #define APPENG_RAW_HDR              EngineDebugHeader(ENGINE_RAW_MSG_FLAG,COMP_ID,__FILE__,"",__LINE__)
    #define APPENG_ERROR_DBG(params)
    #define APPENG_FATAL_DBG(params)
    #define APPENG_RAW_DBG(params)      EngineDebug params

/** ITVENGINE SPECIFIC **/
#define IENGINE_INFO_HDR
#define IENGINE_ERROR_HDR
#define IENGINE_FATAL_HDR
#define IENGINE_ERROR_DBG(params)
#define IENGINE_FATAL_DBG(params)

/** APPMGR SPECIFIC **/
#define APPMANAGER_INFO_HDR
#define APPMANAGER_ERROR_HDR
#define APPMANAGER_FATAL_HDR
#define APPMANAGER_ERROR_DBG(params)
#define APPMANAGER_FATAL_DBG(params)

/** Girgit Manager SPECIFIC **/
#define GIRGITMGR_INFO_HDR
#define GIRGITMGR_ERROR_HDR
#define GIRGITMGR_FATAL_HDR
#define GIRGITMGR_ERROR_DBG(params)
#define GIRGITMGR_FATAL_DBG(params)

/** Resource Pool SPECIFIC **/
#define RESPOOL_INFO_HDR
#define RESPOOL_ERROR_HDR
#define RESPOOL_FATAL_HDR
#define RESPOOL_ERROR_DBG(params)
#define RESPOOL_FATAL_DBG(params)

/** IFCC Specific **/
#define IFCC_INFO_HDR
#define IFCC_ERROR_HDR
#define IFCC_FATAL_HDR
#define IFCC_ERROR_DBG(params)
#define IFCC_FATAL_DBG(params)

#else
    #define APPENG_INFO_HDR
    #define APPENG_ERROR_HDR
    #define APPENG_FATAL_HDR
    #define APPENG_RAW_HDR
    #define APPENG_ERROR_DBG(params)
    #define APPENG_FATAL_DBG(params)
    #define APPENG_RAW_DBG(params)

/** ITVENGINE SPECIFIC **/
#define IENGINE_INFO_HDR
#define IENGINE_ERROR_HDR
#define IENGINE_FATAL_HDR
#define IENGINE_ERROR_DBG(params)
#define IENGINE_FATAL_DBG(params)

/** APPMGR SPECIFIC **/
#define APPMANAGER_INFO_HDR
#define APPMANAGER_ERROR_HDR
#define APPMANAGER_FATAL_HDR
#define APPMANAGER_ERROR_DBG(params)
#define APPMANAGER_FATAL_DBG(params)

/** Girgit Manager SPECIFIC **/
#define GIRGITMGR_INFO_HDR
#define GIRGITMGR_ERROR_HDR
#define GIRGITMGR_FATAL_HDR
#define GIRGITMGR_ERROR_DBG(params)
#define GIRGITMGR_FATAL_DBG(params)

/** Resource Pool SPECIFIC **/
#define RESPOOL_INFO_HDR
#define RESPOOL_ERROR_HDR
#define RESPOOL_FATAL_HDR
#define RESPOOL_ERROR_DBG(params)
#define RESPOOL_FATAL_DBG(params)

/** IFCC Specific **/
#define IFCC_INFO_HDR
#define IFCC_ERROR_HDR
#define IFCC_FATAL_HDR
#define IFCC_ERROR_DBG(params)
#define IFCC_FATAL_DBG(params)


#endif

/* Feature specific logs EPGE_FEATURE_DBG */
#if (defined _DEBUG)
    #define APPENG_FEATURE_HDR          EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
    #define APPENG_FEATURE_DBG(params)  EngineDebug params
#else
    #define APPENG_FEATURE_HDR
    #define APPENG_FEATURE_DBG(params)
#endif

/* Feature specific logs EPGE_CHANNEL_CHANGE_DBG */
#ifdef CHANNEL_CHANGE_ANALYSIS_LEVEL1
	#define APPENG_CHANNEL_CHANGE_HDR          APPENGINE_FeatureDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
	#define APPENG_CHANNEL_CHANGE_DBG(params) 	APPENGINE_FeatureDebugMessage params
#else
	#define APPENG_CHANNEL_CHANGE_HDR
	#define APPENG_CHANNEL_CHANGE_DBG(params)
#endif

/* Feature specific logs EPGE_BOOT_UP_PERFORMANCE_DBG */
#ifdef BOOT_UP_PERFORMANCE_LEVEL1
    #define ENG_BOOT_UP_PERFORMANCE_HDR          EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
    #define ENG_BOOT_UP_PERFORMANCE_DBG(params)  EngineDebug params
#else
    #define ENG_BOOT_UP_PERFORMANCE_HDR
    #define ENG_BOOT_UP_PERFORMANCE_DBG(params)
#endif

#ifdef ENG_IEX_LOGS
    #define IEX_ENG_LOG_HDR                    EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
    #define IEX_ENG_LOG_DBG(params)            EngineDebug params
#else
    #define IEX_ENG_LOG_HDR
    #define IEX_ENG_LOG_DBG(params)
#endif
/* ENTRY/EXIT Logs should be ON only when the ENG_ENTRY_EXIT_DBG is enabled in makefile */
/* It should be OFF otherwise                                                           */

#if (defined _DEBUG && defined ENG_ENTRY_EXIT_DBG)
    #define APPENG_ENTRY_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
    #define APPENG_EXIT_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
    #define APPENG_ENTRY_DBG(params) EngineDebug params
    #define APPENG_EXIT_DBG(params) EngineDebug params
#else
    #define APPENG_ENTRY_HDR
    #define APPENG_EXIT_HDR
    #define APPENG_ENTRY_DBG(params)
    #define APPENG_EXIT_DBG(params)
#endif

/** ITVENGINE SPECIFIC **/
#if (defined _DEBUG && defined ENG_ENTRY_EXIT_DBG)
    #define IENGINE_ENTRY_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
    #define IENGINE_EXIT_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
    #define IENGINE_ENTRY_DBG(params) EngineDebug params
    #define IENGINE_EXIT_DBG(params) EngineDebug params
#else
    #define IENGINE_ENTRY_HDR
    #define IENGINE_EXIT_HDR
    #define IENGINE_ENTRY_DBG(params)
    #define IENGINE_EXIT_DBG(params)
#endif

/** APPMGR SPECIFIC **/
#if (defined _DEBUG && defined ENG_ENTRY_EXIT_DBG)
    #define APPMANAGER_ENTRY_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
    #define APPMANAGER_EXIT_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
    #define APPMANAGER_ENTRY_DBG(params) EngineDebug params
    #define APPMANAGER_EXIT_DBG(params) EngineDebug params
#else
    #define APPMANAGER_ENTRY_HDR
    #define APPMANAGER_EXIT_HDR
    #define APPMANAGER_ENTRY_DBG(params)
    #define APPMANAGER_EXIT_DBG(params)
#endif

/** Girgit Manager SPECIFIC **/
#if (defined _DEBUG && defined ENG_ENTRY_EXIT_DBG)
	#define GIRGITMGR_ENTRY_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
	#define GIRGITMGR_EXIT_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
	#define GIRGITMGR_ENTRY_DBG(params) EngineDebug params
	#define GIRGITMGR_EXIT_DBG(params) EngineDebug params
#else
	#define GIRGITMGR_ENTRY_HDR
	#define GIRGITMGR_EXIT_HDR
	#define GIRGITMGR_ENTRY_DBG(params)
	#define GIRGITMGR_EXIT_DBG(params)
#endif

/** Resource Pool SPECIFIC **/
#if (defined _DEBUG && defined ENG_ENTRY_EXIT_DBG)
	#define RESPOOL_ENTRY_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
	#define RESPOOL_EXIT_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
	#define RESPOOL_ENTRY_DBG(params) EngineDebug params
	#define RESPOOL_EXIT_DBG(params) EngineDebug params
#else
	#define RESPOOL_ENTRY_HDR
	#define RESPOOL_EXIT_HDR
	#define RESPOOL_ENTRY_DBG(params)
	#define RESPOOL_EXIT_DBG(params)
#endif

/** IFCC Specific **/
#if (defined _DEBUG && defined ENG_ENTRY_EXIT_DBG)
	#define IFCC_ENTRY_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
	#define IFCC_EXIT_HDR  EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
	#define IFCC_ENTRY_DBG(params) EngineDebug params
	#define IFCC_EXIT_DBG(params) EngineDebug params
#else
	#define IFCC_ENTRY_HDR
	#define IFCC_EXIT_HDR
	#define IFCC_ENTRY_DBG(params)
	#define IFCC_EXIT_DBG(params)
#endif

/*  INFO LOGS ARE needed to be module specific .... where the  module is decided to be file specific ... */
#if (defined _DEBUG && (defined ENG_XTVTAG_DBG || defined ENG_ALL_DBG))
    #define EPGE_XTVTAG_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
    #define EPGE_XTVTAG_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_LUMINOSITY_DBG || defined ENG_ALL_DBG))
    #define EPGE_LUMINOSITY_DBG(params)  \
               APPENG_INFO_HDR;          \
               EngineDebug params
#else
    #define EPGE_LUMINOSITY_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_APPBASE_DBG || defined ENG_ALL_DBG))
    #define EPGE_APPBASE_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
    #define EPGE_APPBASE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_APPINIT_DBG || defined ENG_ALL_DBG))
#define EPGE_APPINIT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_APPINIT_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_APPMGRIMPLVOD_DBG || defined ENG_ALL_DBG))
#define EPGE_APPMGRIMPLVOD_DBG(params)    \
               APPENG_PUVD_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_APPMGRIMPLVOD_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_APPVOD_DBG || defined ENG_ALL_DBG))
#define EPGE_APPVOD_DBG(params)   \
               APPENG_PUVD_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_APPVOD_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_ITVEVENT_DBG || defined ENG_ALL_DBG))
#define EPGE_ITVEVENT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_ITVEVENT_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_APPSTATE_DBG || defined ENG_ALL_DBG))
#define EPGE_APPSTATE_DBG(params)   \
               APPENG_EPGE_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_APPSTATE_DBG(params)
#endif

#if ( defined _DEBUG && (defined EPGE_THIRDPARTYAPP_DBG || defined ENG_ALL_DBG))
#define EPGE_THIRDPARTYAPP_DBG(params)   \
               APPENG_EPGE_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_THIRDPARTYAPP_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_AZLISTING_DBG || defined ENG_ALL_DBG))
#define EPGE_AZLISTING_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_AZLISTING_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_BISS_DBG || defined ENG_ALL_DBG))
    #define EPGE_BISS_DBG(params)   \
               APPENG_BISS_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_BISS_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_BLOCKED_DBG || defined ENG_ALL_DBG))
#define EPGE_BLOCKED_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_BLOCKED_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_BMAIL_DBG || defined ENG_ALL_DBG))
#define EPGE_BMAIL_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_BMAIL_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_CAM_DBG || defined ENG_ALL_DBG))
#define EPGE_CAM_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_CAM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_DIAGNOSTICS_DBG || defined ENG_ALL_DBG))
#define EPGE_DIAGNOSTICS_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_DIAGNOSTICS_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_DATA2IRD_DBG || defined ENG_ALL_DBG))
#define EPGE_DATA2IRD_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_DATA2IRD_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_LEDDISPLAY_DBG || defined ENG_ALL_DBG))
#define EPGE_LEDDISPLAY_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_LEDDISPLAY_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_SEVENSEGMENTDISPLAY_DBG || defined ENG_ALL_DBG))
#define EPGE_SEVENSEGMENTDISPLAY_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SEVENSEGMENTDISPLAY_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_GIRGIT_DBG || defined ENG_ALL_DBG))
#define EPGE_GIRGIT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_GIRGIT_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_DVBEIM_DBG || defined ENG_ALL_DBG))
#define EPGE_DVBEIM_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_DVBEIM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_EXTEVTSEARCH_DBG || defined ENG_ALL_DBG))
#define EPGE_EXTEVTSEARCH_DBG(params)   \
               APPENG_GSRR_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_EXTEVTSEARCH_DBG(params)
#endif


#if (defined _DEBUG && (defined ENG_FAVOURITES_DBG || defined ENG_ALL_DBG))
#define EPGE_FAVOURITES_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_FAVOURITES_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_PROFILE_DBG || defined ENG_ALL_DBG))
#define EPGE_PROFILE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PROFILE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_FORCETUNE_DBG || defined ENG_ALL_DBG))
#define EPGE_FORCETUNE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_FORCETUNE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_FFSINF_DBG || defined ENG_ALL_DBG))
#define EPGE_FFSINF_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_FFSINF_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_HIDEF_DBG || defined ENG_ALL_DBG))
#define EPGE_HIDEF_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_HIDEF_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_IP_DBG || defined ENG_ALL_DBG))
#define EPGE_IP_DBG(params)   \
               APPENG_IPLG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_IP_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_KEYBOARD_DBG || defined ENG_ALL_DBG))
#define EPGE_KEYBOARD_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_KEYBOARD_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_L2VBIDI_DBG || defined ENG_ALL_DBG))
#define EPGE_L2VBIDI_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_L2VBIDI_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_L2VLIGAT_DBG || defined ENG_ALL_DBG))
#define EPGE_L2VLIGAT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_L2VLIGAT_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_L2VSHAPE_DBG || defined ENG_ALL_DBG))
#define EPGE_L2VSHAPE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_L2VSHAPE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_LANGUAGE_DBG || defined ENG_ALL_DBG))
#define EPGE_LANGUAGE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_LANGUAGE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_MOSAIC_DBG || defined ENG_ALL_DBG))
#define EPGE_MOSAIC_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_MOSAIC_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_LEDDISPLAY_DBG || defined ENG_ALL_DBG))
#define EPGE_LEDDISPLAY_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_LEDDISPLAY_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_PALATTE_DBG || defined ENG_ALL_DBG))
#define EPGE_PALATTE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PALATTE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_PARENTAL_DBG || defined ENG_ALL_DBG))
#define EPGE_PARENTAL_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PARENTAL_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_PERSISTENTSTORE_DBG || defined ENG_ALL_DBG))
#define EPGE_PERSISTENTSTORE_DBG(params)   \
               APPENG_STOR_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PERSISTENTSTORE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_PURCHASE_DBG || defined ENG_ALL_DBG))
#define EPGE_PURCHASE_DBG(params)   \
               APPENG_PURC_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PURCHASE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_RESPOOL_DBG || defined ENG_ALL_DBG))
#define EPGE_RESPOOL_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_RESPOOL_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_PLUGGABLEDEVICE_DBG || defined ENG_ALL_DBG))
#define EPGE_PLUGGABLEDEVICE_DBG(params)   \
               APPENG_PLUG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PLUGGABLEDEVICE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVDEVICEVALIDATION_DBG || defined ENG_ALL_DBG))
#define EPGE_XTVDEVICEVALIDATION_DBG(params)   \
               APPENG_XDEV_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVDEVICEVALIDATION_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_REMOTEBOOK_DBG || defined ENG_ALL_DBG))
#define EPGE_REMOTEBOOK_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_REMOTEBOOK_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_REMOTEACTION_DBG || defined ENG_ALL_DBG))
#define EPGE_REMOTEACTION_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_REMOTEACTION_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_STATES_DBG || defined ENG_ALL_DBG))
#define EPGE_STATES_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_STATES_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_SYSTEM_DBG || defined ENG_ALL_DBG))
#define EPGE_SYSTEM_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SYSTEM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_VFDFP_DBG || defined ENG_ALL_DBG))
#define EPGE_VFDFP_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_VFDFP_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_LEDFP_DBG || defined ENG_ALL_DBG))
#define EPGE_LEDFP_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_LEDFP_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_FRONTPANEL_DBG || defined ENG_ALL_DBG))
#define EPGE_FRONT_PANEL_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_FRONT_PANEL_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_AUTOSTANDBY_DBG || defined ENG_ALL_DBG))
#define EPGE_AUTOSTANDBY_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_AUTOSTANDBY_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_TEXTREV_DBG || defined ENG_ALL_DBG))
#define EPGE_TEXTREV_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_TEXTREV_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_VIDEOGUARD_DBG || defined ENG_ALL_DBG))
    #define EPGE_VIDEOGUARD_DBG(params)   \
               APPENG_VDGD_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_VIDEOGUARD_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_VODPLAYR_DBG || defined ENG_ALL_DBG))
#define EPGE_VODPLAYR_DBG(params) \
               APPENG_PUVD_INFO_HDR;   \
               EngineDebug params
#else
#define EPGE_VODPLAYR_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVAPPENGCLIENT_DBG || defined ENG_ALL_DBG))
#define EPGE_XTVAPPENGCLIENT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVAPPENGCLIENT_DBG(params)
#endif


#if ( defined _DEBUG && (defined ENG_APPMGRIMPL_DBG || defined ENG_ALL_DBG))
#define EPGE_APPMGRIMPL_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_APPMGRIMPL_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_CORESTUBS_DBG || defined ENG_ALL_DBG))
#define EPGE_CORESTUBS_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_CORESTUBS_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_SWDLD_DBG || defined ENG_ALL_DBG))
#define EPGE_SWDLD_DBG(params)  \
               APPENG_INFO_HDR;  \
               EngineDebug params
#else
#define EPGE_SWDLD_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_DVBSIM_DBG || defined ENG_ALL_DBG))
#define EPGE_DVBSIM_DBG(params)  \
               APPENG_DVBS_INFO_HDR;  \
               EngineDebug params
#else
#define EPGE_DVBSIM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_SERVICEQUERY_DBG || defined ENG_ALL_DBG))
#define EPGE_SERVICEQUERY_DBG(params)  \
               APPENG_INFO_HDR;  \
               EngineDebug params
#else
#define EPGE_SERVICEQUERY_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_JEPGNVMAP_DBG || defined ENG_ALL_DBG))
    #define EPGE_JEPGNVMAP_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
    #define EPGE_JEPGNVMAP_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_NVRAM_DBG || defined ENG_ALL_DBG))
#define EPGE_NVRAM_DBG(params)   \
               APPENG_STOR_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NVRAM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_NVRAMMAPPER_DBG || defined ENG_ALL_DBG))
#define EPGE_NVRAMMAPPER_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NVRAMMAPPER_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_ONSIM_DBG || defined ENG_ALL_DBG))
#define EPGE_ONSIM_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_ONSIM_DBG(params)
#endif


#if ( defined _DEBUG && (defined ENG_BLUETOOTH_DBG || defined ENG_ALL_DBG))
#define EPGE_BLUETOOTH_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_BLUETOOTH_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_ADSUBST_DBG || defined ENG_ALL_DBG))
#define EPGE_ADSUBST_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_ADSUBST_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_EITSCANSTORE_DBG || defined ENG_ALL_DBG))
#define EPGE_EITSCANSTORE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_EITSCANSTORE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_NETWORKSEARCH_DBG || defined ENG_ALL_DBG))
#define EPGE_NETWORKSEARCH_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NETWORKSEARCH_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_PPCPARAMS_DBG || defined ENG_ALL_DBG))
#define EPGE_PPCPARAMS_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PPCPARAMS_DBG(params)
#endif
#if ( defined _DEBUG && (defined ENG_STREAM_DBG || defined ENG_ALL_DBG))
    #define EPGE_STREAM_DBG(params)   \
               APPENG_STREAM_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_STREAM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_STREAMSTATE_DBG || defined ENG_ALL_DBG))
    #define EPGE_STREAMSTATE_DBG(params)   \
               APPENG_SMST_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_STREAMSTATE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVREVIEWBUFFER_DBG || defined ENG_ALL_DBG))
    #define EPGE_XTVREVIEWBUFFER_DBG(params)   \
               APPENG_XTVRB_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVREVIEWBUFFER_DBG(params)
#endif


#if ( defined _DEBUG && (defined ENG_TRANSPORTSTREAM_DBG || defined ENG_ALL_DBG))
#define EPGE_TRANSPORTSTREAM_DBG(params)   \
               APPENG_TRST_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_TRANSPORTSTREAM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVAPPINIT_DBG || defined ENG_ALL_DBG))
#define EPGE_XTVAPPINIT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVAPPINIT_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVCONTROL_DBG || defined ENG_ALL_DBG))
#define EPGE_XTVCONTROL_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVCONTROL_DBG(params)
#endif


#if ( defined _DEBUG && (defined ENG_XTVEIM_DBG || defined ENG_ALL_DBG))
    #define EPGE_XTVEIM_DBG(params)   \
               APPENG_XTVEIM_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVEIM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVMANREC_DBG || defined ENG_ALL_DBG))
#define EPGE_XTVMANREC_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVMANREC_DBG(params)
#endif

/*ENG_XTVPLUGGABLEDEVICE_DBG*/
#if ( defined _DEBUG && (defined ENG_XTVPLUGGABLEDEVICE_DBG || defined ENG_ALL_DBG))
#define EPGE_XTVPLUGGABLEDEVICE_DBG(params)   \
               APPENG_PLUG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVPLUGGABLEDEVICE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVPUSH_DBG || defined ENG_ALL_DBG))
#define EPGE_XTVPUSH_DBG(params)   \
               APPENG_PUVD_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVPUSH_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVSIGNUP_DBG || defined ENG_ALL_DBG))
#define EPGE_XTVSIGNUP_DBG(params)   \
               APPENG_XSIN_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVSIGNUP_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVSIM_DBG || defined ENG_ALL_DBG))
    #define EPGE_XTVSIM_DBG(params)   \
               APPENG_XTVSIM_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVSIM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVRCM_DBG || defined ENG_ALL_DBG))
    #define EPGE_XTVRCM_DBG(params)   \
               APPENG_XTVRCM_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVRCM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_XTVSERIES_DBG || defined ENG_ALL_DBG))
#define EPGE_XTVSERIES_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_XTVSERIES_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_SESSION_DBG || defined ENG_ALL_DBG))
#define EPGE_SESSION_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SESSION_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_IP_DBG || defined ENG_ALL_DBG))
#define EPGE_IP_DBG(params)   \
               APPENG_IPLG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_IP_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_OFFER_DBG || defined ENG_ALL_DBG))
#define EPGE_OFFER_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_OFFER_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_ADVSEARCH_DBG || defined ENG_ALL_DBG))
#define EPGE_ADVSEARCH_DBG(params)  \
               APPENG_GSRC_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_ADVSEARCH_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_PMM_DBG || defined ENG_ALL_DBG))
#define EPGE_PMM_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PMM_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_MEMTRACER_DBG || defined ENG_ALL_DBG))
    #define EPGE_MEMTRACER_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
    #define EPGE_MEMTRACER_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_AUTOFAVOURITES_DBG || defined ENG_ALL_DBG))

#define EPGE_AUTOFAVOURITES_DBG(params)  \
               APPENG_INFO_HDR;  \
               EngineDebug params

#else
#define EPGE_AUTOFAVOURITES_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_PROMOINFO_DBG || defined ENG_ALL_DBG))
#define EPGE_PROMOINFO_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PROMOINFO_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_PROMOSTORE_DBG || defined ENG_ALL_DBG))
#define EPGE_PROMOSTORE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PROMOSTORE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_SRSBOOKINGSERVER_DBG || defined ENG_ALL_DBG))
#define EPGE_SRSBOOKINGSERVER_DBG(params)   \
               APPENG_INFO_HDR;             \
               EngineDebug params
#else
#define EPGE_SRSBOOKINGSERVER_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_DLNA_DBG || defined ENG_ALL_DBG))
#define EPGE_DLNA_DBG(params)    \
               APPENG_DLNA_INFO_HDR;  \
               EngineDebug params
#else
#define EPGE_DLNA_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_APPMEDIA_DBG || defined ENG_ALL_DBG))
#define EPGE_APPMEDIA_DBG(params)   \
               APPENG_INFO_HDR;      \
               EngineDebug params
#else
#define EPGE_APPMEDIA_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_APPMGRMEDIA_DBG || defined ENG_ALL_DBG))
#define EPGE_APPMGRMEDIA_DBG(params)   \
               APPENG_INFO_HDR;      \
               EngineDebug params
#else
#define EPGE_APPMGRMEDIA_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_GLOBALSEARCH_DBG || defined ENG_ALL_DBG))
#define EPGE_GLOBALSEARCH_DBG(params)   \
               APPENG_GSRC_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_GLOBALSEARCH_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_METADATA_DBG || defined ENG_ALL_DBG))
#define EPGE_METADATA_DBG(params)   \
               APPENG_MDMU_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_METADATA_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_CMCUTIL_DBG || defined ENG_ALL_DBG))
#define EPGE_CMCUTIL_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_CMCUTIL_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_WISHLIST_DBG || defined ENG_ALL_DBG))
#define EPGE_WISHLIST_DBG(params) \
               APPENG_INFO_HDR; \
               EngineDebug params
#else
#define EPGE_WISHLIST_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_WIFI_DBG || defined ENG_ALL_DBG))
#define ENG_WIFI_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define ENG_WIFI_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_REMOTEDIAG_DBG || defined ENG_ALL_DBG))
#define EPGE_REMOTEDIAG_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_REMOTEDIAG_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_REMOTEAVTACTION_DBG || defined ENG_ALL_DBG))
#define EPGE_REMOTEAVTACTION_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_REMOTEAVTACTION_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_REMOTERCSACTION_DBG || defined ENG_ALL_DBG))
#define EPGE_REMOTERCSACTION_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_REMOTERCSACTION_DBG(params)
#endif

#if ( defined _DEBUG && (defined EPG_KARAOKE_DBG || defined ENG_ALL_DBG))
#define EPGE_KARAOKE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_KARAOKE_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_REM_CDS_ACT_DBG || defined ENG_ALL_DBG))
#define EPGE_REM_CDS_ACT_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_REM_CDS_ACT_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_IMAGECACHING_DBG || defined ENG_ALL_DBG))
#define EPGE_IMAGECACHING_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_IMAGECACHING_DBG(params)
#endif

#if ( defined _DEBUG && (defined EPGE_GATEWAY_DBG || defined ENG_ALL_DBG))
#define EPGE_GATEWAY_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_GATEWAY_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_REMOTESRSACTION_DBG || defined ENG_ALL_DBG))
#define EPGE_REMOTESRSACTION_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_REMOTESRSACTION_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_REMOTEBOOKHELPER_DBG || defined ENG_ALL_DBG))
#define EPGE_REMOTEBOOKHELPER_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_REMOTEBOOKHELPER_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_INTERACIVEBOOK_DBG || defined ENG_ALL_DBG))
#define EPGE_INTERACIVEBOOK_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_INTERACIVEBOOK_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_SDBMADAPTER_DBG || defined ENG_ALL_DBG))
#define EPGE_SDBMADAPTER_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SDBMADAPTER_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_HEPHISTORYPARSER_DBG || defined ENG_ALL_DBG))
#define EPGE_HEPHISTORYPARSER_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_HEPHISTORYPARSER_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_WISHLIST_DBG || defined ENG_ALL_DBG))
#define EPGE_WISHLIST_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_WISHLIST_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_HEPHISTORY_DBG || defined ENG_ALL_DBG))
#define EPGE_HEPHISTORY_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_HEPHISTORY_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_XTVTAG_DBG || defined ENG_ALL_DBG))
    #define EPGE_XTVTAG_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
    #define EPGE_XTVTAG_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_CONTEXT_DBG || defined ENG_ALL_DBG))
    #define EPGE_CONTEXT_DBG(params)  \
               APPENG_INFO_HDR;      \
               EngineDebug params
#else
    #define EPGE_CONTEXT_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_GPRS_DBG || defined ENG_ALL_DBG))
#define EPGE_GPRS_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_GPRS_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_DR_DBG || defined ENG_ALL_DBG))
#define EPGE_DR_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_DR_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_RF_DBG || defined ENG_ALL_DBG))
#define ENG_RF_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define ENG_RF_DBG(params)
#endif

#if ( defined _DEBUG && (defined EPGE_DCSSPRGM_DBG || defined ENG_ALL_DBG))
    #define EPGE_DCSSPRGM_DBG(params)   \
               APPENG_DCSSPRGM_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_DCSSPRGM_DBG(params)
#endif               

/***************** Macros for EPG Engine Native Files*********************************/

#if ( defined _DEBUG && (defined ENG_NATLOCATOR_DBG || defined ENG_ALL_DBG))
#define EPGE_NATLOCATOR_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATLOCATOR_DBG(params)
#endif


#if (defined _DEBUG && (defined ENG_NATTIME_DBG || defined ENG_ALL_DBG))
#define EPGE_NATTIME_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATTIME_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_NATUTIL_DBG || defined ENG_ALL_DBG))
#define EPGE_NATUTIL_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATUTIL_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATSYSTEMUTIL_DBG || defined ENG_ALL_DBG))
#define EPGE_NATSYSTEMUTIL_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATSYSTEMUTIL_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATDIAGNOSTICS_DBG || defined ENG_ALL_DBG))
#define EPGE_NATDIAGNOSTICS_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATDIAGNOSTICS_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_NATPERSISTENTSTORE_DBG || defined ENG_ALL_DBG))
#define EPGE_NATPERSISTENTSTORE_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATPERSISTENTSTORE_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATSI_DBG || defined ENG_ALL_DBG))
#define EPGE_NATSI_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATSI_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATSTREAM_DBG || defined ENG_ALL_DBG))
#define EPGE_NATSTREAM_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATSTREAM_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATSEARCH_DBG|| defined ENG_ALL_DBG))
#define EPGE_NATSEARCH_DBG(params)  \
               APPENG_GSRR_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATSEARCH_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_NATSYSTEM_DBG || defined ENG_ALL_DBG))
#define EPGE_NATSYSTEM_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATSYSTEM_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATTRANSPORTSTREAM_DBG || defined ENG_ALL_DBG))
#define EPGE_NATTRANSPORTSTREAM_DBG(params)  \
               APPENG_TRST_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATTRANSPORTSTREAM_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATXTVCONTROL_DBG || defined ENG_ALL_DBG))
#define EPGE_NATXTVCONTROL_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATXTVCONTROL_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATNVRAM_DBG || defined ENG_ALL_DBG))
#define EPGE_NATNVRAM_DBG(params)  \
               APPENG_STOR_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATNVRAM_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATHD_DBG || defined ENG_ALL_DBG))
#define EPGE_NATHD_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATHD_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_NATBLOCKED_DBG || defined ENG_ALL_DBG))
#define EPGE_NATBLOCKED_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATBLOCKED_DBG(params)
#endif



#if (defined _DEBUG && ( defined ENG_NATFAVOURITES_DBG || defined ENG_ALL_DBG))
#define EPGE_NATFAVOURITES_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATFAVOURITES_DBG(params)
#endif
#if (defined _DEBUG && ( defined ENG_NATOTHERNETWORK_DBG || defined ENG_ALL_DBG))
#define EPGE_NATOTHERNETWORK_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATOTHERNETWORK_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_NATBMAIL_DBG || defined ENG_ALL_DBG))
#define EPGE_NATBMAIL_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATBMAIL_DBG(params)
#endif



#if (defined _DEBUG && ( defined ENG_NATCAM_DBG || defined ENG_ALL_DBG))
#define EPGE_NATCAM_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATCAM_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_NATPURCHASE_DBG || defined ENG_ALL_DBG))
#define EPGE_NATPURCHASE_DBG(params)  \
               APPENG_PURC_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATPURCHASE_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_NATVIDEOGUARD_DBG || defined ENG_ALL_DBG))
#define EPGE_NATVIDEOGUARD_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATVIDEOGUARD_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_NATBISS_DBG || defined ENG_ALL_DBG))
#define EPGE_NATBISS_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATBISS_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_NATXTVSI_DBG || defined ENG_ALL_DBG))
#define EPGE_NATXTVSI_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATXTVSI_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_NONJEPGNVMAPPER_DBG || defined ENG_ALL_DBG))
#define EPGE_NONJEPGNVMAPPER_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NONJEPGNVMAPPER_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_LEGACYJEPGNVMAPPER_DBG || defined ENG_ALL_DBG))
#define EPGE_LJMAPPER_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_LJMAPPER_DBG(params)
#endif
#if (defined _DEBUG && ( defined ENG_NATIP_DBG || defined ENG_ALL_DBG))
#define EPGE_NATIP_DBG(params)  \
               APPENG_IPLG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATIP_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATOVERLAYAPP_DBG || defined ENG_ALL_DBG))
#define EPGE_NATOVERLAYAPP_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_NATOVERLAYAPP_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_CABLESCAN_DBG || defined ENG_ALL_DBG))
#define EPGE_CABLESCAN_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_CABLESCAN_DBG(params)
#endif


#if (defined _DEBUG && ( defined ENG_OVERLAYAPP_DBG || defined ENG_ALL_DBG))
#define EPGE_OVERLAYAPP_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_OVERLAYAPP_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_SIMONITORING_DBG || defined ENG_ALL_DBG))
#define EPGE_SIMONITORING_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SIMONITORING_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_USERMONITORING_DBG || defined ENG_ALL_DBG))
#define EPGE_USERMONITORING_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_USERMONITORING_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATDLNA_DBG || defined ENG_ALL_DBG))
#define EPGE_NATDLNA_DBG(params)  \
               APPENG_DLNA_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATDLNA_DBG(params)
#endif

#if (defined _DEBUG && ( defined ENG_NATMEDIA_DBG || defined ENG_ALL_DBG))
#define EPGE_NATMEDIA_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATMEDIA_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_NATGLOBALSEARCH_DBG || defined ENG_ALL_DBG))
#define EPGE_NATGLOBALSEARCH_DBG(params)   \
               APPENG_GSRC_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATGLOBALSEARCH_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_NATMDM_DBG || defined ENG_ALL_DBG))
#define EPGE_NATMDM_DBG(params)   \
               APPENG_MDMU_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATMDM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_NATREMOTEACTION_DBG || defined ENG_ALL_DBG))
#define EPGE_NATREMOTEACTION_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATREMOTEACTION_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_NATIMGCACHING_DBG || defined ENG_ALL_DBG))
#define EPGE_NATIMGCACHING_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATIMGCACHING_DBG(params)
#endif

/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_SOCKET_DBG || defined ENG_ALL_DBG))
#define EPGE_SOCKET_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_SOCKET_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_AUDCNTRL_DBG || defined ENG_ALL_DBG))
#define EPGE_AUDCNTRL_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_AUDCNTRL_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_AUDIO_DBG || defined ENG_ALL_DBG))
#define EPGE_AUDIO_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_AUDIO_DBG(params)
#endif

/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_COOKIE_DBG || defined ENG_ALL_DBG))
#define EPGE_COOKIE_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_COOKIE_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_COREFILE_DBG || defined ENG_ALL_DBG))
#define EPGE_COREFILE_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_COREFILE_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_COREMAIN_DBG || defined ENG_ALL_DBG))
#define EPGE_COREMAIN_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_COREMAIN_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_RETURNPATH_DBG || defined ENG_ALL_DBG))
#define EPGE_RETURNPATH_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_RETURNPATH_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_BDOM_DBG || defined ENG_ALL_DBG))
#define EPGE_BDOM_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_BDOM_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_TIMER_DBG || defined ENG_ALL_DBG))
#define EPGE_TIMER_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_TIMER_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_TIMER_DBG || defined ENG_ALL_DBG))
#define EPGE_TIMER_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_TIMER_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_PROGGRP_DBG || defined ENG_ALL_DBG))
#define EPGE_PROGGRP_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_PROGGRP_DBG(params)
#endif
/********************************************************************************/
#if ( (defined _WIN32) && (defined NDEBUG) )  /*Changes are required to enable mchai debugs for MHDK in release mode*/
#define EPGE_MCHAI_DBG(params)   \
                EngineDebug params
#elif ( defined _DEBUG && (defined ENG_MCHAI_DBG || defined ENG_ALL_DBG))
#define EPGE_MCHAI_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_MCHAI_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_MCHAIDEBUGGER_DBG || defined ENG_ALL_DBG))
#define EPGE_MCHAIDEBUGGER_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_MCHAIDEBUGGER_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_UTILITY_DBG || defined ENG_ALL_DBG))
#define EPGE_UTILITY_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_UTILITY_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_ENVIRON_DBG || defined ENG_ALL_DBG))
#define EPGE_ENVIRON_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_ENVIRON_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_EVENT_DBG || defined ENG_ALL_DBG))
#define EPGE_EVENT_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_EVENT_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_IVG_DBG || defined ENG_ALL_DBG))
#define EPGE_IVG_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_IVG_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_SERVICE_DBG || defined ENG_ALL_DBG))
#define EPGE_SERVICE_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_SERVICE_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_AVSTREAM_DBG || defined ENG_ALL_DBG))
#define EPGE_AVSTREAM_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_AVSTREAM_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_UTIL_DBG || defined ENG_ALL_DBG))
#define EPGE_UTIL_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_UTIL_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_HOUSEKEEPING_DBG || defined ENG_ALL_DBG))
#define EPGE_HOUSEKEEPING_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_HOUSEKEEPING_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_STARTUP_DBG || defined ENG_ALL_DBG))
#define EPGE_STARTUP_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_STARTUP_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_APPLISTNR_DBG || defined ENG_ALL_DBG))
#define EPGE_APPLISTNR_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_APPLISTNR_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_COREAPP_DBG || defined ENG_ALL_DBG))
#define EPGE_COREAPP_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_COREAPP_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_GRAPHOBJ_DBG || defined ENG_ALL_DBG))
#define EPGE_GRAPHOBJ_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_GRAPHOBJ_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_STILLPLN_DBG || defined ENG_ALL_DBG))
#define EPGE_STILLPLN_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_STILLPLN_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_VIDEO_DBG || defined ENG_ALL_DBG))
#define EPGE_VIDEO_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_VIDEO_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_ANIMIMG_DBG || defined ENG_ALL_DBG))
#define EPGE_ANIMIMG_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_ANIMIMG_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_DAVINCI_DBG || defined ENG_ALL_DBG))
#define EPGE_DAVINCI_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_DAVINCI_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_FONTMAN_DBG || defined ENG_ALL_DBG))
#define EPGE_FONTMAN_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_FONTMAN_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_IXTV_DBG || defined ENG_ALL_DBG))
#define EPGE_IXTV_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_IXTV_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_BIDI_DBG || defined ENG_ALL_DBG))
#define EPGE_BIDI_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_BIDI_DBG(params)
#endif
/********************************************************************************/

/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_NDSTOOLKIT_DBG || defined ENG_ALL_DBG))
#define EPGE_NDSTOOLKIT_DBG(params)   \
                APPENG_INFO_HDR;      \
                EngineDebug params
#else
#define EPGE_NDSTOOLKIT_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_XMLDOM_DBG || defined ENG_ALL_DBG))
#define EPGE_XMLDOM_DBG(params)  \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_XMLDOM_DBG(params)
#endif
/********************************************************************************/

#if ( defined _DEBUG && (defined ENG_APPSTORE_DBG || defined ENG_ALL_DBG))
#define EPGE_APPSTORE_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_APPSTORE_DBG(params)
#endif

/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_PLAYER_DBG || defined ENG_ALL_DBG))
#define EPGE_PLAYER_DBG(params)   \
               APPENG_PLYR_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PLAYER_DBG(params)
#endif

/********************************************************************************/

#if ( defined _DEBUG && (defined ENG_APPMGR_DBG || defined ENG_ALL_DBG))
#define EPGE_APPMGR_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_APPMGR_DBG(params)
#endif


#if ( defined _DEBUG && (defined ENG_EPGADS_DBG || defined ENG_ALL_DBG))
#define EPGE_EPGADS_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_EPGADS_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_DVRCTLG_DBG || defined ENG_ALL_DBG))
#define EPGE_DVRCTLG_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_DVRCTLG_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_AMSDATA_DBG || defined ENG_ALL_DBG))
#define EPGE_AMSDATA_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_AMSDATA_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_APPENGMUTEX_DBG || defined ENG_ALL_DBG))
#define EPGE_APPENGMUTEX_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_APPENGMUTEX_DBG(params)
#endif


/********************************************************************************/
/********************************************************************************/
#if ( defined _DEBUG && (defined ENG_APPMGR_DBG || defined ENG_ALL_DBG))
#define EPGE_APPMGR_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_APPMGR_DBG(params)
#endif

#if ( defined _DEBUG && (defined EPG_IXTV_XTVSI_DBG || defined ENG_ALL_DBG))
#define EPGE_IXTV_XTVSI_DBG(params)   \
                APPENG_INFO_HDR;        \
                EngineDebug params
#else
#define EPGE_IXTV_XTVSI_DBG(params)
#endif
#if (defined _DEBUG && (defined EPG_PINYIN_IME_DBG || defined ENG_ALL_DBG))
    #define EPGE_PINYIN_DBG(params)  \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
    #define EPGE_PINYIN_DBG(params)
#endif

/********************************************************************************/
/********************************************************************************/

/***********************                           IENGINE                      *************************/

/********************************************************************************/
/********************************************************************************/
#if ( defined _DEBUG && (defined IENGINE_SOCKET_DBG || defined ENG_ALL_DBG))
#define IENG_SOCKET_DBG(params) \
                    IENGINE_INFO_HDR; \
                    EngineDebug params
#else
#define IENG_SOCKET_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined IENGINE_IENGTASK_DBG || defined ENG_ALL_DBG))
#define IENG_IENGTASK_DBG(params) \
                    IENGINE_INFO_HDR; \
                    EngineDebug params
#else
#define IENG_IENGTASK_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined IENGINE_BDOM_DBG || defined ENG_ALL_DBG))
#define IENG_BDOM_DBG(params) \
                    IENGINE_INFO_HDR; \
                    EngineDebug params
#else
#define IENG_BDOM_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined IENGINE_APPSIGN_DBG || defined ENG_ALL_DBG))
#define IENG_APPSIGN_DBG(params) \
                    IENGINE_INFO_HDR; \
                    EngineDebug params
#else
#define IENG_APPSIGN_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined IENGINE_IVG_DBG || defined ENG_ALL_DBG))
#define IENG_IVG_DBG(params) \
                    IENGINE_INFO_HDR; \
                    EngineDebug params
#else
#define IENG_IVG_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined IENGINE_API_DBG || defined ENG_ALL_DBG))
#define IENG_API_DBG(params) \
                    IENGINE_INFO_HDR; \
                    EngineDebug params
#else
#define IENG_API_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined IENGINE_DAVINCI_DBG || defined ENG_ALL_DBG))
#define IENG_DAVINCI_DBG(params) \
                    IENGINE_INFO_HDR; \
                    EngineDebug params
#else
#define IENG_DAVINCI_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined IENGINE_XMLDOM_DBG || defined ENG_ALL_DBG))
#define IENG_XMLDOM_DBG(params) \
                    IENGINE_INFO_HDR; \
                    EngineDebug params
#else
#define IENG_XMLDOM_DBG(params)
#endif
/********************************************************************************/


/********************************************************************************/
/********************************************************************************/

/***********************                           APP MANAGER               *************************/

/********************************************************************************/
/********************************************************************************/
#if ( defined _DEBUG && (defined APPMANAGER_KEYBD_DBG || defined ENG_ALL_DBG))
#define APPMGR_KEYBD_DBG(params) \
                    APPMANAGER_INFO_HDR; \
                    EngineDebug params
#else
#define APPMGR_KEYBD_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined APPMANAGER_APPMGR_DBG || defined ENG_ALL_DBG))
#define APPMGR_APPMGR_DBG(params) \
                    APPENG_APPM_INFO_HDR; \
                    EngineDebug params
#else
#define APPMGR_APPMGR_DBG(params)
#endif
/********************************************************************************/

/********************************************************************************/
#if ( defined _DEBUG && (defined APPMANAGER_APPMGREVENT_DBG || defined ENG_ALL_DBG))
#define APPMGR_APPMGREVENT_DBG(params) \
                    APPMANAGER_INFO_HDR; \
                    EngineDebug params
#else
#define APPMGR_APPMGREVENT_DBG(params)
#endif

/********************************************************************************/
#if ( defined _DEBUG && (defined APPMANAGER_AMS_DBG || defined ENG_ALL_DBG))
#define APPMGR_AMS_DBG(params) \
                    APPMANAGER_INFO_HDR; \
                    EngineDebug params
#else
#define APPMGR_AMS_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined APPMANAGER_BOOK_REM_DBG || defined ENG_ALL_DBG))
#define APPMGR_BOOK_REM_DBG(params) \
                    APPMANAGER_INFO_HDR; \
                    EngineDebug params
#else
#define APPMGR_BOOK_REM_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined APPMANAGER_URL_DBG || defined ENG_ALL_DBG))
#define APPMGR_URL_DBG(params) \
                    APPMANAGER_INFO_HDR; \
                    EngineDebug params
#else
#define APPMGR_URL_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined APPMANAGER_HOURGLASS_DBG || defined ENG_ALL_DBG))
#define APPMGR_HOURGLASS_DBG(params) \
                    APPMANAGER_INFO_HDR; \
                    EngineDebug params
#else
#define APPMGR_HOURGLASS_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined APPMANAGER_FONT_DBG || defined ENG_ALL_DBG))
#define APPMGR_FONT_DBG(params) \
                    APPMANAGER_INFO_HDR; \
                    EngineDebug params
#else
#define APPMGR_FONT_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined APPMANAGER_COMM_DBG || defined ENG_ALL_DBG))
#define APPMGR_COMM_DBG(params) \
                    APPMANAGER_INFO_HDR; \
                    EngineDebug params
#else
#define APPMGR_COMM_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined IFCC_COMM_DBG || defined ENG_ALL_DBG))
#define IFCC_COMM_DBG(params) \
                    IFCC_INFO_HDR; \
                    EngineDebug params
#else
#define IFCC_COMM_DBG(params)
#endif
/********************************************************************************/
#if ( defined _DEBUG && (defined APPMANAGER_UTIL_DBG || defined ENG_ALL_DBG))
#define APPMGR_UTIL_DBG(params) \
                    APPMANAGER_INFO_HDR; \
                    EngineDebug params
#else
#define APPMGR_UTIL_DBG(params)
#endif
/****************************************************************************
****/
#if (defined _DEBUG && (defined ENG_HMC_NWMGR_DBG || defined ENG_ALL_DBG))
#define EPGE_HMC_NWMGR_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_HMC_NWMGR_DBG(params)
#endif
/********************************************************************************/
/********************************************************************************/

/***********************                           GIRGIT MANAGER               *************************/

/********************************************************************************/
/********************************************************************************/
#if ( defined _DEBUG && (defined GIRGITMGR_GIRIGTMANAGER_DBG || defined GiM_ALL_DBG))
#define GiM_GIRGITMANAGER_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_GIRGITMANAGER_DBG(params)
#endif


#if ( defined _DEBUG && (defined GIRGITMGR_UPDATEMANAGER_DBG || defined GiM_ALL_DBG))
#define GiM_UPDATEMANAGER_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_UPDATEMANAGER_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_SKINSCHEDULER_DBG || defined GiM_ALL_DBG))
#define GiM_SKINSCHEDULER_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_SKINSCHEDULER_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_URLRETRIEVER_DBG || defined GiM_ALL_DBG))
#define GiM_URLRETRIEVER_DBG(params) \
                        GIRGITMGR_INFO_HDR; \
                        EngineDebug params
#else
#define GiM_URLRETRIEVER_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_LOADERFACTORY_DBG || defined GiM_ALL_DBG))
#define GiM_LOADERFACTORY_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_LOADERFACTORY_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_SKINLOADER_DBG || defined GiM_ALL_DBG))
#define GiM_SKINLOADER_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_SKINLOADER_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_THEMECATALOGLOADER_DBG || defined GiM_ALL_DBG))
#define GiM_THEMECATALOGLOADER_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_THEMECATALOGLOADER_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_PERSISTENCECONTROLLER_DBG || defined GiM_ALL_DBG))
#define GiM_PERSISTENCECONTROLLER_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_PERSISTENCECONTROLLER_DBG(params)
#endif


#if ( defined _DEBUG && (defined GIRGITMGR_TRIGGERHANDLER_DBG || defined GiM_ALL_DBG))
#define GiM_TRIGGERHANDLER_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_TRIGGERHANDLER_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_EMMTRIGGER_DBG || defined GiM_ALL_DBG))
#define GiM_EMMTRIGGER_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_EMMTRIGGER_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_URLTRIGGER_DBG || defined GiM_ALL_DBG))
#define GiM_URLTRIGGER_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_URLTRIGGER_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_GIRGITPARSER_DBG || defined GiM_ALL_DBG))
#define GiM_GIRGITPARSER_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_GIRGITPARSER_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_GIRGITCONTROL_DBG || defined GiM_ALL_DBG))
#define GiM_GIRGITCONTROL_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_GIRGITCONTROL_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_GIRGITCONFIG_DBG || defined GiM_ALL_DBG))
#define GiM_GIRGITCONFIG_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_GIRGITCONFIG_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_GIRGITRESOURCE_DBG || defined GiM_ALL_DBG))
#define GiM_GIRGITRESOURCE_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_GIRGITRESOURCE_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_UTIL_DBG || defined GiM_ALL_DBG))
#define GiM_UTIL_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_UTIL_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_UNITTEST_DBG || defined GiM_ALL_DBG))
#define GiM_UNITTEST_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_UNITTEST_DBG(params)
#endif

#if ( defined _DEBUG && (defined GIRGITMGR_FILESYSTEM_DBG || defined GiM_ALL_DBG))
#define GiM_FILESYSTEM_DBG(params) \
                    GIRGITMGR_INFO_HDR; \
                    EngineDebug params
#else
#define GiM_FILESYSTEM_DBG(params)
#endif

/********************************************************************************/
/********************************************************************************/

/***********************                RESOURCE POOL               *************************/

/********************************************************************************/
/********************************************************************************/
#if ( defined _DEBUG && (defined RESPOOL_RESOURCEPOOL_DBG || defined RP_ALL_DBG))
#define RP_RESOURCEPOOL_DBG(params) \
                    RESPOOL_INFO_HDR; \
                    EngineDebug params
#else
#define RP_RESOURCEPOOL_DBG(params)
#endif

#if ( defined _DEBUG && (defined RESPOOL_GIRGITRESOURCEPACK_DBG || defined RP_ALL_DBG))
#define RP_GIRGITRESOURCEPACK_DBG(params) \
                    RESPOOL_INFO_HDR; \
                    EngineDebug params
#else
#define RP_GIRGITRESOURCEPACK_DBG(params)
#endif

#if ( defined _DEBUG && (defined RESPOOL_GIRGITRESOURCE_DBG || defined RP_ALL_DBG))
#define RP_GIRGITRESOURCE_DBG(params) \
                    RESPOOL_INFO_HDR; \
                    EngineDebug params
#else
#define RP_GIRGITRESOURCE_DBG(params)
#endif


#if ( defined _DEBUG && (defined RESPOOL_NATRESOURCEPOOL_DBG || defined RP_ALL_DBG))
#define RP_NATRESOURCEPOOL_DBG(params) \
                    RESPOOL_INFO_HDR; \
                    EngineDebug params
#else
#define RP_NATRESOURCEPOOL_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_NFX_DBG || defined ENG_ALL_DBG))
    #define EPGE_NFX_DBG(params)   \
                APPENG_NFX_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NFX_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_PREINTOTTAPP_DBG || defined ENG_ALL_DBG))
    #define EPGE_PREINTOTTAPP_DBG(params)       \
               APPENG_PREINTOTTAPP_INFO_HDR;    \
               EngineDebug params
#else
#define EPGE_PREINTOTTAPP_DBG(params)
#endif

/**********************PREDICTION ********************************/
#if ( defined _DEBUG && (defined ENG_PREDICTION_DBG || defined ENG_ALL_DBG))
    #define EPGE_PREDICTION_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PREDICTION_DBG(params)
#endif

#if ( defined _DEBUG && (defined EPGE_NAT_DCSS_REPRG_DBG || defined ENG_ALL_DBG))
    #define EPGE_NAT_DCSS_REPRG_DBG(params)   \
               APPENG_DCSSPRGM_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NAT_DCSS_REPRG_DBG(params)
#endif   