/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :
*  File Name           :  appmgr_cmaf.c
*  Author              :  
*  Originated          :
*
*  Description         :  Interfaces exposed for App Manager module for maintaining 
*                         cmaf app life cycle in appmgr server.
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:    $$Date:    $
*
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appmgr_rpc.h"

#include "appmgr_mutex.h"

#include "appmgrevent.h"
#include "appinfo.h"
#include "systemutil_handle.h"
#include "applist.h"
#include "systemstring.h"

#include "appmgr_client_internal.h"


#if (defined _DEBUG  || defined WIN32)
#define APPMGR_ENTRY_DBG(x)
#define APPMGR_EXIT_DBG(x)
#define APPMGR_ERROR_DBG(x)
#define APPMGR_DBG(x)
#else
#define APPMGR_ENTRY_DBG(x)	printf("\n APPMGR RPC-Server Entry :: "); printf x; printf("\n")
#define APPMGR_EXIT_DBG(x)	printf("\n APPMGR RPC-Server Exit :: "); printf x; printf("\n")
#define APPMGR_ERROR_DBG(x)	printf("\n APPMGR RPC-Server Error :: "); printf x; printf("\n")
#define APPMGR_DBG(x)    printf("\n APPMGR RPC-Server :: "); printf x; printf("\n")
#endif

/* static functions */
static STATUS priv_LaunchApplication_internal(ULONG requestId, ULONG appHandle, ApplicationInfo* appInfo);
/*Used to destroy all running External engine Apps and stop the external engine.*/
static STATUS priv_StopAllExternalEngineApps(void);

static STATUS priv_PostIPCMessage(ULONG msgId, ULONG appHandle, ApplicationInfo* appInfo, void *param);
static STATUS priv_MultiWebViewModeAppLaunch(ULONG requestId, ULONG appHandle, ApplicationInfo* appInfo, ULONG curFocusApphandle);
static STATUS priv_ExclusiveModeAppLaunch(ULONG requestId, ULONG appHandle, ApplicationInfo* appInfo, ULONG curFocusApphandle);

STATUS APPMGR_Client_AppLaunch (ULONG requestId, ULONG appHandle)
{
   return APPMGR_Server_AppLaunch(requestId,appHandle);
}


