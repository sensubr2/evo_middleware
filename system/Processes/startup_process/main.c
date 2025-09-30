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
*  Project Name        :  NDS Startup Process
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
#include <sys/wait.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "system_common.h"
#include "systemalarm.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */

#include "process.h"
#include "processhndl.h"

#ifdef ENABLE_ANDROID_SUPPORT
#include <jni.h>
#include "middleWareUtil.h"
#endif /* ENABLE_ANDROID_SUPPORT */

/*****************************************************************************
 Defines
 ****************************************************************************/
#define STARTUP_DIAG_SEGMENT_NAME           (const char*)"STARTUP"

#define PROC_MONITOR_THREAD_NAME            (char *)"PROC_MONITOR_THREAD"
#define PROC_HANDLER_THREAD_NAME            (char *)"PROC_HANDLER_THREAD"
#define FILE_PATH_BUFFER_LEN                256U

/*****************************************************************************
 Static Variables
 ****************************************************************************/
static SYSTEMUTIL_THR_Thread_t f_ProcMonitorThread = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMUTIL_THR_Thread_t f_ProcHndlerThread = SYSTEMUTIL_THR_INITIALIZER;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static void StartUp_InitalizeDrivers(void);
static void StartUp_DeleteFifos(void);
static void StartUp_DeleteTmps(void);

/*****************************************************************************
 extern Function prototype
 ****************************************************************************/
extern void OSInit(void);
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
extern void JNI_SendMsgToStartupUtil(JNIEnv *env, jobject obj,void* payload, unsigned int payloadSize);
#endif
/*****************************************************************************
 Global Variable
 ****************************************************************************/
/** @brief DIAG_LOG segment handle */
DIAG_LOG_uiSegmentId_t g_STARTUP_segment;

#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
sem_t g_catis_sem;
extern ST_PROC_STATIC_INFO  f_st_proc_info;
#endif


/*****************************************************************************
 Function definition
 ****************************************************************************/
/*******************************************************************************
 *  Function Name : StartUp_InitalizeDrivers
 *  Description   : system drivers to be initalized if required
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void StartUp_InitalizeDrivers(void)
{
    STARTUP_DBG_FN_ENTRY("StartUp_InitalizeDrivers");
    SYSTEMALARM_Init( );
    STARTUP_DBG_FN_EXIT("StartUp_InitalizeDrivers");
}

/*******************************************************************************
 *  Function Name : StartUp_DeleteFifos
 *  Description   : delete the fifo file before system startup if already created
 *                  in the previous execution
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void StartUp_DeleteFifos(void)
{
    DIR *my_dir;
    struct dirent *my_dirent;
    char mypath[FILE_PATH_BUFFER_LEN];
    struct stat mystat;

    STARTUP_DBG_FN_ENTRY("StartUp_DeleteFifos");

    if ((my_dir = opendir("/fifo"))!=NULL)
    {
        while ((my_dirent = readdir(my_dir)) != NULL)
        {
            if((strlen(my_dirent->d_name) + strlen("/fifo/")+1U) >
                FILE_PATH_BUFFER_LEN) /* (size of filename) + (sizeof path name) + (null terminator) */
            {
                STARTUP_DBG_ERROR(("Trying to delete a fifo, but filename too long, skipping"));
            }
            else
            {
                sprintf(mypath, "/fifo/%s", my_dirent->d_name);
                if (stat(mypath, &mystat) == 0)
                {
                    if (S_ISFIFO(mystat.st_mode) || S_ISREG(mystat.st_mode))
                    {
                        unlink(mypath);
                        STARTUP_DBG_INFO(("StartUp_DeleteFifos: File:%s", mypath));
                    }
                }
            }
        }
    }

    STARTUP_DBG_FN_EXIT("StartUp_DeleteFifos");
}

/*******************************************************************************
 *  Function Name : StartUp_DeleteTmps
 *  Description   : delete the tmp file before system startup if already created
 *                  in the previous execution
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void StartUp_DeleteTmps(void)
{
    DIR *my_dir;
    struct dirent *my_dirent;
    char mypath[FILE_PATH_BUFFER_LEN];
    struct stat mystat;

    STARTUP_DBG_FN_ENTRY("StartUp_DeleteTmps");

    if ((my_dir = opendir("/tmp"))!=NULL)
    {
        while ((my_dirent = readdir(my_dir)) != NULL)
        {
            if((strlen(my_dirent->d_name) + strlen("/tmp/")+1U) >
                FILE_PATH_BUFFER_LEN) /* (size of filename) + (sizeof path name) + (null terminator) */
            {
                STARTUP_DBG_ERROR(("Trying to delete a /tmp/, but filename too long, skipping"));
            }
            else
            {
                sprintf(mypath, "/tmp/%s", my_dirent->d_name);
                if (stat(mypath, &mystat) == 0)
                {
                    if (S_ISFIFO(mystat.st_mode))
                    {
                        unlink(mypath);
                        STARTUP_DBG_INFO(("StartUp_DeleteTmps: File:%s", mypath));
                    }
                }
            }
        }
    }

    STARTUP_DBG_FN_EXIT("StartUp_DeleteTmps");
}

