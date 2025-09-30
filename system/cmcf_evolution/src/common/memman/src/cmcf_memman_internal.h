/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MEMMAN
*  Task/Module Name    : CMCF
*  File Name           : cmcf_memman_internal.h
*  Author              : Sairam G
*  Originated          : 20/03/2013
*
*  Description         : Memman internal defines for all CMC & CMCF.
*
******************************************************************************/

#ifndef _CMCF_MEMMAN_INTERNALH_
#define _CMCF_MEMMAN_INTERNALH_

/** \addtogroup cmcf_memman_internal
  * \{
  */

/*
 * A minimum of 8 bytes is needed for each pool. So, 1kB serves atleast 128 pools
 * Adding Max 1KB
 */
#define CMCF_MIN_POOL_SIZE (1)

/*
 * A minimum of 32 kBytes is needed for HEPC feature.
 */
#if defined (ENABLE_HE_PURCHASE_SUPPORT)
#if !defined(HEP_CLIENT_MEM_USAGE)
#define HEP_CLIENT_MEM_USAGE (32)
#endif
#else
#define HEP_CLIENT_MEM_USAGE (0)
#endif

#ifdef ENABLE_MHC_SUPPORT
#if !defined(MHC_CMI_MEM_SIZE)
/* We don't expect big RAM object files, so we can have 100 K in CMI,
 * if project needs big or small size thay can define
 */
#define MHC_CMI_MEM_SIZE  (100)
#endif
#else
#undef MHC_CMI_MEM_SIZE
#define MHC_CMI_MEM_SIZE  (0)
#endif

#if (defined (ENABLE_MHSI_SUPPORT) && !defined (ENABLE_IBSI_SUPPORT))
/*
 * Adding binxml memory by default only for MHSi as no body else is using.
 * This needs to fixed appropriately by exposing a binxml feature switch.
 */
#define BINXML_CMI_MEM_SIZE       (100)
#else
#define BINXML_CMI_MEM_SIZE     (0)
#endif

#ifdef ENABLE_MHSI_SUPPORT
#if !defined(MHSI_CMI_MEM_SIZE)
/* MHSI uses 164k for search result pool and 8k for MHSI stack and 16k for search
 * stack: So, on total taking 200k adding little buffer for future
 */
#define MHSI_CMI_MEM_SIZE  (200)
#endif
#else
#undef MHSI_CMI_MEM_SIZE
#define MHSI_CMI_MEM_SIZE  (0)
#endif

#ifdef REMOTE_PANORAMA
    /* Made Project Configurable, if not defined, use default 20Kb*/
    #ifndef PANORAMA_AGENT_MEM_USAGE
    #define PANORAMA_AGENT_MEM_USAGE  (512)
    #endif
#else
	#define PANORAMA_AGENT_MEM_USAGE   (0)
#endif


#ifdef ENABLE_RMD_SUPPORT
    /* Made Project Configurable, if not defined, use default 512Kb*/
    #ifndef MDM_RMD_MEM_USAGE
        #define MDM_RMD_MEM_USAGE   (20)
    #endif
#else
    #define MDM_RMD_MEM_USAGE       (0)
#endif

#ifdef ENABLE_MDM_THUMBNAIL_SUPPORT
/*  present configuration for sushibar 21 images of 50kb max
 * [7 previous page + 7 present page + 7 next page ] =
 * [21 *50kb = 1050kb] + 20kb internal MDM thumbnail memory = 1070kb in total */
    #ifndef MDM_THUMBNAIL_MEM_USAGE
        #define MDM_THUMBNAIL_MEM_USAGE  (1070)
    #endif
#else
    #define MDM_THUMBNAIL_MEM_USAGE  (0)
#endif

#ifdef ENABLE_MDM_CHANNELLOGO_SUPPORT
/*  present configuration for epg grid 15 images of 50kb max
 * [5 previous page + 5 present page + 5 next page ] =
 * [15 *50kb = 750kb] + 20kb internal MDM channel logo memory = 770kb in total
 */
    #ifndef MDM_CHANNELLOGO_MEM_USAGE
        #define MDM_CHANNELLOGO_MEM_USAGE  (770)
    #endif
#else
    #define MDM_CHANNELLOGO_MEM_USAGE  (0)
#endif

