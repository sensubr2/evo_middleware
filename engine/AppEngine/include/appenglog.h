/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 *******************************************************************************
 *
 *  Project Name         : AppEngine
 *  Task/Module Name     : Engine Debug Macros
 *  File Name            : appenglog.h
 *  Author               : Devendhiran Subbaiah
 *  Originated           : Apr 08 2013
 *
 *  Description          : Interface to define macros for appengine logging.
 *
 ******************************************************************************/

#ifndef _APPENGLOG_H_
#define _APPENGLOG_H_

/***************************Includes*******************************************/
#include "applog.h"

/****************************Macros********************************************/
#if (defined _DEBUG && (defined EPGE_CLOUDSYNC_DBG || defined ENG_ALL_DBG))
#define EPGE_CLOUDSYNC_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_CLOUDSYNC_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_DEVICEACTIVATION_DBG || defined ENG_ALL_DBG))
#define EPGE_DEVICEACTIVATION_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_DEVICEACTIVATION_DBG(params)
#endif


#if (defined _DEBUG && (defined ENG_NATUPM_DBG || defined ENG_ALL_DBG))
#define EPGE_NATUPM_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATUPM_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_UPM_DBG || defined ENG_ALL_DBG))
#define EPGE_UPM_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_UPM_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_SWITCHBACK_DBG || defined ENG_ALL_DBG))
#define EPGE_SWITCHBACK_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SWITCHBACK_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_TPSVCACQ_DBG || defined ENG_ALL_DBG))
#define EPGE_TPSVCACQ_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_TPSVCACQ_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_SECTION_FILTER_DBG || defined ENG_ALL_DBG))
#define EPGE_SECTION_FILTER_DBG(params)   \
               APPENG_INFO_HDR;          \
               EngineDebug params
#else
#define EPGE_SECTION_FILTER_DBG(params)
#endif

#if (defined _DEBUG && (defined EPG_NAT_SECTION_FILTER_DBG || defined ENG_ALL_DBG))
#define EPGE_NAT_SECTION_FILTER_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NAT_SECTION_FILTER_DBG(params)
#endif


#if ( defined _DEBUG && (defined EPGE_TIMEBASEDBLOCK_DBG || defined ENG_ALL_DBG))
#define EPGE_TIMEBASEDBLOCK_DBG(params) \
                    APPENG_INFO_HDR; \
                    EngineDebug params
#else
#define EPGE_TIMEBASEDBLOCK_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_UPLAYER_CLIENT_DBG || defined ENG_ALL_DBG))
#define EPGE_UPLAYER_CLIENT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_UPLAYER_CLIENT_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_UPLAYER_CLIENT_INIT_DBG || defined ENG_ALL_DBG))
#define EPGE_UPLAYER_CLIENT_INIT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_UPLAYER_CLIENT_INIT_DBG(params)
#endif

#ifdef FEATURE_SKIPPED_SERVICE
#if (defined _DEBUG && (defined EPGE_SKIPPEDSERVICE_DBG || defined ENG_ALL_DBG))
#define EPGE_SKIPPEDSERVICE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SKIPPEDSERVICE_DBG(params)
#endif
#endif /* FEATURE_SKIPPED_SERVICE */

#if ( defined _DEBUG && (defined ENG_BILLONVIEW_DBG || defined ENG_ALL_DBG))
#define EPGE_BILLONVIEW_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_BILLONVIEW_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_REMOTETRANSFORMACTION_DBG || defined ENG_ALL_DBG))
#define EPGE_REMOTETRANSFORMACTION_DBG(params)   \
               APPENG_INFO_HDR;          \
               EngineDebug params
#else
#define EPGE_REMOTETRANSFORMACTION_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_PPM_DBG || defined ENG_ALL_DBG))
#define EPGE_PPM_DBG(params)              \
               APPENG_INFO_HDR;           \
               EngineDebug params
#else
#define EPGE_PPM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_NATPPM_DBG || defined ENG_ALL_DBG))
#define EPGE_NATPPM_DBG(params)           \
               APPENG_INFO_HDR;           \
               EngineDebug params
#else
#define EPGE_NATPPM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_MOCA_DBG || defined ENG_ALL_DBG))
#define EPGE_MOCA_DBG(params)           \
               APPENG_INFO_HDR;           \
               EngineDebug params
#else
#define EPGE_MOCA_DBG(params)
#endif


#if ( defined _DEBUG && (defined ENG_NATURCM_DBG || defined ENG_ALL_DBG))
#define EPGE_NATURCM_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATURCM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_APPURCM_DBG || defined ENG_ALL_DBG))
#define EPGE_APPURCM_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_APPURCM_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_CACHEUTIL_DBG || defined ENG_ALL_DBG))
#define EPGE_CACHEUTIL_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_CACHEUTIL_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_MEDIAPLAYER_DBG || defined ENG_ALL_DBG))
#define EPGE_MEDIAPLAYER_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_MEDIAPLAYER_DBG(params)
#endif


