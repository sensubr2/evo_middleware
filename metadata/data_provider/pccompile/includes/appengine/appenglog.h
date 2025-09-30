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


#if (defined _DEBUG && (defined ENG_MEDIAPLAYER_DBG || defined ENG_ALL_DBG))
#define EPGE_MEDIAPLAYER_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
#define EPGE_MEDIAPLAYER_DBG(params)
#endif

#endif /* _APPENGLOG_H_ */

