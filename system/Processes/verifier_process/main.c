/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            :  Cisco Verifier Process
*  Task/Module Name    :
*  File Name                  :   main.c
*  Author                       :
*  Originated                  :
*
*  Description                 :
*
*                                   :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Sivakumar Arumugam     $$Date:   Jan 07 2014 12:03:00  $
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
#include "signal.h"
#include <errno.h>
/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "verifier_server.h"
#include "process.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */


#ifdef ENABLE_ANDROID_SUPPORT
#include <jni.h>
#include "middleWareUtil.h"
#include "nxclient.h"

#define NEXUS_VG_NAME "evo_vg"

NEXUS_Error Nexus_JoinAsMultiClient( void );
#endif /* ENABLE_ANDROID_SUPPORT */

#ifdef FEATURE_ANALYTICS_LOGGER
#include "crashlogger.h"
#endif
/*****************************************************************************
 Defines
 ****************************************************************************/
#define VERIFIER_DIAG_SEGMENT_NAME           (const char*)"VERIFIER"

#ifdef VR_PROCESS_DEBUG
#define VERIFIER_PROC_DBG(params)         printf("[VERIFIERPROC ] "); printf params; printf("\n")
#define VERIFIER_PROC_ERROR_DBG(params)   printf("[VERIFIERPROC ERROR] "); printf params; printf("\n")
#else
#define VERIFIER_PROC_DBG(params)
#define VERIFIER_PROC_ERROR_DBG(params)
#endif

/*****************************************************************************
 Global Variables
 ****************************************************************************/


/*****************************************************************************
 Externals
 ****************************************************************************/
extern void VerifierSetCommandLineArguments(ULONG argc, UBYTE** argv);
void sig_handler_ill_vr(int sig);

/*****************************************************************************
 Function definition
 ****************************************************************************/
/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the verifier process. This will be used only for projects
 *                        which use verifier as separate process
 *
 *  Parameters    : Params passed arc and argc
 *  Changes       :
 *  Returns       : Will run till the execution terminate
 ******************************************************************************/
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
     JNIEXPORT jint JNICALL Java_com_cisco_catis_util_VgvUtil_nativeCiscoVGVInit
     (JNIEnv *env, jobject obj)
#else
     int main(int argc, char *argv[])
#endif

{
    struct sigaction sig_action;

#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
    int argc = 5;
    char *argv[] = VERIFIER_PROCESS_ANDROID_ARGV;
#endif /* ENABLE_ANDROID_SUPPORT & ENABLE_BUILD_MW_AS_SO */



#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */

#ifdef FEATURE_ANALYTICS_LOGGER
    InstallSignal(VERIFIER);
#endif
    IPCUtil_Init((uint8_t *)argv[1]);
#ifdef ENABLE_ANDROID_SUPPORT
    if ( NEXUS_SUCCESS != Nexus_JoinAsMultiClient( ) )   
    {
        VERIFIER_PROC_ERROR_DBG(("VG Nexus_JoinAsMultiClient	Failed \n"));
        return -1;
    }
#endif /*ENABLE_ANDROID_SUPPORT*/


    OSInit();

    VerifierSetCommandLineArguments(argc, (unsigned char**)argv);

    if (SYSTEMUTIL_THR_SetProcessName((uint8_t *)argv[1],
        strlen((char *)argv[1])) != SYSTEMUTIL_STATUS_OK)
    {
        VERIFIER_PROC_ERROR_DBG(("SYSTEMUTIL_THR_SetProcessName() Failed"));
    }

#ifndef ENABLE_STACKTRACE	
     sig_action.sa_handler = sig_handler_ill_vr;
     sigemptyset(&sig_action.sa_mask);
     sig_action.sa_flags = 0;
     if ( sigaction(10, &sig_action,NULL) < 0)
     {
        VERIFIER_PROC_DBG(("SIGILL sigaction failed to register errno:%d\n",errno));
     }
     else
     {
       VERIFIER_PROC_DBG(("SIGILL registered\n"));
     }
#endif

#ifdef VERIFIER_AS_SEPARATE_PROCESS
     VerTaskMainFunction( );
#endif/*VERIFIER_AS_SEPARATE_PROCESS*/
    /* Starting client for StartUp Server (Process) */
    APIVerifierStartUpClientCreate();

    /* Verifier Process' main thread, should never return */
    for(;;)
    {
        sleep(5000);
    }

    return 0;


}

void sig_handler_ill_vr(int sig) {
int *p= 0;
    VERIFIER_PROC_DBG(("sig_handler_ill_vr called\n"));
    switch (sig) {
    case 10:
        VERIFIER_PROC_DBG(("SIG 10 caught\n"));
     memset(0,0,100);
    default:
        VERIFIER_PROC_DBG(("sig caught was n't expecting this signal\n"));
        abort();
    }
}
#ifdef ENABLE_ANDROID_SUPPORT
NEXUS_Error Nexus_JoinAsMultiClient( void )
{
    NEXUS_Error   nerror = NEXUS_SUCCESS;
    NxClient_JoinSettings joinSettings = {0};

    NxClient_GetDefaultJoinSettings(&joinSettings);

    snprintf(joinSettings.name, NXCLIENT_MAX_NAME, "%s", NEXUS_VG_NAME );

    nerror = NxClient_Join(&joinSettings);

    if ( NEXUS_SUCCESS != nerror )
    {
        VERIFIER_PROC_DBG(("Nxclient Join fail \n"));

        return nerror;
    }

    return NEXUS_SUCCESS;
}
#endif /*ENABLE_ANDROID_SUPPORT*/


