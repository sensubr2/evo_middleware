/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Debug
*  File Name           :  netfrontdebug.h
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef _NETFRONTDEBUG_H_
#define _NETFRONTDEBUG_H_

#include "applog.h"

void Netfront_SetDebugCallbacks(void);
extern UBYTE g_nfbe_comp_id;


/******************************************************************************/
/* In Debug builds, instead of _DEBUG, macro ENABLE_NETFRONT_ENGINE_DEBUG     */
/* will be enabled to be in consitent with netfront engine library builds     */
/******************************************************************************/

/******************************************************************************/
/*                          STATICS DEBUG MACROS                              */
/******************************************************************************/
/* To get performance */
/*#define PERFORMANCE_TEST */

/* To get memory logs */
/*#define MEMORY_TEST*/

/* To get all api parameters logs */
/*#define PARAMETER_DEBUG*/

/******************************************************************************/
/*                     ENGINE DEBUG REALTED MACROS                            */
/******************************************************************************/
/* To get all debug logs */
/*#define ENG_ALL_DBG*/

/* To get all entry and exit logs */
/*#define ENTRY_EXIT_DEBUG*/

/******************************************************************************/
/*                     MACRO TO ENABLE NF UNIT TEST CASES                     */
/******************************************************************************/
#ifdef CUNIT_FRAME_WORK
#define ENABLE_NF_UNIT_TEST
#endif /* CUNIT_FRAME_WORK */


/******************************************************************************/
/******************************************************************************/
/* Enable Printf if not in debug mode */
#if defined PERFORMANCE_TEST    || defined MEMORY_TEST      || \
    defined PARAMETER_DEBUG     || defined ENTRY_EXIT_DEBUG || \
    defined ENG_ALL_DBG
#ifndef ENABLE_NETFRONT_ENGINE_DEBUG
#define NF_ENABLE_BASIC_PRINT
#endif
#endif

/******************************************************************************/
/******************************************************************************/
/* Default Log in debug mode */
#ifdef ENABLE_NETFRONT_ENGINE_DEBUG
#ifndef NF_EZBCALLBACK_DEBUG
    #define NF_EZBCALLBACK_DEBUG
    #define NF_ENG_DEBUG
#endif
#endif

/**************** Basic Performance Log for NetFront Engine *******************/
#ifdef PERFORMANCE_TEST
    #define NF_DEBUG
    #define NF_PERFORMANCE_DEBUG
#endif

#ifdef MEMORY_TEST
    #define NF_DEBUG
    #define NF_MEMORY_TEST_DEBUG
#endif

/***************** Parameter Debug funtionality *******************************/
#ifdef PARAMETER_DEBUG
    #define NF_DEBUG
    #define NF_PARAMETER_DEBUG
#endif

/**************** Basic Debug Enabled for NetFront Engine *********************/
#ifdef NF_BASIC_DEBUG
    #ifndef NF_DEBUG
        #define NF_DEBUG
    #endif
    /**** Basic Components only ****/
    #define NF_INIT_DEBUG
    #define NF_EZBCALLBACK_DEBUG
    #define NF_MEMORY_DEBUG
    #define NF_EVENTHANDLER_DEBUG
    #define NF_ENG_DEBUG
    /******************************/
#endif

/**************** Basic Print for NetFront Engine *********************/
#ifdef NF_ENABLE_BASIC_PRINT
    #define NF_SIMPLE_DEBUG(params)         printf params; printf("\n");
    #define NF_SIMPLE_ERROR_DEBUG(params)   printf("ERROR: ");NF_SIMPLE_DEBUG(params)
    #define NF_SIMPLE_FATAL_DEBUG(params)   printf("ERROR: ");NF_SIMPLE_DEBUG(params)
    #define NF_SIMPLE_PRF_DEBUG(params)     printf("PRF: ");NF_SIMPLE_DEBUG(params)
    #define NF_SIMPLE_PARAM_DEBUG(params)   printf("PARAM: ");NF_SIMPLE_DEBUG(params)
    #define NF_SIMPLE_MEM_TEST_DEBUG(params)printf("MEMTEST: ");NF_SIMPLE_DEBUG(params)