/*****************************************************************************
*
* Function Name :   APPMGR_Server_AppLaunch
* Description   :   Launches an installed application using appHandle. Current application in 
*                       focus is hidden and the requested application is launched.
*
* Parameters    :   IN : requestId - unique id for the request
*                         IN  : appHandle - Installed application handle.
* Returns       :   OK if application launch is successful, ERROR otherwise.
*
*****************************************************************************/
STATUS APPMGR_Server_AppLaunch (ULONG requestId, ULONG appHandle)
{
    STATUS status                                  = ERROR;
    ULONG curFocusApphandle                        = 0; 
    ApplicationInfo* appInfo                       = NULL;
    APPMGR_Request_Reply_Data            replyData = {0};
    
    APPMGR_DBG(("APPMGR_Server_AppLaunch with appHandle[%d] requestId[%d] ",appHandle, requestId));
    
    /* Get the AppInfo based on appHandle */
    status = APPMGR_ListGetApplication(appHandle, &appInfo);
    APPMGR_DBG(("APPMGR_Server_AppLaunch APPMGR_ListGetApplication for appHandle[%d]  ",appHandle));
    if(status == OK)
    {
        /* Get currently focused Application handle */
        status = APPMGR_GetFocusedApplication(&curFocusApphandle);
        if( status == OK )
        {
            APPMGR_DBG(("APPMGR_Server_AppLaunch got Currently focused curFocusApphandle[%d] ",curFocusApphandle));
            status = priv_ExclusiveModeAppLaunch(requestId, appHandle, appInfo, curFocusApphandle);
        }
        else
        {
            APPMGR_ERROR_DBG(("APPMGR_Server_AppLaunch failed in APPMGR_GetFocusedApplication with status[%d] ",status));
            status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGR_Server_AppLaunch failed in APPMGR_ListGetApplication for appHandle[%d] with status[%d] ",appHandle, status));
        status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
    }
    
    if(status != OK )
    {
        replyData.appHandle = appHandle;
        replyData.status = status;
        replyData.requestId = requestId;
        if(APPMGR_Internal_GetClientTag() != NULL )
        {
            APPMGR_ERROR_DBG(("APPMGR_Server_AppLaunch notifying error status[%d] for appHandle[%d] requestId[%d] ",status, appHandle, requestId));
            APPMGR_Internal_SendCMAFRequestStatus(APPMGR_Internal_GetClientTag(), APPMGR_CMAF_Launch_Request, &replyData);

        }
    }
    APPMGR_EXIT_DBG(("APPMGR_Server_AppLaunch with status[%d] for appHandle[%d] requestId[%d] ",status, appHandle, requestId));
    return status;
}
/*****************************************************************************
*
* Function Name :   APPMGR_Server_AppDestroy
* Description   :   Destroys an Hidden application using appHandle.  Currently focused application 
*                        state is not affected. 
*
* Parameters    :   IN : requestId - unique id for the request
*                          IN  : appHandle - Installed application handle.
*                          IN  : launchPrevApp - set to TRUE, to launch the previous app after destroying. 
* Returns       :   OK if application destroy is successful, ERROR otherwise.
*
*****************************************************************************/
STATUS APPMGR_Server_AppDestroy (ULONG requestId, ULONG appHandle, BOOLEAN launchPrevApp)
{
    STATUS                                    status = ERROR;
    ApplicationInfo                       *appInfo = NULL;
    ULONG                        curFocusApphandle = 0;
    APPMGR_Request_Reply_Data            replyData = {0};
    
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG(("APPMGR_Server_AppDestroy with requestId[%d] appHandle[%d] launchPrevApp[%d] ",requestId, appHandle, launchPrevApp));

    status = APPMGR_ListGetApplication(appHandle, &appInfo);

    APPMGR_DBG(("APPMGR_ListGetApplication for appHandle[%d] returns with status[%d] ",appHandle, status ));

    if(status == OK)
    {
        /* Get currently focused Application handle */
        (void)APPMGR_GetFocusedApplication(&curFocusApphandle);

        APPMGR_DBG(("APPMGR_Server_AppDestroy on apphandle[%d] appType[%d] appState[%d] curFocusApphandle[%d] status[%d] ",appHandle, appInfo->type, appInfo->appState, curFocusApphandle, status ));

        if(appHandle == APPMGR_CMAF_DEFAULT_APP_HANDLE )
        {
            APPMGR_DBG(("APPMGR_Server_AppDestroy destroying default app"));

            priv_StopAllExternalEngineApps();

            APPMGRApplicationFinished( TRUE );
        }
        else if(curFocusApphandle == appHandle && appInfo->type == APPTYPE_HTML && appInfo->appState == ApplicationStateRunning)
        {
            APP_STACK_ENTRY *stackEntry;
            APPMGR_DBG(("APPMGR_Server_AppDestroy on currently focused application, hence launching previous application launchPrevApp [%d] ",launchPrevApp));

            status = priv_PostIPCMessage(APPMGR_RPC_MSG_ID_APP_STOP, appHandle, appInfo, &launchPrevApp );

            APPMGR_Internal_Pop();

            stackEntry = APPMGR_Internal_Peek();

            if( stackEntry == NULL )
            {
                APPMGR_DBG(("APPMGR_Server_AppDestroy -> Stack entry is NULL, unable to launch the previous application " ));
            }
            else
            {
                status = APPMGR_ListGetApplication(stackEntry->appHandle, &appInfo);
                if(status == OK )
                {
                    if(appInfo->appState == ApplicationStateRunning)
                    {
                        /* appstate is ApplicationStateRunning and    ApplicationVisibilityHidden call ShowView */
                        APPMGR_DBG(("APPMGR_Server_AppDestroy apphandle[%d] in state[%d] , calls showView ", stackEntry->appHandle, appInfo->appState));
                        status = APPMGR_Server_AppShowView( stackEntry->appHandle, FALSE );
                    }
                    else
                    {
                        APPMGR_DBG(("APPMGR_Server_AppDestroy -> apphandle[%d] in state[%d] not launching the application ",stackEntry->appHandle, appInfo->appState ));
                    }
                        
                }
                else
                {
                    APPMGR_DBG(("APPMGR_Server_AppDestroy -> appInfo is null, unable to launch the previous application " ));
                }
            }
        }
        else if(appInfo->type == APPTYPE_HTML && appInfo->appState == ApplicationStateRunning)
        {
            status = priv_PostIPCMessage(APPMGR_RPC_MSG_ID_APP_STOP, appHandle, appInfo, &launchPrevApp );
        }
        else
        {
            APPMGR_ERROR_DBG(("APPMGR_Server_AppDestroy failed for curFocusApphandle[%d] apphandle[%d] appType[%d] appState[%d] status[%d]", curFocusApphandle, appHandle, appInfo->type, appInfo->appState, status ));
            status = ERROR;
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGR_Server_AppDestroy failed to retrieve appInfo for appHandle[%d] with status[%d] ",appHandle, status));
    }

    if(status != OK )
    {
        replyData.appHandle = appHandle;
        replyData.status = status;
        replyData.requestId = requestId;
        if(APPMGR_Internal_GetClientTag() != NULL )
        {
            APPMGR_ERROR_DBG(("APPMGR_Server_AppDestroy notifying error status[%d] for appHandle[%d] requestId[%d] ",status, appHandle, requestId));
            APPMGR_Internal_SendCMAFRequestStatus(APPMGR_Internal_GetClientTag(), APPMGR_CMAF_Destroy_Request, &replyData);
        }
    }
    APPMGR_EXIT_DBG((" APPMGR_Server_AppDestroy with status[%d]",status));
    UNLOCK_APPMGR_MUTEX;

    return status;

}

static STATUS priv_LaunchApplication_internal(ULONG requestId, ULONG appHandle, ApplicationInfo* appInfo)
{
    STATUS                                  status = ERROR;
    APPMGR_CONTENT_TYPE contentType                = APPMGR_CONTENT_TYPE_UNKNOWN;    
    APPMGR_APPLICATION_LAUNCH_INFO app_launch_info = {0};
    APPMGR_APP_DESTROY_PARAMS     appDestroyParams = {0};
    BOOLEAN                             launchPrev = FALSE;
    ApplicationInfo                       *defaultAppInfo = NULL;
    
    APPMGR_ENTRY_DBG(("priv_LaunchApplication_internal requestId[%d] appHandle[%d] ",requestId, appHandle));
    
    /*Store the launch app info*/
    memset(&app_launch_info, 0, sizeof(APPMGR_APPLICATION_LAUNCH_INFO));

    app_launch_info.newShowURL = APPMGRStrDup (appInfo->signallingData.transportData.startObject);
    app_launch_info.appHandle = appHandle;        

    status = APPMGRDetermineContentType (app_launch_info.newShowURL, NULL, &contentType);

    if (status == OK)
    {
        app_launch_info.appType = contentType;
        if    (contentType == APPMGR_CONTENT_TYPE_HTML) 
        {
            app_launch_info.engineType = APPMGR_ENGINE_TYPE_ADVANCED;
        }
        else
        {
            app_launch_info.engineType = APPMGR_ENGINE_TYPE_LEGACY;
        }
        
        (void)APPMGR_Internal_SetApplicationLaunchInfo(&app_launch_info);
        
#ifdef FEATURE_MULTI_PROC_SYSTEM
        IPCUtil_Message msg = {0};
        uint8_t* shm_data             = NULL;
        uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
        uint16_t url_len = 0;
        uint32_t unique_key = 0;
        USHORT msg_len = 0;
        BOOLEAN isExternal = FALSE;

        url_len = (uint16_t) strlen((const char*)app_launch_info.newShowURL);
        msg_len += sizeof(uint16_t);/*for url_len*/
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            msg_len += sizeof(uint32_t); /* for  unique key*/
        }
        else
        {
            msg_len += (url_len + 1);/*for url + space for null termination*/
        }
        msg_len += sizeof(uint16_t);/*for appType*/
        msg_len += sizeof(uint16_t);/*for engineType*/

        APPMGR_DBG(("priv_LaunchApplication_internal -> calling IPCUtil_AllocateMessage..."));
        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        *(msg.msg_id) = APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE;

        IPCUtil_SerializeUint16(&msg, url_len);
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            APPMGR_DBG(("priv_LaunchApplication_internal -> url length: %d; using shared memory", url_len));

            APPMGRRPC_GetUniqueSharedMemoryKey(&unique_key);
            /* Same shared memory is usef for ENGINE Start-UP. Hence using the FUNC-ID as ENGINE_START-UP*/
            APPMGR_SHARED_MEM_KEY_CREATE(shm_key, APPMGR_RPC_MSG_ID_ENGINE_STARTUP, (unsigned int)unique_key);
            shm_data = (UBYTE*)APPMGRRPC_AllocSharedMemory(shm_key, (uint32_t)(url_len+1));
            strcpy((char*)shm_data, (char*)app_launch_info.newShowURL);
            APPMGRRPC_FlushSharedMemory(shm_data, (uint32_t) (url_len+1));
            IPCUtil_SerializeUint32(&msg, unique_key);
        }
        else
        {
            IPCUtil_SerializeString(&msg, app_launch_info.newShowURL);
        }
        IPCUtil_SerializeUint16(&msg, contentType);
        IPCUtil_SerializeUint16(&msg, app_launch_info.engineType);

        /* Check we have an engine to handle this content type */
        APPMGR_DBG(("priv_LaunchApplication_internal -> calling APISendMsgToStartUpProc with APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE url : %s contentType : %d engineType : %d",app_launch_info.newShowURL, contentType, app_launch_info.engineType));

        isExternal = APISendMsgToStartUpProc(&msg , IPC_MSG_TYPE_SYNC);
        if(isExternal == TRUE)
        {
            /* Only unmap is done as this is ASYNC call; Start-Up process will unlink the memory. */
            if(url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
            {
                APPMGRRPC_UnmapSharedMemory(shm_key);
            }

            /*Update the state of the app as it's ASYNC msg*/
            (void)APPMGR_SetApplicationState(appHandle,ApplicationStateRunning);

            /* since async request is sent, RequestId is added to global list and in AppMgr_Launch_Application_Externally its retrieved for status notification */
            status = APPMGR_ListAddRequestId(requestId);

            APPMGR_DBG(("priv_LaunchApplication_internal added requestId[%d] into global app launch request list for appHandle[%d] with status[%d] ",requestId, appHandle, status));
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENGINE_STARTUP;

            APPMGR_DBG(("STARTUP priv_LaunchApplication_internal -> calling APISendMsgToStartUpProc with APPMGR_RPC_MSG_ID_ENGINE_STARTUP url : %s contentType : %d engineType : %d ",app_launch_info.newShowURL, contentType, app_launch_info.engineType));
            status = APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_ASYNC);
        }
        else
        {
            APPMGR_DBG(("priv_LaunchApplication_internal launching app in internal engine "));
            /* Stop all external engine apps before launching an internal engine application */
#ifdef ENGINE_COEXISTENCE_ALLOWED

            APP_STACK_ENTRY *tos = APPMGR_Internal_Peek();
            if(tos != NULL )
            {
                status = DavinciService_setClientVisibility(tos->gfx_clnt_hndl, FALSE);
                APPMGR_DBG(("priv_LaunchApplication_internal called DavinciService_setClientVisibility with gfx_clnt_hndl[%d] visiblity as FALSE return status[%d] ",tos->gfx_clnt_hndl, status));
            }
            else
            {
                APPMGR_ERROR_DBG(("priv_LaunchApplication_internal failed in peek returned NULL stack entry "));
            }
#else
            status = priv_StopAllExternalEngineApps();

            if( OK == APPMGR_ListGetApplication( APPMGR_CMAF_DEFAULT_APP_HANDLE, &defaultAppInfo ) )
            {
                priv_PostIPCMessage( APPMGR_RPC_MSG_ID_APP_STOP , APPMGR_CMAF_DEFAULT_APP_HANDLE, defaultAppInfo ,&launchPrev);
            }
            else
            {
                APPMGR_DBG(("priv_LaunchApplication_internal---> Failed to get appInfo for default application  "));
                status = ERROR;
            }

            status |= APPMGRStopEngine(NULL);

#endif
            if(status == OK )
            {
                appDestroyParams.launchPrevApp = FALSE;

                /*Start the java app using internal engine*/
                APPMGRHideComplete(appDestroyParams.appHandle, &appDestroyParams);
                /*Update the app state*/
                (void)APPMGR_SetApplicationState(appHandle,ApplicationStateRunning);
                (void)APPMGR_SetApplicationFocus(appHandle,TRUE);
            }
            else
            {
                APPMGR_ERROR_DBG(("priv_LaunchApplication_internal failed in priv_StopAllExternalEngineApps with status[%d] ",status));
            }
                
        }

        /* Free shared memory if no ASYNC Call to Start-up Process was made */
        if((isExternal == FALSE) && (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC))
        {
            APPMGRRPC_FreeSharedMemory(shm_key);
        }
        IPCUtil_FreeMessage(&msg);
#endif    
    }
    else
    {
        APPMGR_ERROR_DBG(("priv_LaunchApplication_internal failed in APPMGRDetermineContentType for URL[%p] with status[%d] ",app_launch_info.newShowURL, status));
    }
    APPMGR_EXIT_DBG(("priv_LaunchApplication_internal with status[%d] ",status));
    return status;
}
static STATUS priv_StopAllExternalEngineApps()
{
    uint32_t appsCount                               = 0;
    uint32_t iterate                               = 0;
    UBYTE *HTMLAppURL                               = NULL;
    ApplicationInfo* appInfo                       = NULL;
    STATUS status                                   = ERROR;
    ULONG  **appHandles                            = NULL;
    ULONG tmpAppHandle                             = 0;

    APPMGR_ENTRY_DBG(("priv_StopAllExternalEngineApps"));

    /*Before launching an internal engine Java App, stop all running html apps and webkit engine */
    
    appHandles = (ULONG **)APIMalloc(sizeof( ULONG *));
    if(NULL != appHandles)
    {
        status = APPMGR_ListGetAppHandles( &appsCount, appHandles );

        for(iterate=0; iterate < appsCount; iterate++)
        {
            tmpAppHandle = (*appHandles)[iterate];
            status = APPMGR_ListGetApplication( tmpAppHandle, &appInfo);
        
            if(status == OK)
            {
                APPMGR_DBG(("For iterate[%d] Application with handle[%d] is in state[%d] type[%d] ",iterate, tmpAppHandle, appInfo->appState, appInfo->type ));
                
                /* Destroy all applications in running state */
                if(appInfo->appState == ApplicationStateRunning && appInfo->type == APPTYPE_HTML)
                {
                    if(HTMLAppURL == NULL)
                    {
                        HTMLAppURL = APPMGRStrDup(appInfo->signallingData.transportData.startObject);
                    }
                    APPMGR_DBG(("priv_StopAllExternalEngineApps calls APPMGR_Server_AppDestroy with appHandle[%d] ",tmpAppHandle));
                    status = APPMGR_Server_AppDestroy(0, tmpAppHandle, FALSE);

                    if(status != OK )
                    {
                        APPMGR_ERROR_DBG(("APPMGR_Server_AppDestroy failed with status[%d] for appHandle[%d] for iterate[%d]",status, tmpAppHandle, iterate));
                        break;
                    }
                }
            }
            else
            {
                APPMGR_ERROR_DBG(("Failed in APPMGR_ListGetApplicationByIndex for iterate[%d] with status [%d] ",iterate, status));
            }
        }
        if( *appHandles )
        {
            APIFree(*appHandles);
        }
        APIFree(appHandles);
    }
    else
    {
        APPMGR_DBG(("priv_StopAllExternalEngineApps ---> Unable to allocate memory "));
    }
    APPMGR_EXIT_DBG(("priv_StopAllExternalEngineApps with status[%d] ",status));
    return status;

}
static STATUS priv_PostIPCMessage(ULONG msgId, ULONG appHandle, ApplicationInfo* appInfo, void *param)
{
    IPCUtil_Message msg = {0};
    USHORT msg_len = 0;
    STATUS status = ERROR;
    switch(msgId)
    {
        case APPMGR_RPC_MSG_ID_APP_STOP:
        {
            BOOLEAN launchPrevApp = *((BOOLEAN*)param);
            msg_len += sizeof(ULONG);    /* appHandle */
            msg_len += sizeof(BOOLEAN); /* launchPrevApp */
            
            APPMGR_DBG(("priv_PostIPCMessage APPMGR_RPC_MSG_ID_APP_STOP -> calling IPCUtil_AllocateMessage..."));
            IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
            
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_STOP;
            APPMGR_DBG(("priv_PostIPCMessage -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_STOP... appHandle[%d] state[%d]",appHandle, appInfo->appState));
            
            IPCUtil_SerializeUint32(&msg, appHandle);
            IPCUtil_SerializeUint32(&msg, launchPrevApp);
            
            if(ApplicationStateStopped != appInfo->appState)
            {
                status = APISendMsgToClient(appInfo->ipcClientHandle, &msg, IPC_MSG_TYPE_SYNC);
            }
            else
            {
                APPMGR_DBG(("priv_PostIPCMessage not sending stop request as app already in stopped state "));
                status = OK;
            }

            APPMGR_DBG(("APISendMsgToClient STOP request returns with status[%d] appHandle[%d] launchPrevApp[%d] ",status, appHandle, launchPrevApp));
            if(status == OK )
            {
                (void)APPMGR_SetApplicationState(appHandle, ApplicationStateStopped);
                (void)APPMGR_SetApplicationFocus(appHandle, FALSE );
                
                
                /*In CMAF Davinci Client is created and terminated only once, following takes care of the logic  */
                status = AppMgr_TerminateDavinciClient( appInfo->gfx_clnt_hndl,FALSE );
                APPMGR_ERROR_DBG(("priv_PostIPCMessage calls AppMgr_TerminateDavinciClient returns with status[%d] gfx_clnt_hndl[%d] appHandle[%d] ",status, appInfo->gfx_clnt_hndl, appHandle));
            }
            else
            {
                APPMGR_ERROR_DBG(("priv_PostIPCMessage failed to APISendMsgToClient returns with status[%d] ipcClientHandle[%d] ",status, appInfo->ipcClientHandle));
            }
            IPCUtil_FreeMessage(&msg);
        }
        break;
        default:
            break;
    }
    return status;
}
#ifdef FEATURE_VWS_SUPPORT
ApplicationInfo* APPMGR_Internal_getCachedAppInfo(APPMGR_ApplicationHandle appHandle)
{
    ApplicationInfo *appInfo = NULL;
    APPMGR_ENTRY_DBG(("getCachedAppClientInfo"));

    APPMGR_ListGetApplication(appHandle, &appInfo);

    APPMGR_EXIT_DBG(("getCachedAppClientInfo"));
    return appInfo;
}
#else   /*FEATURE_VWS_SUPPORT*/
void APPMGR_Internal_SendCMAFRequestStatus(void *appTag, APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *replyData)
{
    IPCUtil_Message                            msg = {0};
    USHORT                                 msg_len = 0;
    STATUS                                    status = ERROR;    


    APPMGR_ENTRY_DBG(("APPMGR_Internal_SendCMAFRequestStatus with appTag[%p] cmaf_req_type[%d] replyData[%p]",appTag, cmaf_req_type, replyData));
    if(appTag != NULL && replyData != NULL )
    {
        msg_len += sizeof(ULONG);    /* cmaf_req_type */
        msg_len += sizeof(ULONG);    /* requestId */
        msg_len += sizeof(ULONG);    /* appHandle */
        msg_len += sizeof(ULONG);   /* cmaf_req_status  */
        
        
        APPMGR_DBG(("APPMGR_Internal_SendCMAFRequestStatus -> calling IPCUtil_AllocateMessage..."));
        IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));                
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS;
        
        IPCUtil_SerializeUint32(&msg, cmaf_req_type);
        IPCUtil_SerializeUint32(&msg, replyData->requestId);
        IPCUtil_SerializeUint32(&msg, replyData->appHandle);
        IPCUtil_SerializeUint32(&msg, replyData->status);
        
        APPMGR_DBG(("APPMGR_Internal_SendCMAFRequestStatus -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS... with requestId[%d] cmaf_req_type[%d] appHandle[%d] cmaf_req_status[%d] ",replyData->requestId, cmaf_req_type, replyData->appHandle, replyData->status));
        
        status = APISendMsgToClient(appTag, &msg, IPC_MSG_TYPE_SYNC);
        if(status != OK)
        {
            APPMGR_ERROR_DBG(("APPMGR_Internal_SendCMAFRequestStatus failed in APISendMsgToClient with status[%d] for appTag[%d] requestId[%d] cmaf_req_type[%d] appHandle[%d] cmaf_req_status[%d]",status, appTag, replyData->requestId, cmaf_req_type, replyData->appHandle, replyData->status));
        }
        IPCUtil_FreeMessage(&msg);
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGR_Internal_SendCMAFRequestStatus failed invalid params appTag[%p] replyData[%p] cmaf_req_type[%d] ",appTag, replyData, cmaf_req_type ));
    }
    APPMGR_EXIT_DBG(("APPMGR_Internal_SendCMAFRequestStatus with status[%d]",status));

}
#endif /*FEATURE_VWS_SUPPORT */