#if (defined (ENABLE_GSA_SUPPORT) && (defined (ENABLE_CMDC_SUPPORT) ||defined (ENABLE_GSA_PURCHASE_HISTORY_SUPPORT)))
    /* Added for purchase history via GSA. Made Project Configurable, if not defined, use default 50Kb*/
    #ifdef ENABLE_GSA_PURCHASE_HISTORY_SUPPORT
    #ifndef GSA_HEPC_PLUGIN_MEM_USAGE
        #define GSA_HEPC_PLUGIN_MEM_USAGE   (50)
    #endif
    #else
        #define GSA_HEPC_PLUGIN_MEM_USAGE   (0)
    #endif

    /* Made Project Configurable, if not defined, use default 50Kb*/
    #ifndef GSA_CMDC_PLUGIN_MEM_USAGE
        #define GSA_CMDC_PLUGIN_MEM_USAGE   (50 + GSA_HEPC_PLUGIN_MEM_USAGE)
    #endif
#else
    #define GSA_CMDC_PLUGIN_MEM_USAGE       (0)
#endif

#ifdef ENABLE_CMDC_SUPPORT
    /* Made Project Configurable, if not defined, use default 512Kb*/
    #ifndef CMDC_CLIENT_MEM_USAGE
        #define CMDC_CLIENT_MEM_USAGE   (512)
    #endif
#else
    #define CMDC_CLIENT_MEM_USAGE       (0)
#endif

#ifndef CDI
#ifdef ENABLE_CMCF_SYSTEM_ITC_SUPPORT
/*
 * CQ1254118 - ITV/Games main portal(Live) is crashing on loading screen and exiting to FSV
 */
/*
 * CMCF_ITC_MAX_NUM_OF_QUEUES is defined in default as 6 in CMCF System ITC.
 * So, if number of queues are not defined use 6 by default.
 * And for each queue 52.37kB (~60k) is needed, which is calculated from CMCF
 * code and has been kept here
 */
#define CMCF_ITC_SIZE_OF_QUEUE 60
#ifndef CMCF_ITC_MAX_NUM_OF_QUEUES
    #define CMCF_ITC_MAX_NUM_OF_QUEUES 6
#endif
    #define CMCF_SYSTEM_ITC_MEM_USED (CMCF_ITC_MAX_NUM_OF_QUEUES * CMCF_ITC_SIZE_OF_QUEUE)

#else
    #define CMCF_SYSTEM_ITC_MEM_USED (0)
#endif
#else
    #define CMCF_SYSTEM_ITC_MEM_USED (0)
#endif

/* Max Total Memory size needed to support all modules needing SYSTEM STRING */
#ifdef ENABLE_CMCF_SYSTEM_STRING_SUPPORT
    /* Made Project Configurable, if not defined, use default 66Kb*/
    #ifndef CMCF_SYSTEMSTRING_MEM_SIZE
        #define CMCF_SYSTEMSTRING_MEM_SIZE  (66)
    #endif
#else
    #define CMCF_SYSTEMSTRING_MEM_SIZE      (0)
#endif

/* CQ:01264444, Max Total Memory size needed to support all modules needing SYSTEM ALARM */
/* Memory is almost 10KB, This is taken from the systemalarm_private.h */
#ifdef ENABLE_CMCF_SYSTEM_ALARM_SUPPORT
    #define CMCF_SYSTEMALARM_MEM_SIZE  (10)
#else
/*CQ1256712: MRDVR WP1.5, STB acting as Control Point (considering overhead at UPNP CMC Stack)*/
#if (defined(ENABLE_MEDIA_EXTENDER) || defined(ENABLE_MR_DVR_CLIENT))
    #define CMCF_SYSTEMALARM_MEM_SIZE  (20)
#else
    #define CMCF_SYSTEMALARM_MEM_SIZE  (0)
#endif
#endif

/* Max Total Memory size needed to support all modules needing SYSTEM LOCATOR */
#ifdef ENABLE_CMCF_SYSTEM_LOCATOR_SUPPORT
    /* Made Project Configurable, if not defined, use default 32Kb*/
    #ifndef CMCF_SYSTEMLOCATOR_MEM_SIZE
        #define CMCF_SYSTEMLOCATOR_MEM_SIZE (32)
    #endif
