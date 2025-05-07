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
#define HEP_CLIENT_MEM_USAGE (32)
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

#ifdef ENABLE_MHSI_SUPPORT
/*
 * Adding binxml memory by default only for MHSi as no body else is using.
 * This needs to fixed appropriately by exposing a binxml feature switch.
 */
#define BINXML_CMI_MEM_SIZE       (100)
#if !defined(MHSI_CMI_MEM_SIZE)
/* MHSI uses 164k for search result pool and 8k for MHSI stack and 16k for search
 * stack: So, on total taking 200k adding little buffer for future
 */
#define MHSI_CMI_MEM_SIZE  (200)
#endif
#else
#undef MHSI_CMI_MEM_SIZE
#define MHSI_CMI_MEM_SIZE  (0)
#define BINXML_CMI_MEM_SIZE  (0)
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

#if (defined (ENABLE_GSA_SUPPORT) && defined (ENABLE_CMDC_SUPPORT))
    /* Made Project Configurable, if not defined, use default 50Kb*/
    #ifndef GSA_CMDC_PLUGIN_MEM_USAGE
        #define GSA_CMDC_PLUGIN_MEM_USAGE   (50)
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

/*CQ1256712: MRDVR WP1.5, STB acting as Control Point (Values to be optimized)*/
#if (defined(ENABLE_MEDIA_EXTENDER) || defined(ENABLE_MR_DVR_CLIENT) || defined(ENABLE_MR_DVR_SERVER))
/*This is calculated from the pool size values defined in ssm upnp config file as
SSM UPNP XML pool size 1638400 + SSM_UPNP_DOWNLOAD_POOL size as 1228800 + SSM_UPNP_POOL as
131072 + overhead that SSM UPNP adds while requesting for the partition*/
#define SSM_UPNP_MEM_SIZE    (3197)
#else
#if (defined(ENABLE_REMOTE_UI_SERVICE) || defined(ENABLE_UPNP_MEDIARENDERER) || defined(ENABLE_UPNP_MEDIASERVER))
/* CQ 1728023-[CD] Reserving memory overhead used by SSM_UPNP component, SSM_UPNP BL: F63.1.REL used*/
#define SSM_UPNP_POOL_OVERHEAD     (156)

#define SSM_UPNP_MEM_SIZE    (300 + SSM_UPNP_POOL_OVERHEAD)
#else
#define SSM_UPNP_MEM_SIZE    (0)
#endif
#endif

#if (defined(ENABLE_REMOTE_UI_SERVICE) || defined(ENABLE_UPNP_MEDIARENDERER) || defined(ENABLE_UPNP_MEDIASERVER) || defined(ENABLE_MR_DVR_CLIENT) || defined(ENABLE_MEDIA_EXTENDER))
#define UPNP_CMC_MEM_SIZE    (1664)
#else
#define UPNP_CMC_MEM_SIZE    (0)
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

#ifdef ENABLE_REMOTE_UI_SERVICE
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

/*UMS_POOL :- 262144 Bytes  = 256K - Used for all UMS internal memory allocations including both CDS and SRS response XML .
UMS_SYS_POOL :- 262144 Bytes = 256K - Used for all SYSTEMUTIL_XML related allocations.
UMS_CDS_UD_POOL :- (Actual size defined in cfg  is 200K ) - Since we are not supporting X_NDS_GetUpdatedata() currently this can be defined to say a minimum of 1KBytes . Has to
           be increased when we support it.

So totally it comes upto 1049600Bytes  = 513K
*/

/* CQ 1495034 - Memory optimization done for Companion Device feature*/
#ifdef ENABLE_UPNP_MEDIASERVER
#define UMS_POOL_SIZE           (256)
#define UMS_SYS_POOL_SIZE       (256)

/* ULive01725819:Increase the UMS_CDS_UD_POOL_SIZE to support X_NDS_GetUpdate */
#define UMS_CDS_UD_POOL_SIZE    (150)

#define CD_UMS_MEM_SIZE     (UMS_POOL_SIZE + UMS_SYS_POOL_SIZE + UMS_CDS_UD_POOL_SIZE)
#else
#define CD_UMS_MEM_SIZE     (0)
#endif

/* Max Total Memory size needed to support libcurl */
#ifdef ENABLE_HTTP_CURL_SUPPORT
#define HTTP_CURL_MEM_USAGE     (232) /* 232 K */
#else
#define HTTP_CURL_MEM_USAGE     (0)
#endif

#ifdef ENABLE_MULTI_PROCESS_SUPPORT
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

/* The below memory pool is created for GSA DVR PLUGIN Local */
#if (defined (ENABLE_GSA_SUPPORT) && defined (ENABLE_PCDB_SUPPORT))
#ifndef GSA_DVR_PLUGIN_POOL_SIZE /* This allows project to define if there is any problem */
#define GSA_DVR_PLUGIN_POOL_SIZE (20)
#endif /* !GSA_DVR_PLUGIN_POOL_SIZE */
#else
#define GSA_DVR_PLUGIN_POOL_SIZE (0)
#endif /* (defined (ENABLE_GSA_SUPPORT) && defined (ENABLE_PCDB_SUPPORT)) */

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

#define CMCF_MEMORY_POOL_SIZE ((CMCF_MIN_POOL_SIZE + MHC_CMI_MEM_SIZE + MHSI_CMI_MEM_SIZE + BINXML_CMI_MEM_SIZE + MDM_RMD_MEM_USAGE + \
                                GSA_CMDC_PLUGIN_MEM_USAGE + CMDC_CLIENT_MEM_USAGE + CMCF_SYSTEM_ITC_MEM_USED + MDM_THUMBNAIL_MEM_USAGE +  \
                                CMCF_SYSTEMSTRING_MEM_SIZE + CMCF_SYSTEMALARM_MEM_SIZE + CMCF_SYSTEMLOCATOR_MEM_SIZE + SSM_UPNP_MEM_SIZE + \
                                UPNP_CMC_MEM_SIZE + NAVIGATOR_XML_MEM_SIZE + NAVIGATOR_PLUGIN_MEM_SIZE + CD_RUM_MEM_SIZE + \
                                CD_VNC_MEM_SIZE + CD_UMR_MEM_SIZE + CD_UMS_MEM_SIZE + HTTP_CURL_MEM_USAGE + MEMORY_IPC_FW + \
                                MDM_CHANNELLOGO_MEM_USAGE + DUPM_MEM_POOL_SIZE + PANORAMA_AGENT_MEM_USAGE + METADATA_AGGR_MEM_POOL_SIZE + \
                                HTTP_SERVER_POOL_SIZE + GSA_DVR_PLUGIN_POOL_SIZE + VWS_PROXY_MEM_SIZE + PPM_MEM_POOL_SIZE + \
                                METADATA_SERVICES_PPSC_MEM_POOL_SIZE + HEP_CLIENT_MEM_USAGE) * 1024)

/** \}
   */
#endif    /* _CMCF_MEMMAN_INTERNALH_ */

