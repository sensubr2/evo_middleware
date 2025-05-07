/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : System
*  File Name           : coremain.c
*  Author              : David Cox
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:   bharathirajak  $$Date:   Jul 17 2007 21:40:46  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>
#ifdef DEBUG
#include <assert.h>
#endif /* DEBUG */

/* General includes */
#include "xtvtypes.h"
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdidrive.h"
#include "hdiboot.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "initcore.h"   /* function prototypes for UCOS init */
#include "xt_t048.h"
#include "rtc.h"        /* InitRTC */
#include "ca_core.h"
#include "enqutils.h"
#include "xtvfsapi.h"
#ifdef ENABLE_XTV_SUPPORT
#include "xinit.h"
#endif /* ENABLE_XTV_SUPPORT */
#ifdef ENABLE_DLMM_HEAP_SUPPORT
#include "dlheap.h"
#endif
#ifdef REMOTE_PANORAMA
#include "corediag_params_api.h"
#include "corediag_client.h"
#endif
#include "coredbg.h"
/* CQ 1151724 : Initialise mutexs required for all CMC-F components */
#ifdef ENABLE_CMCF_MUTEX_INITIALIZATION
#include "cmcf_mutex_init.h"
#endif /* ENABLE_CMCF_MUTEX_INITIALIZATION */
#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#include "power_mgr.h"
#endif
#ifdef BOOTUP_PROFILING_ENABLED
#include "apirtc.h"
#endif
#ifdef FEATURE_GENIE_SUPPORT
#include "core_genie.h"
#endif
#ifdef ENABLE_EMD_SUPPORT
#include "evo_sql_memcfg.h"
#endif /* ENABLE_EMD_SUPPORT */

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
int MW_Initialize(void);
int MW_Run( void );
#endif

#ifdef ENABLE_PCAP
extern void Pcap_ConfigInit(void);
#endif

#ifdef ENABLE_CLOUD_LOGGING
extern int CloudloggerClient_setup(void);
#endif
extern void Core_RegisterComponentsToXdebug(void);
extern int CDIGraphicsDevices_Init(void);
extern void SVMARInitialise(void);
#ifndef ENABLE_MULTI_PROCESS_FRAMEWORK
extern void CoreSetCommandLineArguments(ULONG argc, UBYTE** argv);
#endif
extern void XCInitIPAndMemoryFrontends(void);
extern void XCInitializeDemuxGroup(void);

#ifdef ENABLE_ANDROID_PROFILE
extern void EvoAsAndroidService_Init();
#endif

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
extern int NS_Init(void);
#endif

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
extern int TMS_Init(void);
#endif

extern void PLAYER_Init(void);  /* Currently it is extended. */

#ifdef ENABLE_LOWERING_PRIVILEGES

void LowerProcessPrivilege(void);

void LowerProcessPrivilege(void)
{
    xprivs_switch_user((const char*)USER_NAME, (const char*)USER_GROUP_NAME);
    xprivs_set_privileges((const ULONG)USER_PRIVILEGES);
}

#endif

#if defined(ENABLE_ANDROID_SUPPORT)
int MWInit(void);
#endif /* ENABLE_ANDROID_SUPPORT*/