#else
    #define CMCF_SYSTEMLOCATOR_MEM_SIZE     (0)
#endif

#ifndef SSM_UPNP_MEM_SIZE
/*CQ1256712: MRDVR WP1.5, STB acting as Control Point (Values to be optimized)*/
#if (defined(ENABLE_MEDIA_EXTENDER) || defined(ENABLE_MR_DVR_CLIENT) || defined(ENABLE_MR_DVR_SERVER) || defined(ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_MEDIA_GATEWAY))
/*This is calculated from the pool size values defined in ssm upnp config file as
SSM UPNP XML pool size 1638400 + SSM_UPNP_DOWNLOAD_POOL size as 1228800 + SSM_UPNP_POOL as
131072 + overhead that SSM UPNP adds while requesting for the partition*/
#define SSM_UPNP_MEM_SIZE    (3197)
#else
#if (defined(ENABLE_REMOTE_UI_SERVICE) || defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_UPNP_MEDIARENDERER) || defined(ENABLE_UPNP_MEDIASERVER) || defined(ENABLE_DIAL_SERVER))
/* CQ 1728023-[CD] Reserving memory overhead used by SSM_UPNP component, SSM_UPNP BL: F63.1.REL used*/
#define SSM_UPNP_POOL_OVERHEAD     (156)

#define SSM_UPNP_MEM_SIZE    (300 + SSM_UPNP_POOL_OVERHEAD)
#else
#define SSM_UPNP_MEM_SIZE    (0)
#endif
#endif
#endif

#ifndef UPNP_CMC_MEM_SIZE
#if (defined(ENABLE_REMOTE_UI_SERVICE) || defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_UPNP_MEDIARENDERER) || defined(ENABLE_UPNP_MEDIASERVER) || defined(ENABLE_MR_DVR_CLIENT) || defined(ENABLE_MEDIA_EXTENDER) || defined(ENABLE_DIAL_SERVER))
#define UPNP_CMC_MEM_SIZE    (1664)
#else
#define UPNP_CMC_MEM_SIZE    (0)
#endif
#endif

/*CQ1256712: MRDVR WP1.5, STB acting as Control Point (Values to be optimized)*/
#if (defined(ENABLE_MEDIA_EXTENDER) || defined(ENABLE_MR_DVR_CLIENT) || defined(ENABLE_MR_DVR_CLIENT_PH2) || defined(ENABLE_MEDIA_GATEWAY_CLIENT))
/*CQ01485220: [IN] DBS MRDVR Phase1.5 - Enable 8 MRDVR and 4 Mediashare servers - Core Changes*/
#define NAVIGATOR_XML_MEM_SIZE          (256)
#else
#define NAVIGATOR_XML_MEM_SIZE          (0)
#endif


#if ((defined(ENABLE_MEDIA_EXTENDER) || defined(ENABLE_MR_DVR_CLIENT) || defined(ENABLE_MR_DVR_CLIENT_PH2)) && defined(ENABLE_GSA_SUPPORT))
#define NAVIGATOR_PLUGIN_MEM_SIZE    (1024)
#else
#define NAVIGATOR_PLUGIN_MEM_SIZE  (0)
#endif

#if (defined(ENABLE_REMOTE_UI_SERVICE) || defined(ENABLE_VWS_SUPPORT))
/* CQ1125427: CLONE of 983184: Companion Devices - Work Package1 development changes */
#define CD_RUM_MEM_SIZE         (20)
#define CD_VNC_MEM_SIZE         (20) /* CQ 01506440 : VNC memory size is increased as the VNC
                                                    POOL size increased */
#else
#define CD_RUM_MEM_SIZE    (0)
#define CD_VNC_MEM_SIZE    (0)
#endif

#ifdef ENABLE_UPNP_MEDIARENDERER
#define CD_UMR_MEM_SIZE         (20)
#else
#define CD_UMR_MEM_SIZE         (0)
#endif

/*
UMS_POOL :- Used for all UMS internal memory allocations including both CDS and SRS response XML .
UMS_SYS_POOL :- Used for all SYSTEMUTIL_XML related allocations.
UMS_CDS_UD_POOL :- Used for supporting X_NDS_GetUpdatedata() action
*/