STATUS APPMGRApplicationLaunchHandler(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    APPMGR_APP_LAUNCH_PARAM *app_launch_param = (APPMGR_APP_LAUNCH_PARAM*)payload;

    APPMGR_ENTRY_DBG(("APPMGRApplicationLaunchHandler"));

    if( app_launch_param == NULL )
    {
        APPMGR_DBG(("APPMGRApplicationLaunchHandler Payload received as NULL  "));
    }
    else
    {
        status = APPMGR_Server_AppLaunch(app_launch_param->requestId, app_launch_param->appHandle);
        APPMGR_DBG(("APPMGRApplicationLaunchHandler APPMGR_Server_AppLaunch for apphandle[%d] requestid[%d] exits with status[%d] ",app_launch_param->appHandle, app_launch_param->requestId, status));
    }
    
    APPMGR_EXIT_DBG(("APPMGRApplicationLaunchHandler"));

    return status;
}


STATUS  APPMGR_Server_AppHideView( ULONG appHandle, BOOLEAN showPrevious )
{
    STATUS              status      = ERROR;
    ApplicationState    state       = 0;
    ApplicationInfo     *appInfo    = NULL;

    APPMGR_DBG(("  APPMGR_Server_AppHideView with appHandle [%d] and showPrevious [%d] ", appHandle, showPrevious ));

    status = APPMGR_GetApplicationState( appHandle, &state );

    if( status != OK )
    {
        APPMGR_DBG((" APPMGR_Server_AppHideView -> Failed to get application state - status = %d appHandle [%d] ", status,appHandle));
    }

    else
    {

        /* Checking for the default application. If HideView is for default application, and build is non-coexistence,
         * This application should be destroyed along with all other hidden applications.
         * This code should be under non-coexistence FD 
         */
        if( appHandle == APPMGR_CMAF_DEFAULT_APP_HANDLE && showPrevious == TRUE )
        {
            priv_StopAllExternalEngineApps();

            status = APPMGRApplicationFinished( TRUE );
            
            APPMGR_DBG((" Returned from APPMGRApplicationFinished [%d]...", status));
            if( OK != status )
            {
                APPMGR_DBG((" APPMGR_Server_AppHideView -> Failed to Destroy the default application - status = %d ", status));
            }
        }
        
        /* Find if the application is in Running state and currently in focus */
        else if( APPMGR_Application_HasFocus( appHandle ) && ( state == ApplicationStateRunning ) )
        {
            IPCUtil_Message msg = {0};
            
            /* Get the Application Info */
            status = APPMGR_ListGetApplication( appHandle, &appInfo );
            
            if( ( status == OK )&& ( appInfo != NULL ) )
            {
                APPMGR_DBG((" APPMGR_Server_AppHideView -> calling IPCUtil_AllocateMessage..."));
    
                IPCUtil_AllocateMessage( &msg, sizeof(APPMGR_ApplicationHandle), sizeof( LONG ) );

                *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_HIDE_VIEW;

                IPCUtil_SerializeUint32( &msg, appHandle );

                AppMgr_Internal_GetSystemInputResolution(&appInfo->resolution);

                APPMGR_DBG((" APPMGR_Server_AppHideView -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_HIDE_VIEW..." ));
                
                status = APISendMsgToClient( appInfo->ipcClientHandle, &msg, IPC_MSG_TYPE_SYNC );
                if( OK == status )
                {
                    STATUS ipcStatus = ERROR;
                    UBYTE *outArgs = NULL;
                    outArgs = IPCUtil_GetOutBuffer(&msg);
                    outArgs = (uint8_t *) IPCUtil_DeserializeUint32(outArgs, &ipcStatus);
                    IPCUtil_FreeMessage(&msg);

                    if( ipcStatus == OK )
                    {
                        APPMGR_DBG((" APPMGR_Server_AppHideView -> Application is hidden, updating the states..." ));
                        
                        status = APPMGR_SetApplicationFocus( appHandle, FALSE );

                        status = APPMGR_SetApplicationVisibility( appHandle, ApplicationVisibilityHidden );

                        IPCUtil_FreeMessage( &msg );

                        if( showPrevious )
                        {
                            APP_STACK_ENTRY *stackEntry;

                            APPMGR_Internal_Pop();

                            stackEntry = APPMGR_Internal_Peek();
                            if( stackEntry == NULL )
                            {
                                APPMGR_DBG((" APPMGR_Server_AppHideView -> Stack entry is NULL, unable to launch the previous application " ));
                            }
                            else
                            {
                                status = APPMGR_Server_AppShowView( stackEntry->appHandle, FALSE );
                            }
                        }

                    } /* ipcStatus == OK */
                    else
                    {
                        APPMGR_DBG((" APPMGR_Server_AppHideView -> APPMGR_RPC_MSG_ID_APP_HIDE_VIEW SYNC failed..." ));
                    }

                } /* status == OK */

            }
            else
            {
                APPMGR_DBG((" APPMGR_Server_AppHideView -> Unbale to get the application info for the given app handle " ));    
                status = ERROR;
            }
        }
        else
        {
            APPMGR_DBG((" APPMGR_Server_AppHideView -> Given Application is not currently in focus " ));
            status = ERROR;
        }
    }
    

    APPMGR_EXIT_DBG(("  APPMGR_Server_AppHideView [%d]", status));
    
    return status;
}