#if defined(ENABLE_ANDROID_SUPPORT) && !defined(ENABLE_MULTI_PROCESS_FRAMEWORK) && defined(ENABLE_BUILD_MW_AS_SO)
int MWInit(void)
#else
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
int MW_Initialize(void)
#else
#if defined(_ARM9) || defined(ENABLE_GCC_COMPILATION)
int nds_main(int argc, char *argv[])
#else
int main(int argc, char *argv[])
#endif
#endif
#endif
{
    ULONG self_test_result;
    ULONG ca_version;
    STATUS retval = OK;

#ifdef ENABLE_PERFORMANCE_ANALYSIS
    PA_STBMainCalled();
#endif

    /*CQ 1297371*/
    /* USER_PRIVILEGES, USER_GROUP_NAME have to be defined in defines.mk
     * Please make sure above configuration done in defines.mk
     * before enabling ENABLE_LOWERING_PRIVILEGES.
     */
     BOOTUP_PROFILING_INIT();
#ifdef ENABLE_LOWERING_PRIVILEGES

    LowerProcessPrivilege();

#endif /* ENABLE_LOWERING_PRIVILEGES */

    /* Generic Init functions */
     BOOTUP_PROFILING_GET_START_TIME();
    OSSysInit();
     BOOTUP_PROFILING_UPDATE_TIME_TAKEN("OSSysInit");
    OSInit();
     BOOTUP_PROFILING_GET_START_TIME();

      InitOSQueues();
      BOOTUP_PROFILING_UPDATE_TIME_TAKEN("InitOSQueues");


      BOOTUP_PROFILING_GET_START_TIME();
     InitOSSems();
     BOOTUP_PROFILING_UPDATE_TIME_TAKEN("InitOSSems");

#ifdef ENABLE_CORE_NEW_SQLITE_VERSION
    BOOTUP_PROFILING_GET_START_TIME();
    InitSQLMemory();
    BOOTUP_PROFILING_UPDATE_TIME_TAKEN("InitSQLMemory");
#endif /* ENABLE_EMD_SUPPORT */

    /* ULive01718478-Box is not booting up in debug selected mode */
    BOOTUP_PROFILING_GET_START_TIME();
    InitRTC(); /* This has to be done before any timer gets created */
    BOOTUP_PROFILING_UPDATE_TIME_TAKEN("InitRTC");
    /*CQ:1922315*/
#ifdef ENABLE_FAST_DEBUG_TRACES
    initfdtTask();
#endif
    /* CQ 1151724 : Initialise mutexs required for all CMC-F components */
#ifdef ENABLE_CMCF_MUTEX_INITIALIZATION
     BOOTUP_PROFILING_GET_START_TIME();
     CMCF_Mutex_Init();
     BOOTUP_PROFILING_UPDATE_TIME_TAKEN("CMCF_Mutex_Init");

#endif /* ENABLE_CMCF_MUTEX_INITIALIZATION */

/* CQ 1001713 */
#ifdef ENABLE_BREAKPAD
     BOOTUP_PROFILING_GET_START_TIME();
     Breakpad_Init();
     BOOTUP_PROFILING_UPDATE_TIME_TAKEN("Breakpad_Init");

#endif

    /*initialize heap memory manager ASAP*/
#ifdef ENABLE_DLMM_HEAP_SUPPORT
    BOOTUP_PROFILING_GET_START_TIME();
    DlHeapInit();
    BOOTUP_PROFILING_UPDATE_TIME_TAKEN("DlHeapInit");

#endif

#ifdef POWER_MGR_SUPPORT
    PowerManager_Init();
#endif /* POWER_MGR_SUPPORT */

#ifdef GRAPHICS_DV3_USED
#ifndef ENABLE_ANDROID_PROFILE
#ifndef ENABLE_NEXUS_DRIVER

#ifdef ENABLE_RAM_ANALYSIS
    {
        extern void CoreUtilGetSystemInfoAfterBootUp(void);
        extern void MEMMAN_PoolBreakup (void);
        CoreUtilGetSystemInfoAfterBootUp();
        HEAP_SIZE_PoolBreakup();
        HEAPSIZE_PoolBreakup();
        Section_PoolBreakup();
        MEMMAN_PoolBreakup();
    }
#endif

    /* Set graphical planes before HDI is initialised (CQ 141940). */
     BOOTUP_PROFILING_GET_START_TIME();
     retval =(STATUS) CDIGraphicsDevices_Init();
     BOOTUP_PROFILING_UPDATE_TIME_TAKEN("CDIGraphicsDevices_Init");

    #ifdef DEBUG
        /* CDIGraphicsDevices_Init failed */
        assert(!retval);
    #endif /* DEBUG */
#endif
#endif
#endif /* GRAPHICS_DV3_USED */

#ifdef REMOTE_PANORAMA
/* Initialization of CoreDiag */
    BOOTUP_PROFILING_GET_START_TIME();
    REMOTEDIAG_INTERFACE_INIT();
    COREDIAG_API_Init();
    BOOTUP_PROFILING_UPDATE_TIME_TAKEN("COREDIAG_API_Init");

#endif

/* Initialise the SD vodeo output group details before HDI is getting initialized */
#ifndef AR_BACKWARD_COMPATIBILITY
    BOOTUP_PROFILING_GET_START_TIME();
    SVMARInitialise();
    BOOTUP_PROFILING_UPDATE_TIME_TAKEN("SVMARInitialise");

#endif

#ifdef FEATURE_GENIE_SUPPORT
    /* CQ02380656: GenieBootupConfig Init is to be called before HDI-Init to inform SHIM not to
       send notifications for certain devices (PnP) to CORE based on the boot-up configurations. */
    GenieBootupConfigInit();
#endif

#if defined(LINUX_FS_ENABLE) && defined(CORE_ENABLE_USB_NVRAM_DUMP)
    /* Function will dump the NVRAM Data */
    CORENVRAM_DumpDeviceData();
#endif

    BOOTUP_PROFILING_GET_START_TIME();
    retval =(STATUS) HDIInit(&self_test_result); /* only call h/w once the interrupts are set up */
    BOOTUP_PROFILING_UPDATE_TIME_TAKEN("HDIInit");

#ifdef DEBUG
    /* HDIInit failed */
    assert(!retval);
#endif /* DEBUG */

     /* GET - IP  CQ1134276 */
     /*CQ 01295183 : IP and memory frontends are not notified by HDI. So, it is queried here and
     kept it ready - only after HDI Init*/
     XCInitIPAndMemoryFrontends();

#ifdef FEATURE_GENIE_SUPPORT
    /* CQ02380656: Genie RF Init is to be done after HDI-Init as this needs the tuner capabilities
       to be available. Also, this initialization must be done before Tunning-process starts so that SHIM can
       simulate RF signal-unlocked when Lock is requested. */
     GenieRFFrontEndInit();
#endif

#ifdef CDI
    XCInitializeDemuxGroup();
#endif

#ifdef ENABLE_XTV_SUPPORT
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_MEDIA_GATEWAY_CLIENT) || defined(FEATURE_OPEN_APP_SUPPORT) || defined(ENABLE_RCE_SUPPORT) || defined(ENABLE_UNIFIED_PLAYER_SUPPORT)
    PLAYER_Init();
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */
    BOOTUP_PROFILING_GET_START_TIME();
    retval =(STATUS) XINIT_MWXTVServicesEnterRunStage(E_XINIT_RUN_STAGE_MW_READY,NULL); /* Initialise PSC */
    BOOTUP_PROFILING_UPDATE_TIME_TAKEN("XINIT_MWXTVServicesEnterRunStage");
    #ifdef DEBUG
        /* XINIT_MWXTVServicesEnterRunStage failed */
        assert(!retval);
    #endif /* DEBUG */