#else
    #define NF_SIMPLE_DEBUG(params)
    #define NF_SIMPLE_ERROR_DEBUG(params)
    #define NF_SIMPLE_FATAL_DEBUG(params)
    #define NF_SIMPLE_PRF_DEBUG(params)
    #define NF_SIMPLE_PARAM_DEBUG(params)
    #define NF_SIMPLE_MEM_TEST_DEBUG(params)
#endif

#ifdef ENTRY_EXIT_DEBUG
    #define NF_SIMPLE_ENTRY_DEBUG(params)   printf("ENTRY: ");NF_SIMPLE_DEBUG(params)
    #define NF_SIMPLE_EXIT_DEBUG(params)    printf("EXIT: ");NF_SIMPLE_DEBUG(params)
#else
    #define NF_SIMPLE_ENTRY_DEBUG(params)
    #define NF_SIMPLE_EXIT_DEBUG(params)
#endif

/*************** System Debugging definitions ********************************/
#define COMP_ID (g_nfbe_comp_id) /* Usually added in make files */

#ifdef NF_IEX_DEBUG
   #define NF_IEX_HDR             EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
   #define NF_IEX_DBG(x)          NF_IEX_HDR; EngineDebug x;
#else
   #define NF_IEX_DBG(x)
#endif

#if defined(ENABLE_NETFRONT_ENGINE_DEBUG)
    #ifndef NF_DEBUG
        #define NF_DEBUG
    #endif
    #define NF_INFO_HDR             EngineDebugHeader(ELOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
    #define NF_ERROR_HDR            EngineDebugHeader(ELOG_SEVERITY_ERROR,COMP_ID,__FILE__,"",__LINE__)
    #define NF_FATAL_HDR            EngineDebugHeader(ELOG_SEVERITY_FATAL,COMP_ID,__FILE__,"",__LINE__)
    #define NF_RAW_HDR              EngineDebugHeader(ENGINE_RAW_MSG_FLAG,COMP_ID,__FILE__,"",__LINE__)
    #define NF_INFO_DBG(x)          NF_INFO_HDR; EngineDebug x;
    #define NF_ERROR_DBG(x)         NF_ERROR_HDR; EngineDebug x
    #define NF_FATAL_DBG(x)         NF_FATAL_HDR; EngineDebug x
    #define NF_RAW_DBG(x)           NF_RAW_HDR; EngineDebug x
    #define NF_PERFORMANCE_DBG(x)   NF_RAW_HDR; EngineDebug x
    #define NF_PARAMETER_DBG(x)     NF_RAW_HDR; EngineDebug x
    #define NF_MEMORY_TEST_DBG(x)   NF_RAW_HDR; EngineDebug x
#else /* ENABLE_NETFRONT_ENGINE_DEBUG */
    #define NF_INFO_DBG(x)          NF_SIMPLE_DEBUG(x)
    #define NF_ERROR_DBG(x)         NF_SIMPLE_ERROR_DEBUG(x)
    #define NF_FATAL_DBG(x)         NF_SIMPLE_FATAL_DEBUG(x)
    #define NF_PERFORMANCE_DBG(x)   NF_SIMPLE_PRF_DEBUG(x)
    #define NF_PARAMETER_DBG(x)     NF_SIMPLE_PARAM_DEBUG(x)
    #define NF_MEMORY_TEST_DBG(x)   NF_SIMPLE_MEM_TEST_DEBUG(x)
    #define NF_RAW_DBG(x)
#endif /* ENABLE_NETFRONT_ENGINE_DEBUG */

#if defined(ENABLE_NETFRONT_ENGINE_DEBUG) && defined(ENTRY_EXIT_DEBUG)
    #define NF_ENTRY_HDR            EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
    #define NF_EXIT_HDR             EngineDebugHeader(ELOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
    #define NF_ENTRY_DBG(x)         NF_ENTRY_HDR;EngineDebug x
    #define NF_EXIT_DBG(x)          NF_EXIT_HDR;EngineDebug x