/* CQ 1495034 - Memory optimization done for Companion Device feature*/
/* ULive02062227 - UMS config change to support 30 items in CDS response.*/
#ifdef ENABLE_UPNP_MEDIASERVER
#ifdef UMS_PRJ_UMS_POOL_SIZE
#define UMS_POOL_SIZE           (UMS_PRJ_UMS_POOL_SIZE)
#else
#define UMS_POOL_SIZE           (256)
#endif /* UMS_PRJ_UMS_POOL_SIZE */
#define UMS_SYS_POOL_SIZE       (256)

/* ULive01725819:Increase the UMS_CDS_UD_POOL_SIZE to support X_NDS_GetUpdate */
#define UMS_CDS_UD_POOL_SIZE    (150)

#define CD_UMS_MEM_SIZE     (UMS_POOL_SIZE + UMS_SYS_POOL_SIZE + UMS_CDS_UD_POOL_SIZE)
#else
#define CD_UMS_MEM_SIZE     (0)
#endif

/* Max Total Memory size needed to support libcurl */
#ifdef ENABLE_HTTP_CURL_SUPPORT
/* Made Project Configurable, if not defined, use default 232Kb*/
#ifndef HTTP_CURL_MEM_USAGE
#define HTTP_CURL_MEM_USAGE     (232)
#endif
#else
#define HTTP_CURL_MEM_USAGE     (0)
#endif

/* Max Total Memory size needed to support libcurl */
#ifdef ENABLE_HTTP_CURL_SUPPORT
/* Made Project Configurable, if not defined, use default 0Kb*/
#ifndef HTTP_CURL_ASYNC_MEM_USAGE
#define HTTP_CURL_ASYNC_MEM_USAGE     (0)
#endif
#else
#define HTTP_CURL_ASYNC_MEM_USAGE     (0)
#endif


#if ((defined ENABLE_MULTI_PROCESS_FRAMEWORK) || defined(ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT))
#ifndef MEMORY_IPC_FW /* This allows project to define if there is any problem */
#define MEMORY_IPC_FW (1024)
#endif
#else
#define MEMORY_IPC_FW (0)
#endif

#if (defined(ENABLE_DUPMC) || defined(ENABLE_DUPM_CMDC_AGENT))
/* Made Project Configurable, if not defined, use default 50Kb*/
#ifndef DUPM_MEM_POOL_SIZE
    #define DUPM_MEM_POOL_SIZE     (50)
#endif
#else
    #define DUPM_MEM_POOL_SIZE     (0)
#endif

#ifdef ENABLE_ABR_SESSION_MANAGEMENT
/* Made Project Configurable, if not defined, use default 50Kb*/
#ifndef PRMC_MEM_POOL_SIZE
    #define PRMC_MEM_POOL_SIZE     (50)
#endif
#else
    #define PRMC_MEM_POOL_SIZE     (0)
#endif

#ifdef ENABLE_MULTIDRM_SUPPORT
/* Made Project Configurable, if not defined, use default 50Kb*/
#ifndef PRV_MEM_POOL_SIZE
    #define PRV_MEM_POOL_SIZE (50)
#endif
#else
#define PRV_MEM_POOL_SIZE     (0)
#endif



/*DSAM Pool Size */
#ifdef ENABLE_DSAM_SUPPORT
#define DSAM_POOL_SIZE (8)
#else
#define DSAM_POOL_SIZE (0)
#endif /* ENABLE_DSAM_SUPPORT */

#ifdef ENABLE_METADATA_AGGREGATOR
#define METADATA_AGGR_AGENT_POOL_SIZE   (200)
#define METADATA_AGGR_DB_MAN_POOL_SIZE  (1024)
#define METADATA_AGGR_MEM_POOL_SIZE     (METADATA_AGGR_AGENT_POOL_SIZE + METADATA_AGGR_DB_MAN_POOL_SIZE)
#else
#define METADATA_AGGR_MEM_POOL_SIZE     (0)
#endif /* ENABLE_METADATA_AGGREGATOR */

#ifdef ENABLE_HTTP_SERVER
#ifndef HTTP_SERVER_POOL_SIZE
#define HTTP_SERVER_POOL_SIZE           (90) /*90KB*/
#endif
#else
#define HTTP_SERVER_POOL_SIZE               (0)
#endif /* ENABLE_HTTP_SERVER */

