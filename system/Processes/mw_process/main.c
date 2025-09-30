/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS MW Process
*  Task/Module Name    :
*  File Name           :  main.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Jan 29 2012 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "process.h"
#include "apiipc.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */

#ifdef ENABLE_ANDROID_SUPPORT
#include <jni.h>
#include "middleWareUtil.h"
#endif /* ENABLE_ANDROID_SUPPORT */

#ifdef FEATURE_ANALYTICS_LOGGER
#include "crashlogger.h"
#endif
/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Global Variables
 ****************************************************************************/

/*****************************************************************************
 Externals
 ****************************************************************************/
extern void CoreSetCommandLineArguments(unsigned long argc, unsigned char** argv);
extern void APIMW_VerifierClientCreate (void);

/*****************************************************************************
 Function definition
 ****************************************************************************/
/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the MW process. Currently not used as
 *                  we have main in core
 *
 *  Parameters    : command line arguments - Not used by startup process
 *  Changes       :
 *  Returns       : Will run till the execution terminate
 ******************************************************************************/
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
JNIEXPORT jint JNICALL Java_com_cisco_catis_middleware_service_MiddlewareService_nativeCiscoMWInit
  (JNIEnv *env, jobject obj)
#else
int main(int argc, char *argv[])
#endif
{
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
    int argc = 5;
    char *argv[] = { "mor_epg_EVOLUTION", "MW", "NULL", "/NDS/bin", "NULL" };
#endif

#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
        APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */

#ifdef FEATURE_ANALYTICS_LOGGER
    InstallSignal(MW);
#endif
    CoreSetCommandLineArguments(argc, (unsigned char**)argv);

    IPCUtil_Init((uint8_t *)argv[1]);
    
    OSInit();

#ifdef VERIFIER_AS_SEPARATE_PROCESS
    MwTaskMainFunction();
#endif/*VERIFIER_AS_SEPARATE_PROCESS*/
    /* Starting client for StartUp Server (Process) */
    APIMWStartUpClientCreate();

    /* MW Process' main thread, should never return */
    for(;;)
    {
        sleep(5000);
    }

    return 0;
}