STATUS APPMGR_Server_AppShowView( ULONG appHandle, BOOLEAN stack )
{
    STATUS              status      = ERROR;
    ApplicationState    state       = 0;
    ApplicationInfo     *appInfo    = NULL;
    ApplicationInfo *defaultAppInfo = NULL;
    BOOLEAN              launchPrev = FALSE;
    APP_STACK_ENTRY stack_entry     = {0};


    APPMGR_APP_DESTROY_PARAMS     appDestroyParams = {0};
    
    APPMGR_DBG((" APPMGR_Server_AppShowView with appHandle [%d] stack[%d]   ",appHandle, stack));

    status = APPMGR_GetApplicationState( appHandle, &state );
    
    if( OK != status )
    {
        APPMGR_DBG(("APPMGR_Server_AppShowView -> Failed to get the application state for appHandle [%d]",appHandle ));
    }
    else
    {
        if( !APPMGR_Application_HasFocus( appHandle ) && ( state == ApplicationStateRunning ) )
        {

            IPCUtil_Message msg = {0};

            /* Get the Application Info */
            status = APPMGR_ListGetApplication( appHandle, &appInfo );

            if( ( OK == status ) && ( appInfo != NULL ) )
            {

                APPMGR_DBG(("APPMGR_Server_AppShowView -> calling IPCUtil_AllocateMessage..."));

                IPCUtil_AllocateMessage( &msg, sizeof( APPMGR_ApplicationHandle ), sizeof( LONG ) );

                *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_SHOW_VIEW;

                IPCUtil_SerializeUint32( &msg, appHandle );

                AppMgr_Internal_SetSystemInputResolution(appInfo->resolution);

                status = APISendMsgToClient( appInfo->ipcClientHandle, &msg, IPC_MSG_TYPE_SYNC );
                if( status == OK )
                {
                    STATUS ipcStatus = ERROR;
                    UBYTE *outArgs = NULL;
                    
                    outArgs = IPCUtil_GetOutBuffer(&msg);
                    outArgs = (uint8_t *) IPCUtil_DeserializeUint32(outArgs, &ipcStatus);
                    IPCUtil_FreeMessage(&msg);

                    if( ipcStatus == OK )
                    {
                        if( stack )
                        {
                            stack_entry.externalEngine = appInfo->externalEngine;
                            stack_entry.tag.tag = appInfo->ipcClientHandle;
                            stack_entry.szURL = appInfo->signallingData.transportData.startObject ;
                            stack_entry.appName = NULL;
                            stack_entry.appType = appInfo->type;
                            stack_entry.engineType = APPMGR_ENGINE_TYPE_ADVANCED;

                            stack_entry.gfx_clnt_hndl = appInfo->gfx_clnt_hndl;
                            stack_entry.appHandle= appHandle;
                            stack_entry.resolution = appInfo->resolution;

                            APPMGR_Internal_Push( &stack_entry );

                        }

                        APPMGR_SetApplicationFocus( appHandle, TRUE );

                        APPMGR_SetApplicationVisibility( appHandle, ApplicationVisibilityShown );

                        status = OK;

                    }
                    else
                    {
                        APPMGR_DBG(("APPMGR_Server_AppShowView -> SYNC operation failed " ));    
                        status = ERROR;
                    }

                }

            }
            else
            {
                APPMGR_DBG(("APPMGR_Server_AppShowView -> Unbale to get the application info for the given app handle " ));    
                status = ERROR;
            }

        }
        else
        {
            APPMGR_DBG(("APPMGR_Server_AppShowView -> Given Application is already in focus appHandle[%d] state[%d] ",appHandle,state ));
            status = ERROR;
        }

    }

    APPMGR_EXIT_DBG((" APPMGR_Server_AppShowView "));
    
    return status;
}