#ifdef ENABLE_HTTP_SERVER_AGENT
#ifndef HTTP_SERVER_AGENT_POOL_SIZE
#define HTTP_SERVER_AGENT_POOL_SIZE           (48) /*48KB*/
#endif
#else
#define HTTP_SERVER_AGENT_POOL_SIZE           (0)
#endif /* ENABLE_HTTP_SERVER */


/* The below memory pool is created for GSA DVR PLUGIN Local */
#if (defined (ENABLE_GSA_SUPPORT) && defined (ENABLE_PCDB_SUPPORT))
#ifndef GSA_DVR_PLUGIN_POOL_SIZE /* This allows project to define if there is any problem */
#define GSA_DVR_PLUGIN_POOL_SIZE (20)
#endif /* !GSA_DVR_PLUGIN_POOL_SIZE */
#else
#define GSA_DVR_PLUGIN_POOL_SIZE (0)
#endif /* (defined (ENABLE_GSA_SUPPORT) && defined (ENABLE_PCDB_SUPPORT)) */

#ifdef ENABLE_LOCALSI_PLUGIN
#ifndef GSA_LOCALSI_PLUGIN_POOL_SIZE
#define GSA_LOCALSI_PLUGIN_POOL_SIZE (20)
#endif
#else
#define GSA_LOCALSI_PLUGIN_POOL_SIZE (0)
#endif

#ifdef ENABLE_VWS_SUPPORT
    #ifndef VWS_PROXY_MEM_SIZE
        #define VWS_PROXY_MEM_SIZE (1024)
    #endif
#else
    #define VWS_PROXY_MEM_SIZE (0)
#endif /* ENABLE_VWS_SUPPORT */

/* PPM needs 32 KB default memory pool for managing task stack,
   storing request related info. */
#ifdef ENABLE_UNIFIED_PLANNER_SUPPORT
    #ifndef PPM_MEM_POOL_SIZE
        #define PPM_MEM_POOL_SIZE (32)
    #endif /* !PPM_MEM_POOL_SIZE */
#else
    #define PPM_MEM_POOL_SIZE (0)
#endif /* ENABLE_UNIFIED_PLANNER_SUPPORT */

/* PPSC needs 32 KB default memory pool for managing task stack,
   storing request info and processing response info. */
#ifdef ENABLE_NPVR_SUPPORT
    #ifndef METADATA_SERVICES_PPSC_MEM_POOL_SIZE
        #define METADATA_SERVICES_PPSC_MEM_POOL_SIZE (32)
    #endif /* !METADATA_SERVICES_PPSC_MEM_POOL_SIZE */
#else
    #define METADATA_SERVICES_PPSC_MEM_POOL_SIZE (0)
#endif /* ENABLE_NPVR_SUPPORT */


#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    #ifndef HNSM_CLIENT_MEM_POOL_SIZE
	#define HNSM_MEM_POOL_SIZE			(250000)
	#else
	#define HNSM_MEM_POOL_SIZE			HNSM_CLIENT_MEM_POOL_SIZE
    #endif /* !METADATA_SERVICES_PPSC_MEM_POOL_SIZE */
#else
#ifdef ENABLE_MEDIA_GATEWAY
	#ifndef HNSM_SERVER_MEM_POOL_SIZE
	#define HNSM_MEM_POOL_SIZE			(2500)
	#else
	#define HNSM_MEM_POOL_SIZE			HNSM_SERVER_MEM_POOL_SIZE
	#endif
#else
#define HNSM_MEM_POOL_SIZE			(0)
#endif
#endif

#ifdef ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT
#ifndef SSM_SERVER_POOL_SIZE
#define SSM_SERVER_POOL_SIZE        (64)
#endif

#ifndef SSM_CLIENT_POOL_SIZE
#define SSM_CLIENT_POOL_SIZE        (128)
#endif

#define SSM_POOL_SIZE               (SSM_SERVER_POOL_SIZE + SSM_CLIENT_POOL_SIZE)

#ifndef NCM_SERVER_POOL_SIZE
#define NCM_SERVER_POOL_SIZE        (1024)
#endif

#ifndef NCM_UTIL_POOL_SIZE
#define NCM_UTIL_POOL_SIZE          (10)
#endif