#else
    BOOTUP_PROFILING_GET_START_TIME();

    retval =(STATUS) X48_XTVServicesMWInit();    /* Initialise PSC */
    BOOTUP_PROFILING_UPDATE_TIME_TAKEN("X48_XTVServicesMWInit");

    #ifdef DEBUG
        /* X48_XTVServicesMWInit failed */
        assert(!retval);
    #endif /* DEBUG */

#endif /* ENABLE_XTV_SUPPORT */

     BOOTUP_PROFILING_GET_START_TIME();
     retval =(STATUS) CA_Initialise(CA_WRAPPER_VERSION, &ca_version);     /* Init CASM and Verifier */
     BOOTUP_PROFILING_UPDATE_TIME_TAKEN("CA_Initialise");

    #ifdef DEBUG
        /* CA_Initialise failed */
    /*Dont bother to check for CA failure for android untill it is integrated with
      with real CA, once  CA is integrated for Android this should be removed.
    */
    #ifndef ENABLE_ANDROID_SUPPORT
        assert(!retval);
    #endif
    #endif /* DEBUG */

    Core_RegisterComponentsToXdebug();

    BOOTUP_PROFILING_GET_START_TIME();

     InitOSTasks(); /* CQ 133747 & CQ 143023 */

    BOOTUP_PROFILING_UPDATE_TIME_TAKEN("InitOSTasks");

 #ifdef ENABLE_API_COVERAGE_PROFILER     /* Initialization of Profiler */
     BOOTUP_PROFILING_GET_START_TIME();
     PRFA_Init();
     BOOTUP_PROFILING_UPDATE_TIME_TAKEN("PRFA_Init");

#endif /* ENABLE_API_COVERAGE_PROFILER */


#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
    /* Intialize the local TMS component here which is going to be used for account management */
    TMS_Init();
#endif

#ifdef ENABLE_ANDROID_PROFILE
    /*Registering Evolution Service with Android Service Manager */
    EvoAsAndroidService_Init();
#endif

#ifdef ENABLE_CLOUD_LOGGING
    CloudloggerClient_setup();
#endif

#ifndef ENABLE_MULTI_PROCESS_FRAMEWORK
#ifndef ENABLE_BUILD_MW_AS_SO
    /*CQ1292247-Implementation of command line argument caching and posting to lower layer */
    CoreSetCommandLineArguments(argc, (UBYTE**)argv);
#endif
#ifdef ENABLE_PCAP
    Pcap_ConfigInit();
#endif

    OSStart();                  /* this will never return */
#endif

    return(0);
}

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
int MW_Run( void )
{
    return 0;
}
#endif


