/*****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webkit Browser Initialization
*  File Name           :  qtbrowser.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/

#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiplay.h"
#include "apitype.h"
#include "apigfx.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "apioig.h"
#include "apievent.h"
#include "apiprov.h"
#include "apierror.h"
#include "api_ieng.h"

#include <semaphore.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>

#include "appmgr.h"
#include "appmgrevent.h"

#include "appevent.h"

extern "C"
{
#include "apirtc.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#ifdef ENABLE_MULTI_PROCESS
#include "processmonitor.h"
#endif
}


/*TODO  AR: Hack to avoid the compilation error thrown from the qt header file */
#ifdef interrupt
#undef interrupt
#endif

#include "wkdebug.h"
#include "qtbrowser.h"
#include "wkcommon.h"
#include "wkcfg.h"
#ifdef ENABLE_QT5
#include <QtWidgets>
#else
#include <QtGui>
#endif /* ENABLE_QT5 */
#include "browserapplication.h"

#define WK_DBG(x) WK_QTBROWSER_DBG(x)
#define WEBKIT_BROWSER_MAIN_THREAD_NAME "QTMain"

/*Structure Declarations*/
typedef struct _QTBROWSER_CONTROL_BLOCK
{
    SYSTEMUTIL_THR_Thread_t thread;
    UBYTE launchURL[MAX_URL_LENGTH];
    uint32_t monitorThreadHandle;
}QTBROWSER_CONTROL_BLOCK;


/*Priate variables*/
static ULONG f_stackBaseAddr;
static QTBROWSER_CONTROL_BLOCK f_qtbrowser = {{0},{0}};
static void *TaskQtBrowser(void *pdata);

/*Local functions*/
#ifdef ENABLE_MULTI_PROCESS
static STATUS ProMonitorMsgCb(void)
{
    BrowserApplication::getInstance()->updateAliveStatus();
    return OK;
}
#endif

static void processMonitorThreadRegister(const char *threadname, pthread_t tid)
{
#ifdef ENABLE_MULTI_PROCESS
    f_qtbrowser.monitorThreadHandle = APIProcessMonitorThreadRegister((UBYTE*)threadname, tid, ProMonitorMsgCb);

    if(f_qtbrowser.monitorThreadHandle == 0) {
        WK_FATAL_DBG(("Thread is not configured for monitoring in process configuration"));
    } else {
        WK_DBG(("Thread is configured for monitoring by Startup Process Monitor thread with monitorThreadHandle:[%d]", f_qtbrowser.monitorThreadHandle));
    }    
#endif    
}

void updateWebKitBrowserAliveStatus(void)
{
#ifdef ENABLE_MULTI_PROCESS
    STATUS processMonitorStatus = APIProcessMonitorIAmAlive(f_qtbrowser.monitorThreadHandle);
    if(processMonitorStatus == OK) {
        WK_DBG(("Set the Alive bit in Process Monitor thread"));
    } else {
        WK_FATAL_DBG(("Failed to set the Alive bit in Process Monitor thread. processMonitorStatus: [%d]", processMonitorStatus));
    }
#endif    
}

STATUS QTBrowser_Create(QTBROWSER_CREATE_PARAM *param)
{
    SYSTEM_STATUS status;
    SYSTEMUTIL_THR_Thread_t thread;
    STATUS retStatus = OK;

    WK_ENTRY_DBG();

    if (NULL != param) {
        status = SYSTEMUTIL_THR_SetPriority(&thread, param->priority);
        if (SYSTEMUTIL_STATUS_OK == status) {
            WK_DBG(("SYSTEMUTIL_THR_SetPriority:[%d] priority[%d]", status, thread.prio));

            status = SYSTEMUTIL_THR_SetStack(&thread, param->stack_size, &f_stackBaseAddr);
            if (SYSTEMUTIL_STATUS_OK == status) {
                WK_DBG(("SYSTEMUTIL_THR_SetStack:[%d] stacksize[%d]", status, thread.stacksize));

                status = SYSTEMUTIL_THR_Create(&thread, WEBKIT_BROWSER_MAIN_THREAD_NAME, TaskQtBrowser, NULL, NULL);
                if (SYSTEMUTIL_STATUS_OK != status) {
                    WK_FATAL_DBG(("SYSTEMUTIL_THR_Create: Failed retvalue[%d]\n", status));
                    retStatus = ERROR;
                }
                else {
                    f_qtbrowser.thread = thread;
                    WK_DBG(("SYSTEMUTIL_THR_Create:[%d]", status));
                }
            }
            else {
                WK_FATAL_DBG(("SYSTEMUTIL_THR_SetStack: Failed retvalue[%d]\n", status));
                retStatus = ERROR;
            }
        }
        else {
            WK_FATAL_DBG(("SYSTEMUTIL_THR_SetPriority: Failed retvalue[%d]\n", status));
            retStatus = ERROR;
        }
    }
    else {
        WK_FATAL_DBG(("Input parameter is NULL"));
        retStatus = ERROR;
    }

    WK_DBG(("retvalue:[%d]", retStatus));

    WK_EXIT_DBG();

    return retStatus;
}

static void *TaskQtBrowser(void *pdata)
{
    WK_DBG(("TaskQtBrowser: QT thread started"));

    while(TRUE) {
        WK_DBG(("BrowserApplication::getInstance()"));
        BrowserApplication *appInstance = BrowserApplication::getInstance(); 

        WK_DBG(("processMonitorThreadRegister()"));        
        processMonitorThreadRegister(WEBKIT_BROWSER_MAIN_THREAD_NAME, f_qtbrowser.thread.oThreadId);
        
        WK_DBG(("BrowserApplication::getInstance()->init()"));        
        appInstance->init();
        
        /* Control should not come here since QT is alive always */
        WK_FATAL_DBG(("QT Terminated"));
    }

    return NULL;
}

STATUS QTBrowser_Start(UBYTE *launchURL, ULONG appHandle)
{
    char *loc_launchURL;
    loc_launchURL = getenv("URL");
    
    WK_ENTRY_DBG();

    if(NULL != loc_launchURL) {
        strcpy((char *)f_qtbrowser.launchURL, loc_launchURL);
    } else {
        strcpy((char *)f_qtbrowser.launchURL, (char *)launchURL);
    }

    BrowserApplication::getInstance()->start((char *)f_qtbrowser.launchURL, appHandle);
    
    WK_EXIT_DBG();
    return OK;
}

STATUS QTBrowser_Stop(ULONG appHandle)
{
    WK_ENTRY_DBG();

    BrowserApplication::getInstance()->stop(appHandle);
    
    WK_EXIT_DBG();
    return OK;
}

STATUS QTBrowser_ShowApp(ULONG appHandle)
{
    WK_ENTRY_DBG();

    BrowserApplication::getInstance()->show(appHandle);

    WK_EXIT_DBG();
    return OK;
}

STATUS QTBrowser_HideApp(ULONG appHandle)
{
    WK_ENTRY_DBG();

    BrowserApplication::getInstance()->hide(appHandle);

    WK_EXIT_DBG();
    return OK;
}