#ifndef NCM_SERVER_THREAD_POOL_SIZE
#define NCM_SERVER_THREAD_POOL_SIZE  (32)
#endif

#ifndef NCM_CLIENT_POOL_SIZE
#define NCM_CLIENT_POOL_SIZE         (14)
#endif

#define NCM_POOL_SIZE                (NCM_SERVER_POOL_SIZE + NCM_UTIL_POOL_SIZE + \
                                      NCM_SERVER_THREAD_POOL_SIZE + NCM_CLIENT_POOL_SIZE)

#ifndef DHCP_POOL_SIZE
#define DHCP_POOL_SIZE               (244)
#endif

#else  /* ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT */

#define SSM_POOL_SIZE                (0)
#define NCM_POOL_SIZE                (0)
#define DHCP_POOL_SIZE               (0)
#endif /* ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT */

#ifdef ENABLE_RCE_SUPPORT
#define CEBH_MEM_USAGE_IN_KB     (200)
#else
#define CEBH_MEM_USAGE_IN_KB     (0)
#endif

/* System time pool */
#ifndef CMCF_SYSTEMTIME_POOL_SIZE
#define CMCF_SYSTEMTIME_POOL_SIZE        (32)
#endif /* CMCF_SYSTEMTIME_POOL_SIZE */

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
    #ifndef NOTIFICATION_SERVICE_MEM_SIZE
        #define NOTIFICATION_SERVICE_MEM_SIZE   (100)
    #endif
    #ifndef RNC_SERVER_MEM_SIZE
        #define RNC_SERVER_MEM_SIZE             (224)
    #endif /* RNC_SERVER_MEM_SIZE */
    #ifndef RNC_CLIENT_MEM_SIZE
        #define RNC_CLIENT_MEM_SIZE             (24)
    #endif /* RNC_CLIENT_MEM_SIZE */
#else
    #define NOTIFICATION_SERVICE_MEM_SIZE (0)

    #define RNC_SERVER_MEM_SIZE           (0)
    #define RNC_CLIENT_MEM_SIZE           (0)
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */


#ifdef DP_MEM_POOL_SIZE
    #define DATAPROVIDER_MEM_POOL_SIZE   (DP_MEM_POOL_SIZE)
#else
    #define DATAPROVIDER_MEM_POOL_SIZE   (0)
#endif /* DP_MEM_POOL_SIZE */

#define NS_MEM_SIZE   (NOTIFICATION_SERVICE_MEM_SIZE+RNC_SERVER_MEM_SIZE+RNC_CLIENT_MEM_SIZE)

#ifdef ENABLE_DIAL_SERVER
    #define DIAL_SERVER_MEM_POOL_SIZE        (100)
#else
    #define DIAL_SERVER_MEM_POOL_SIZE        (0)
#endif

#ifdef WATERMARK_MEM_POOL_SIZE
    #define WATERMARK_POOL_SIZE   (WATERMARK_MEM_POOL_SIZE)
#else
    #define WATERMARK_POOL_SIZE   (0)
#endif /* WATERMARK_MEM_POOL_SIZE */

#ifdef ENABLE_VOICE_RECOGNITION
/* Made Project Configurable, if not defined, use default 20KB */
#ifndef NUANCE_MEM_POOL_SIZE
    #define NUANCE_MEM_POOL_SIZE     (20)
#endif
#else
    #define NUANCE_MEM_POOL_SIZE     (0)
#endif

#ifdef ENABLE_VOICE_COMMAND
#ifndef VCPWSC_MEM_POOL_SIZE
    #define VCPWSC_MEM_POOL_SIZE (12)
#endif
#else /* !ENABLE_VOICE_COMMAND */
    #define VCPWSC_MEM_POOL_SIZE (0)
#endif /* ENABLE_VOICE_RECOGNITION */

#ifdef ENABLE_CLOUD_SYNC
#define CLOUD_SYNC_MEM_POOL_SIZE (512)
#else
#define CLOUD_SYNC_MEM_POOL_SIZE (0)
#endif

/*Dynamic Ad Memory Pool Details in KB*/
#ifdef FEATURE_DAI_SDK
    #ifndef DAI_MPL_SI_MEM_MEMORY_POOLS
    #define DAI_MPL_SI_MEM_MEMORY_POOLS (40)
    #endif