STATUS APPMGR_Internal_KillEngine( void )
{
    STATUS              status          = ERROR;
    SHORT               stackLen        = -1;
    IPCUtil_Message     msg = {0};
    USHORT              msg_len = 0;
    ApplicationInfo     *appInfo = NULL;

    APPMGR_DBG(("APPMGR_Internal_KillEngine"));
    
    priv_StopAllExternalEngineApps();
    
    APPMGR_DBG((" APPMGR_Internal_KillEngine calling destroy on default application "));
    msg_len += sizeof(ULONG);    /* appHandle */
    msg_len += sizeof(BOOLEAN); /* launchPrevApp */
    
    APPMGR_DBG(("APPMGR_Internal_KillEngine -> calling IPCUtil_AllocateMessage..."));
    IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
    
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_STOP;
    APPMGR_DBG(("APPMGR_Internal_KillEngine -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_STOP..."));
    
    IPCUtil_SerializeUint32(&msg, APPMGR_CMAF_DEFAULT_APP_HANDLE );
    IPCUtil_SerializeUint32(&msg, FALSE);

    APPMGR_ListGetApplication( APPMGR_CMAF_DEFAULT_APP_HANDLE, &appInfo );
    if(ApplicationStateStopped != appInfo->appState)
    {
        status = APISendMsgToClient(appInfo->ipcClientHandle, &msg, IPC_MSG_TYPE_SYNC);
    }
    else
    {
        APPMGR_DBG(("APPMGR_Internal_KillEngine not sending stop request on default app as its already in stopped state "));
        status = OK;
    }
    

    if(status == OK )
    {
        (void)APPMGR_SetApplicationState( APPMGR_CMAF_DEFAULT_APP_HANDLE, ApplicationStateStopped);
        (void)APPMGR_SetApplicationFocus( APPMGR_CMAF_DEFAULT_APP_HANDLE, FALSE );

        /* In CMAF Davinci Client is created and terminated only once, following takes care of the logic  */
        status = AppMgr_TerminateDavinciClient( appInfo->gfx_clnt_hndl, FALSE);
        APPMGR_DBG(("APPMGR_Internal_KillEngine calls AppMgr_TerminateDavinciClient returns with status[%d] gfx_clnt_hndl[%d]  ",status, appInfo->gfx_clnt_hndl));
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGR_Internal_KillEngine failed to APISendMsgToClient returns with status[%d] ipcClientHandle[%d] ",status, appInfo->ipcClientHandle));
    }
    IPCUtil_FreeMessage(&msg);

    stackLen = APPMGR_Internal_GetAppStackDepth();
    APPMGR_DBG(("APPMGR_Internal_KillEngine got stackLen[%d] ",stackLen));
    while( stackLen != 0 )
    {
        APPMGR_Internal_Pop();
        stackLen--;
    }
    APPMGR_DBG(("APPMGR_Internal_KillEngine calling  APPMGRStopEngine"));
    APPMGRStopEngine( NULL );
    
    APPMGR_DBG(("APPMGR_Internal_KillEngine with status[%d]",status));
    return status;

}
static STATUS priv_MultiWebViewModeAppLaunch(ULONG requestId, ULONG appHandle, ApplicationInfo* appInfo, ULONG curFocusApphandle)
{
    STATUS status                                  = ERROR;
    BOOLEAN spaceInStack                           = FALSE;


    /* Call HideView on currently focused Apphandle*/
    status =   APPMGR_Server_AppHideView(curFocusApphandle, FALSE);
    if(status == OK )
    {
        /* Check we have space on the app stack */
        spaceInStack = APPMGRSpaceOnApplicationStack();
        if( spaceInStack )
        {
            APPMGR_DBG(("priv_MultiWebViewModeAppLaunch appHandle[%d] is in state[%d] ",appHandle, appInfo->appState));
            
            if(appInfo->appState == ApplicationStateStopped)
            {
                APPMGR_DBG(("priv_MultiWebViewModeAppLaunch launching appHandle[%d] ",appHandle));
                status = priv_LaunchApplication_internal(requestId, appHandle, appInfo);
                APPMGR_DBG(("priv_LaunchApplication_internal returns with status[%d] for requestId[%d] apphandle[%d] ",status, requestId, appHandle));
            }
            else if (appInfo->appState == ApplicationStateRunning)
            {
                /* appstate is ApplicationStateRunning and      ApplicationVisibilityHidden call ShowView */
                APPMGR_DBG(("priv_MultiWebViewModeAppLaunch apphandle[%d] in state[%d] , calls showView ", appHandle, appInfo->appState));
                APPMGR_Server_AppShowView( appHandle, TRUE );
            }
            else
            {
                APPMGR_ERROR_DBG(("priv_MultiWebViewModeAppLaunch failed to launch appHandle[%d] in state[%d] ",appHandle,appInfo->appState));
                status = APPMGR_CLIENT_STATUS_INVALID_APPSTATE;
            }
        }
        else
        {
            APPMGR_ERROR_DBG(("priv_MultiWebViewModeAppLaunch failed due to spaceInStack[%d] or error in Hiding Current appHandle[%d] with status[%d] ",spaceInStack, curFocusApphandle, status));
            status = ERROR;
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("priv_MultiWebViewModeAppLaunch failed in Hiding the currently focused apphandle[%d] with status[%d] ",curFocusApphandle,status));
    }
    return status;

}
static STATUS priv_ExclusiveModeAppLaunch(ULONG requestId, ULONG appHandle, ApplicationInfo* appInfo, ULONG curFocusApphandle)
{
    STATUS status                                  = ERROR;
    APPMGR_CONTENT_TYPE contentType                = APPMGR_CONTENT_TYPE_UNKNOWN;
    APPMGR_APPLICATION_LAUNCH_INFO app_launch_info = {0};
    BOOLEAN                             launchPrev = TRUE;
    ApplicationInfo* curAppInfo                    = NULL;
    BOOLEAN spaceInStack                           = FALSE;
    
    do
    {
       /* Check we have space on the app stack */
       spaceInStack = APPMGRSpaceOnApplicationStack();
       
       if( !spaceInStack )
       {
          APPMGR_ERROR_DBG(("priv_ExclusiveModeAppLaunch failed as no space in stack "));
          status = ERROR;
          break;
       }
       APPMGR_DBG(("priv_ExclusiveModeAppLaunch appHandle[%d] is in state[%d] ",appHandle, appInfo->appState));
       
       if(appInfo->appState != ApplicationStateStopped)
       {
      
          APPMGR_ERROR_DBG(("priv_ExclusiveModeAppLaunch failed as appHandle[%d] is not in stopped state with state[%d] ",appHandle, appInfo->appState));
          status = APPMGR_CLIENT_STATUS_INVALID_APPSTATE;
          break;
       }
       
       status = APPMGR_ListGetApplication(curFocusApphandle, &curAppInfo);
       if(status != OK)
       {
          APPMGR_ERROR_DBG(("priv_ExclusiveModeAppLaunch failed as no appInfo for currently focused appHandle[%d] ret status[%d] ",curFocusApphandle,status));
          status = ERROR;
          break;
       }
       if(curAppInfo->appState != ApplicationStateRunning)
       {
      
          APPMGR_ERROR_DBG(("priv_ExclusiveModeAppLaunch failed as current appHandle[%d] is not in running state with state[%d] ",curFocusApphandle, curAppInfo->appState));
          status = ERROR;
          break;
       }
       /*Store the launch app info*/
       memset(&app_launch_info, 0, sizeof(APPMGR_APPLICATION_LAUNCH_INFO));
       
       app_launch_info.newShowURL = APPMGRStrDup (appInfo->signallingData.transportData.startObject);
       app_launch_info.appHandle = appHandle;
       
       status = APPMGRDetermineContentType (app_launch_info.newShowURL, NULL, &contentType);
       if(status != OK)
       {
       
          APPMGR_ERROR_DBG(("priv_ExclusiveModeAppLaunch failed in content type for URL[%s] status[%d] ",app_launch_info.newShowURL,status));
          status = ERROR;
          break;
       }
      
       app_launch_info.appType = contentType;
       if(contentType == APPMGR_CONTENT_TYPE_HTML) 
       {
           app_launch_info.engineType = APPMGR_ENGINE_TYPE_ADVANCED;
       }
       else
       {
           app_launch_info.engineType = APPMGR_ENGINE_TYPE_LEGACY;
       }
       APPMGR_DBG(("priv_ExclusiveModeAppLaunch found content type as [%d] enginetype[%d]  ",app_launch_info.appType, app_launch_info.engineType));
    
      (void)APPMGR_Internal_SetApplicationLaunchInfo(&app_launch_info);
    
       /* Add the requestId to list, after current app is killed; on HideComplete, launch status is notified */
       APPMGR_ListAddRequestId(requestId);
       
       status = priv_PostIPCMessage( APPMGR_RPC_MSG_ID_APP_STOP , curFocusApphandle, curAppInfo ,&launchPrev);
       
       if(status != OK)
       {
          APPMGR_ERROR_DBG(("priv_ExclusiveModeAppLaunch failed in stopping current apphandle[%d] ret status[%d] ",curFocusApphandle,status));
          status = ERROR;
          break;
       }
    }while(0);
    return status;

}
STATUS APPMGR_Client_AppList(APPMGR_ApplicationHandle *application_array, ULONG *nb_applications)
{
    STATUS status                                  = ERROR;
    ULONG  **appHandles                            = NULL;
    ULONG appsCount                             = 0;
    ULONG ii                                       = 0;
    APPMGR_ENTRY_DBG(("APPMGR_Client_AppList"));
    if(application_array == NULL || nb_applications == NULL || *nb_applications == 0)
    {
        APPMGR_ERROR_DBG(("APPMGR_Client_AppList Invalid parameter"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
    }
    else
    {
        appHandles = (ULONG **)APIMalloc(sizeof( ULONG *));
        if(NULL != appHandles)
        {
        	status = APPMGR_ListGetAppHandles( &appsCount, appHandles );
        	APPMGR_DBG(("APPMGR_Client_AppList-->appsCount = %d , status = %d \n", appsCount, status));
            if(appsCount > 0 )
            {
                if(*nb_applications > APPMGR_LIST_MAX_APPLICATIONS)
                {
                    APPMGR_DBG(("re-setting nb_applications value to %d",APPMGR_LIST_MAX_APPLICATIONS));
                    *nb_applications = APPMGR_LIST_MAX_APPLICATIONS;
                }
                if(*nb_applications > appsCount)
                {
                    APPMGR_DBG(("re-setting nb_applications value to %d",appsCount));
                    *nb_applications = appsCount;
                }
                for (ii = 0U; ii < *nb_applications; ii++)
                {
                    application_array[ii] = (*appHandles)[ii];
                }
            }
            else
            {
                *nb_applications = 0; /*No need of checking last error code here, APPMGR_ListGetAppHandles() will do it.*/
            }
            if( *appHandles )
            {
                APIFree(*appHandles);
            }
            APIFree(appHandles);
        }
        else
        {
            APPMGR_ERROR_DBG(("APPMGR_Client_AppList ---> Unable to allocate memory "));
        }
    }
    APPMGR_EXIT_DBG(("APPMGR_Client_AppList"));
    return status;
}