#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
/*******************************************************************************
 *  Function Name : CATIS_CreateSemaphore
 *  Description   : The function to create semaphore
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
STATUS CATIS_CreateSemaphore(void)
{
    STATUS status = OK;
    if (sem_init(&g_catis_sem, 0, 0) < 0)
    {
        status = NOT_OK;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : CATIS_DestroySemaphore
 *  Description   : The function to destroy semaphore
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void CATIS_DestroySemaphore(void)
{
    sem_destroy(&g_catis_sem);
}

/*******************************************************************************
 *  Function Name : CATIS_WaitForProcessComplete
 *  Description   : The function to wait on semaphore
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void CATIS_WaitForProcessComplete(void)
{
    sem_wait(&g_catis_sem);
}

/*******************************************************************************
 *  Function Name : CATIS_PostProcessComplete
 *  Description   : The function to signal the semaphore
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void CATIS_PostProcessComplete(void)
{
    sem_post(&g_catis_sem);
}
#endif

/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the startup process
 *
 *  Parameters    : command line arguments - Not used by startup process
 *  Changes       :
 *  Returns       : Will run till the execution terminate
 ******************************************************************************/
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
JNIEXPORT jint JNICALL Java_com_cisco_catis_util_StartupUtil_nativeCiscoStartupInit
  (JNIEnv *env, jobject obj)
#else
int main(int argc, char *argv[])
#endif
{
#ifndef ENABLE_ANDROID_SUPPORT
    pid_t   cpid;
    int     status;

    ST_PROC_MONITR_HANDLE_MSG_Q stmsg;
#endif

#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
    int numprocesses = 0;
    int count =0;
    ST_PROCESS_INFO *proc_info = NULL;
    STATUS status;
#endif

    ST_PROC_HANDLE_MSG_Q  msg;

    STARTUP_DBG_FN_ENTRY("main");

    if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
    {
        if (DIAG_LOG_RegisterTraceSegment(STARTUP_DIAG_SEGMENT_NAME, (uint32_t)strlen(STARTUP_DIAG_SEGMENT_NAME)+1U,
            NULL, &g_STARTUP_segment) == DIAG_LOG_STATUS_SUCCESS)
        {
            (void)DIAG_LOG_FormatTraceSegment(g_STARTUP_segment, "", "", "%p %t %f@%l");
        }
    }
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
    status = CATIS_CreateSemaphore();
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    xprivs_switch_user((const char*)NULL, (const char*)"NDS_MW");
#endif /* FEATURE_PROCESS_PRIVILEGE */

    StartUp_DeleteFifos();
    StartUp_DeleteTmps();

    OSInit();

    /* Initalize the required driver component in startup process
       if it shread by multiple process */
    StartUp_InitalizeDrivers();

    /* Populate the process info from project configuration */
    StartUp_PopulateProcessInfo();

    /* Startup process is a Server,
       so initalize the IPC server component and get the handler */
    StartUp_CreateIPCServer();

    /* Create startup process handler task, it will manage all the process
       handling like spawn, monitor */
    StartUp_ThreadCreate( &f_ProcMonitorThread, PROC_MONITOR_THREAD_NAME,
        StartUp_MonitorProcesses, NULL, SYSTEMUTIL_THR_STATE_JOINABLE);

    StartUp_ThreadCreate( &f_ProcHndlerThread, PROC_HANDLER_THREAD_NAME,
        StartUp_ProcessesHandler, NULL, SYSTEMUTIL_THR_STATE_JOINABLE);

    msg.event = PROCESS_SPAWN_EVENT;
    msg.payload.spawnmsg.spawntype = PROCESS_SPAWN_ON_BOOTUP;

    StartUp_PostMsgToProcessHandler(&msg, sizeof(msg));

#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
    if (status == OK)
    {
        numprocesses = f_st_proc_info.NoOfProcInfo;
        proc_info = f_st_proc_info.procinfo;
        proc_info = proc_info->next; /*startup process is already started move to the next process in the list*/
        for(count =0 ;count < numprocesses - 1; count++ )
        {

            
            JNI_SendMsgToStartupUtil(env, obj, proc_info->proc_name,strlen(proc_info->proc_name));
            CATIS_WaitForProcessComplete();
            proc_info = proc_info->next;
        }
        CATIS_DestroySemaphore();
    }
#endif

#ifdef ENABLE_ANDROID_SUPPORT
        for(;;)
        {
            sleep(5000);
        }
#else
    OSEnterCritical();
    OSExitCritical();

    STARTUP_DBG_INFO(("Main: BootUp Processes Created"));

    while (1)
    {
        /* Monitor all the child process state change */
        cpid = waitpid(-1, &status, 0);

        if( cpid < 0 )
        {
            sleep(3);
            continue;
        }

        STARTUP_DBG_INFO(("Startup_ProcMain() Process:%d returned.", cpid));

        if (WIFEXITED(status))
        {
            STARTUP_DBG_INFO(("Startup_ProcMain(): Exited:%d",
                WEXITSTATUS(status)));

            if((WEXITSTATUS(status)) != 0)
            {
                /* Stop monitoring thread */
                stmsg.event = PROCESS_CRASHED_EVENT;
                stmsg.payload.sockdisconmsg.proc_pid = cpid;

                StartUp_PostMsgToProcessMonitorHandler(&stmsg, sizeof(stmsg));
            }
        }
        if (WIFSIGNALED(status))
        {
            /* Stop monitoring thread */
            stmsg.event = PROCESS_CRASHED_EVENT;
            stmsg.payload.sockdisconmsg.proc_pid = cpid;
            stmsg.payload.sockdisconmsg.signal = WTERMSIG(status);

            StartUp_PostMsgToProcessMonitorHandler(&stmsg, sizeof(stmsg));

            STARTUP_DBG_INFO(("Startup_ProcMain(): Terminated, Signal:%d",
                WTERMSIG(status)));
        }
        if (WIFSTOPPED(status))
        {
            STARTUP_DBG_INFO(("Startup_ProcMain(): Stopped, Signal:%d",
                WSTOPSIG(status)));
        }
    }

    STARTUP_DBG_INFO(("All Child Process got killed."));
#endif

    return 0;
}