/* DAI-serv-ctx-mpl needs 2MB memory pool for scd from live remux */
#ifdef FEATURE_SCD_FROM_LIVE_REMUX
    #define DAI_SERV_CTX_MPL_SCD_FROM_LIVE_REMUX_POOL (2 * 1024) /* in KB */
#else
    #define DAI_SERV_CTX_MPL_SCD_FROM_LIVE_REMUX_POOL 0
#endif /* FEATURE_SCD_FROM_LIVE_REMUX */

    #define LINEAR_DAI_MEM_POOL_SIZE (DAI_MPL_SI_MEM_MEMORY_POOLS + DAI_SERV_CTX_MPL_SCD_FROM_LIVE_REMUX_POOL)
#else
    /*Memory size will be 0 for Non LINEAR DAI builds*/
    #define LINEAR_DAI_MEM_POOL_SIZE (0)
#endif /*FEATURE_DAI_SDK*/

/* Max Total Memory size needed to support EMS */
#ifdef FEATURE_EMS_TEST_FRAME_WORK
/* EMS Memory Pool size 350KB*/
    #define EMS_MEM_POOL_SIZE (350)
#else
/*EMS Memory Pool size will be 0 for EMS not enabled builds*/
    #define EMS_MEM_POOL_SIZE (0)
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#ifndef CMCF_MEMORY_POOL_SIZE
#define CMCF_MEMORY_POOL_SIZE ((CMCF_MIN_POOL_SIZE + MHC_CMI_MEM_SIZE + MHSI_CMI_MEM_SIZE + BINXML_CMI_MEM_SIZE + MDM_RMD_MEM_USAGE + \
                                GSA_CMDC_PLUGIN_MEM_USAGE + CMDC_CLIENT_MEM_USAGE + CMCF_SYSTEM_ITC_MEM_USED + MDM_THUMBNAIL_MEM_USAGE +  \
                                CMCF_SYSTEMSTRING_MEM_SIZE + CMCF_SYSTEMALARM_MEM_SIZE + CMCF_SYSTEMLOCATOR_MEM_SIZE + SSM_UPNP_MEM_SIZE + \
                                UPNP_CMC_MEM_SIZE + NAVIGATOR_XML_MEM_SIZE + NAVIGATOR_PLUGIN_MEM_SIZE + CD_RUM_MEM_SIZE + \
                                CD_VNC_MEM_SIZE + CD_UMR_MEM_SIZE + CD_UMS_MEM_SIZE + HTTP_CURL_MEM_USAGE + HTTP_CURL_ASYNC_MEM_USAGE + MEMORY_IPC_FW + \
                                MDM_CHANNELLOGO_MEM_USAGE + DUPM_MEM_POOL_SIZE + PRMC_MEM_POOL_SIZE+PRV_MEM_POOL_SIZE + PANORAMA_AGENT_MEM_USAGE + METADATA_AGGR_MEM_POOL_SIZE + \
                                HTTP_SERVER_POOL_SIZE + GSA_DVR_PLUGIN_POOL_SIZE + VWS_PROXY_MEM_SIZE + PPM_MEM_POOL_SIZE + \
                                METADATA_SERVICES_PPSC_MEM_POOL_SIZE + HEP_CLIENT_MEM_USAGE + SSM_POOL_SIZE + NCM_POOL_SIZE + \
                                DHCP_POOL_SIZE + CEBH_MEM_USAGE_IN_KB + GSA_LOCALSI_PLUGIN_POOL_SIZE + DSAM_POOL_SIZE + \
                                CMCF_SYSTEMTIME_POOL_SIZE + NS_MEM_SIZE + HTTP_SERVER_AGENT_POOL_SIZE + DATAPROVIDER_MEM_POOL_SIZE + DIAL_SERVER_MEM_POOL_SIZE + \
                                WATERMARK_POOL_SIZE + NUANCE_MEM_POOL_SIZE + HNSM_MEM_POOL_SIZE + VCPWSC_MEM_POOL_SIZE + CLOUD_SYNC_MEM_POOL_SIZE + \
                                LINEAR_DAI_MEM_POOL_SIZE + EMS_MEM_POOL_SIZE) * 1024)
#endif
/** \}
   */
#endif    /* _CMCF_MEMMAN_INTERNALH_ */