#else
    #define NF_ENTRY_DBG(x)         NF_SIMPLE_ENTRY_DEBUG(x)
    #define NF_EXIT_DBG(x)          NF_SIMPLE_EXIT_DEBUG(x)
#endif


/* ********* General debug definitions common to all files ************/

#if (defined NF_DEBUG && defined NF_PERFORMANCE_DEBUG)
#define NF_PRF_DBG(params) NF_PERFORMANCE_DBG(params)
#else
#define NF_PRF_DBG(params)
#endif

#if (defined NF_DEBUG && defined NF_PARAMETER_DEBUG)
#define NF_PARAM_DBG(params) NF_PARAMETER_DBG(params)
#else
#define NF_PARAM_DBG(params)
#endif

#if (defined NF_DEBUG && defined NF_MEMORY_TEST_DEBUG)
#define NF_MEM_TEST_DBG(params) NF_MEMORY_TEST_DBG(params)
#else
#define NF_MEM_TEST_DBG(params)
#endif

/* ********* Individual module debug definitions ************/

#if (defined NF_DEBUG && (defined NF_INIT_DEBUG || defined ENG_ALL_DBG))
#define NF_INIT_DBG(params) NF_INFO_DBG(params)
#else
#define NF_INIT_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_EZBCALLBACK_DEBUG || defined ENG_ALL_DBG))
#define NF_EZBCALLBACK_DBG(params) NF_INFO_DBG(params)
#else
#define NF_EZBCALLBACK_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_SLIMPEER_DEBUG || defined ENG_ALL_DBG))
#define NF_SLIMPEER_DBG(params) NF_INFO_DBG(params)
#else
#define NF_SLIMPEER_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_MEMORY_DEBUG || defined ENG_ALL_DBG))
#define NF_MEMORY_DBG(params) NF_INFO_DBG(params)
#else
#define NF_MEMORY_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_WAVEPEER_DEBUG || defined ENG_ALL_DBG))
#define NF_WAVEPEER_DBG(params) NF_INFO_DBG(params)
#else
#define NF_WAVEPEER_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_PLUGIN_DEBUG || defined ENG_ALL_DBG))
#define NF_PLUGIN_DBG(params) NF_INFO_DBG(params)
#else
#define NF_PLUGIN_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_NETWORK_DEBUG || defined ENG_ALL_DBG))
#define NF_NETWORK_DBG(params) NF_INFO_DBG(params)
#else
#define NF_NETWORK_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_EVENTHANDLER_DEBUG || defined ENG_ALL_DBG))
#define NF_EVENTHANDLER_DBG(params) NF_INFO_DBG(params)
#else
#define NF_EVENTHANDLER_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_ENG_DEBUG || defined ENG_ALL_DBG))
#define NF_ENG_DBG(params) NF_INFO_DBG(params)
#else
#define NF_ENG_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_PANEL_DEBUG || defined ENG_ALL_DBG))
#define NF_PANEL_DBG(params) NF_INFO_DBG(params)
#else
#define NF_PANEL_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_OPACITY_DEBUG || defined ENG_ALL_DBG))
#define NF_OPACITY_DBG(params) NF_INFO_DBG(params)
#else
#define NF_OPACITY_DBG(params)
#endif