#if (defined _DEBUG && (defined EPGE_UPNPCLIENT_DBG || defined ENG_ALL_DBG))
#define EPGE_UPNPCLIENT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_UPNPCLIENT_DBG(params)
#endif


#if (defined LIVESTREAMING_MILESTONE_DEBUG && defined FEATURE_MEDIA_GATEWAY)
#define EPGE_MGW_MILESTONE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_MGW_MILESTONE_DBG(params)
#endif


#if (defined LIVESTREAMING_MILESTONE_DEBUG && defined FEATURE_MEDIA_GATEWAY_CLIENT)
#define EPGE_IPC_MILESTONE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_IPC_MILESTONE_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_MGWCLIENT_DBG || defined ENG_ALL_DBG))
#define EPGE_MGWCLIENT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_MGWCLIENT_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_HTTPCLIENT_DBG || defined ENG_ALL_DBG))
#define EPGE_HTTPCLIENT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_HTTPCLIENT_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_APPESYSUTIL_DBG || defined ENG_ALL_DBG))
#define EPGE_APPESYSUTIL_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_APPESYSUTIL_DBG(params)
#endif

#if ( defined _DEBUG && (defined ENG_VOICERECOGNITION_DBG || defined ENG_ALL_DBG))
#define EPGE_VOICERECOGNITION_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_VOICERECOGNITION_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_VOICECOMMAND_DBG || defined ENG_ALL_DBG))
#define EPGE_VOICECOMMAND_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_VOICECOMMAND_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_VOICEASSISTANT_DBG || defined ENG_ALL_DBG))
#define EPGE_VOICEASSISTANT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_VOICEASSISTANT_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_SWUPDATE_DBG || defined ENG_ALL_DBG))
#define EPGE_SWUPDATE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SWUPDATE_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_RCUCONFIG_DBG || defined ENG_ALL_DBG))
#define EPGE_RCUCONFIG_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_RCUCONFIG_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_SYSHISTORY_DBG || defined ENG_ALL_DBG))
#define EPGE_SYSHISTORY_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SYSHISTORY_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_SYSREPORT_DBG || defined ENG_ALL_DBG))
#define EPGE_SYSREPORT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SYSREPORT_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_GENERICSYSREPORT_DBG || defined ENG_ALL_DBG))
#define EPGE_GENERICSYSREPORT_DBG(params)   \
              APPENG_INFO_HDR;       \
              EngineDebug params
#else
#define EPGE_GENERICSYSREPORT_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_ONEWAY_RECOMMENDATIONS_DBG || defined ENG_ALL_DBG))
#define EPGE_ONEWAY_RECOMMENDATIONS_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_ONEWAY_RECOMMENDATIONS_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_MHC_CLIENT_DBG || defined ENG_ALL_DBG))
#define EPGE_MHC_CLIENT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_MHC_CLIENT_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_CA_SERVICE_DBG || defined ENG_ALL_DBG))
#define EPGE_CA_SERVICE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_CA_SERVICE_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_DDADATA_DBG || defined ENG_ALL_DBG))
#define EPGE_DDADATA_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_DDADATA_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_PREINTOTTAPP_DBG || defined ENG_ALL_DBG))
#define EPGE_PREINTOTTAPP_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PREINTOTTAPP_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_CHANNELSEGMENTATION_DBG || defined ENG_ALL_DBG))
#define EPGE_CHANNELSEGMENTATION_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_CHANNELSEGMENTATION_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_PERIODICREBOOT_DBG || defined ENG_ALL_DBG))
#define EPGE_PERIODICREBOOT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_PERIODICREBOOT_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_COMMERCIALICON_DBG || defined ENG_ALL_DBG))
#define EPGE_COMMERCIALICON_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_COMMERCIALICON_DBG(params)
#endif

#if (defined _DEBUG && (defined EPGE_NATQRCODE_DBG || defined ENG_ALL_DBG))
#define EPGE_NATQRCODE_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_NATQRCODE_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_HDMI_CEC_DBG || defined ENG_ALL_DBG))
#define EPGE_HDMI_CEC_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_HDMI_CEC_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_FPMONITOR_DBG || defined ENG_ALL_DBG))
#define EPGE_FPMONITOR_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_FPMONITOR_DBG(params)
#endif

#if (defined _DEBUG && (defined ENG_SUBSCRIBERMANAGEMENT_DBG || defined ENG_ALL_DBG))
#define EPGE_SUBSCRIBERMANAGEMENT_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_SUBSCRIBERMANAGEMENT_DBG(params)
#endif

#endif /* _APPENGLOG_H_ */