#if (defined NF_DEBUG && (defined NF_CONSOLE_DEBUG || defined ENG_ALL_DBG))
#define NF_CONSOLE_DBG(params) NF_INFO_DBG(params)
#else
#define NF_CONSOLE_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_TIMER_DEBUG || defined ENG_ALL_DBG))
#define NF_TIMER_DBG(params) NF_INFO_DBG(params)
#else
#define NF_TIMER_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_HBBTV_DEBUG || defined ENG_ALL_DBG))
#define NF_HBBTV_DBG(params) NF_INFO_DBG(params)
#else
#define NF_HBBTV_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_PINMANAGER_DEBUG || defined ENG_ALL_DBG))
#define NF_PINMANAGER_DBG(params) NF_INFO_DBG(params)
#else
#define NF_PINMANAGER_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_IVG_DEBUG || defined ENG_ALL_DBG))
#define NF_IVG_DBG(params) NF_INFO_DBG(params)
#else
#define NF_IVG_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_VIDEO_DEBUG || defined ENG_ALL_DBG))
#define NF_VIDEO_DBG(params) NF_INFO_DBG(params)
#else
#define NF_VIDEO_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_AVCOMP_DEBUG || defined ENG_ALL_DBG))
#define NF_AVCOMP_DBG(params) NF_INFO_DBG(params)
#else
#define NF_AVCOMP_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_FILE_DEBUG || defined ENG_ALL_DBG))
#define NF_FILE_DBG(params) NF_INFO_DBG(params)
#else
#define NF_FILE_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_MP_DEBUG || defined ENG_ALL_DBG))
#define NF_MEDIAPLAYER_DBG(params) NF_INFO_DBG(params)
#else
#define NF_MEDIAPLAYER_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_DLM_DEBUG || defined ENG_ALL_DBG))
#define NF_DLM_DBG(params) NF_INFO_DBG(params)
#else
#define NF_DLM_DBG(params)
#endif

#if (defined NF_DEBUG && (defined ENABLE_NF_MEMTRACER || defined ENG_ALL_DBG))
#define NF_MEMTRACER_DBG(params) NF_INFO_DBG(params)
#else
#define NF_MEMTRACER_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_PIXMAP_DBG || defined ENG_ALL_DBG))
#define NF_PIXMAP_DBG(params) NF_INFO_DBG(params)
#else
#define NF_PIXMAP_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_TESTSUITE_DBG || defined ENG_ALL_DBG))
#define NF_TESTSUITE_DBG(params) NF_INFO_DBG(params)
#else
#define NF_TESTSUITE_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_KEYCONFIGURATOR_DEBUG || defined ENG_ALL_DBG))
#define NF_KEYCONFIGURATOR_DBG(params) NF_INFO_DBG(params)
#else
#define NF_KEYCONFIGURATOR_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_CANVAS_DEBUG || defined ENG_ALL_DBG))
#define NF_CANVAS_DBG(params) NF_INFO_DBG(params)
#else
#define NF_CANVAS_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_ANIMAGIK_DEBUG || defined ENG_ALL_DBG))
#define NF_ANIMAGIK_DBG(params) NF_INFO_DBG(params)
#else
#define NF_ANIMAGIK_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_IME_DEBUG || defined ENG_ALL_DBG))
#define NF_IME_DBG(params) NF_INFO_DBG(params)
#else
#define NF_IME_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_EXTDECODE_DEBUG || defined ENG_ALL_DBG))
#define NF_EXTDECODE_DBG(params) NF_INFO_DBG(params)
#else
#define NF_EXTDECODE_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_UNITTEST_DEBUG || defined ENG_ALL_DBG))
#define NF_UNITTEST_DBG(params) NF_INFO_DBG(params)
#else
#define NF_UNITTEST_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_COOKIE_DEBUG || defined ENG_ALL_DBG))
#define NF_COOKIE_DBG(params) NF_INFO_DBG(params)
#else
#define NF_COOKIE_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_WEBINTENT_DEBUG || defined ENG_ALL_DBG))
#define NF_WEBINTENT_DBG(params) NF_INFO_DBG(params)
#else
#define NF_WEBINTENT_DBG(params)
#endif

#if (defined NF_DEBUG && (defined NF_DOCVISIBILITY_DEBUG || defined ENG_ALL_DBG))
#define NF_DOCVISIBILITY_DBG(params) NF_INFO_DBG(params)
#else
#define NF_DOCVISIBILITY_DBG(params)
#endif


#endif /* _NETFRONTDEBUG_H_ */


