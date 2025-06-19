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
*  File Name           :  appmgr_cmaf_spf.c
*  Author              :  
*  Originated          :
*
*  Description         :  Interfaces exposed from App Manager module for
*                         cmaf app life cycle to single process clients.
*                         (Netfront Browser)
*
*                      :
*
* API prototype and description available at MHC_ENGINES/interactiveheaders/appmgr.h
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:    $$Date:    $
*
******************************************************************************/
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
#include "apiofs.h"
#include "apiinit.h"
#include "api_ieng.h"
#include "apiscrmn.h"
#include "apigui32.h"
#include "davinciapi_type.h"
#include "api_dvci.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>


#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemstring.h"
#include "systemutil_handle.h"
#include "systemutil_dlist.h"

#include "appmgr_client_internal.h"
#include "applist.h"
#include "appinfo.h"



#ifdef DEBUG
#define APPMGR_ENTRY_DBG(x)    printf("\n APPMGR CMAF SPF Entry :: "); printf x; printf("\n")
#define APPMGR_EXIT_DBG(x)    printf("\n APPMGR CMAF SPF Exit :: "); printf x; printf("\n")
#define APPMGR_ERROR_DBG(x)    printf("\n APPMGR CMAF SPF Error :: "); printf x; printf("\n")
#define APPMGR_DBG(x)    printf("\n APPMGR CMAF SPF :: "); printf x; printf("\n")
#else
#define APPMGR_ENTRY_DBG(x)
#define APPMGR_EXIT_DBG(x)
#define APPMGR_ERROR_DBG(x)
#define APPMGR_DBG(x)
#endif





STATUS APPMGR_Client_AppLaunch (ULONG requestId, ULONG appHandle)
{
    STATUS status                                  = ERROR;
    ApplicationInfo* appInfo                       = NULL;
    APPMGR_Request_Reply_Data            replyData = {0};
    BOOLEAN spaceInStack                           = FALSE;
    APPMGR_APPLICATION_LAUNCH_INFO app_launch_info = {0};
    APPMGR_CONTENT_TYPE contentType                = APPMGR_CONTENT_TYPE_UNKNOWN;
    APPMGR_CMAF_Request_Type         cmaf_req_type = APPMGR_CMAF_Invalid_Request;
    APP_STACK_ENTRY                           *tos = NULL;
    APPMGR_APP_HIDE_PARAMS appHideParams           = {0};
    APPMGR_ENTRY_DBG(("APPMGR_Client_AppLaunch"));
    
    /* Get the AppInfo based on appHandle */
    status = APPMGR_ListGetApplication(appHandle, &appInfo);
    APPMGR_DBG(("APPMGR_Client_AppLaunch APPMGR_ListGetApplication for appHandle[%d]  ",appHandle));
    if(status == OK)
    {
        /* Check we have space on the app stack */
        spaceInStack = APPMGRSpaceOnApplicationStack();
        if( spaceInStack )
        {
            if(appInfo->appState == ApplicationStateStopped && appInfo->downLoadState == DOWNLOAD_FINISHED)
            {
                
                /*Store the launch app info*/
                memset(&app_launch_info, 0, sizeof(APPMGR_APPLICATION_LAUNCH_INFO));
                
                app_launch_info.newShowURL = APPMGRStrDup (appInfo->signallingData.transportData.startObject);
                app_launch_info.appHandle = appHandle;
                app_launch_info.nextApplicationName = NULL;
                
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
                    /* Store the new appinfo to be started after killing the current application */
                    (void)APPMGR_Internal_SetApplicationLaunchInfo(&app_launch_info);

                    APPMGR_DBG(("APPMGR_Client_AppLaunch found content type as [%d] enginetype[%d]  ",app_launch_info.appType, app_launch_info.engineType));
                    appHideParams.requestId = 0;
                    appHideParams.appHandle = 0;
                    appHideParams.popStack = 0;
                    
                    tos = APPMGR_Internal_Peek();
                    if (tos != NULL)
                    {
                        appHideParams.appHandle = tos->appHandle;
                        
                        /* Add the requestId to list, after current app is killed; on HideComplete, launch status is notified */
                        APPMGR_ListAddRequestId(requestId);
                        
                        APPMGR_DBG(("APPMGR_Client_AppLaunch sent APPMGR_EV_APPLICATION_HIDE event with requestId[%d] appHandle[%d] popStack[%d] ",appHideParams.requestId, appHideParams.appHandle, appHideParams.popStack));
                        APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_HIDE, (void *)&appHideParams, sizeof(APPMGR_APP_HIDE_PARAMS));
                    }
                    else
                    {
                        APPMGR_ERROR_DBG(("APPMGR_Client_AppLaunch failed to find current app in stack "));
                        status = ERROR;
                    }
                }
                else
                {
                    APPMGR_ERROR_DBG(("APPMGR_Client_AppLaunch failed to find the content type "));
                    status = APPMGR_CLIENT_STATUS_INVALID_APPTYPE;
                }
            }
            else
            {
                APPMGR_ERROR_DBG(("APPMGR_Client_AppLaunch failed as application in state[%d] and downLoadState[%d]  ", appInfo->appState, appInfo->downLoadState));
                status = APPMGR_CLIENT_STATUS_INVALID_APPSTATE;
            }
        }
        else
        {
            APPMGR_ERROR_DBG(("APPMGR_Client_AppLaunch failed as no space left in stack "));
            status = ERROR;
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGR_Client_AppLaunch failed as appHandle is invalid "));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
    }

    if(status != OK)
    {
        cmaf_req_type = APPMGR_CMAF_Launch_Request;
        replyData.requestId = requestId;
        replyData.appHandle = appHandle;
        replyData.status = status;
        APPMGR_Internal_SendCMAFRequestStatus(NULL, cmaf_req_type, &replyData);
    }
    APPMGR_EXIT_DBG(("APPMGR_Client_AppLaunch"));

    return status;
}

STATUS APPMGR_Client_AppDestroy (ULONG requestId, ULONG appHandle)
{
    STATUS status                                  = ERROR;
    ApplicationInfo* appInfo                       = NULL;
    APPMGR_CMAF_Request_Type         cmaf_req_type = APPMGR_CMAF_Invalid_Request;
    APPMGR_Request_Reply_Data            replyData = {0};
    APPMGR_APP_HIDE_PARAMS appHideParams           = {0};

    
    APPMGR_ENTRY_DBG(("APPMGR_Client_AppDestroy"));
    
    /* Get the AppInfo based on appHandle */
    status = APPMGR_ListGetApplication(appHandle, &appInfo);
    APPMGR_DBG(("APPMGR_Client_AppDestroy APPMGR_ListGetApplication for appHandle[%d] requestId [%d]  ",appHandle, requestId));
    if(status == OK)
    {
        /* Check for application currently in Running state*/
        if(appInfo->appState == ApplicationStateRunning)
        {
            /* Hide the current app */
            appHideParams.requestId = requestId;
            appHideParams.appHandle = appHandle;
            appHideParams.popStack = 1;
            APPMGR_DBG(("APPMGR_Client_AppDestroy sent APPMGR_EV_APPLICATION_HIDE event with requestId[%d] appHandle[%d] popStack[%d] ",appHideParams.requestId, appHideParams.appHandle, appHideParams.popStack));
            APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_HIDE, (void *)&appHideParams, sizeof(APPMGR_APP_HIDE_PARAMS));

        }
        else
        {
            APPMGR_ERROR_DBG(("APPMGR_Client_AppDestroy failed as application is not in Running state CurrentState[%d] ",appInfo->appState));
            status = ERROR;
        }
    
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGR_Client_AppDestroy received appHandle is invalid -- Kill current active app and launch previous app"));
        status = APPMGRApplicationFinished(0);
    }

    
    if(status != OK)
    {
        cmaf_req_type = APPMGR_CMAF_Destroy_Request;
        replyData.requestId = requestId;
        replyData.appHandle = appHandle;
        replyData.status = status;
        APPMGR_ERROR_DBG(("APPMGR_Client_AppDestroy failed with status [%d] notify for requestId[%d] ",status, requestId));
        APPMGR_Internal_SendCMAFRequestStatus(NULL, cmaf_req_type, &replyData);
    }
    
    APPMGR_EXIT_DBG(("APPMGR_Client_AppDestroy"));
    return status;

}

STATUS APPMGR_Client_AppList(APPMGR_ApplicationHandle *application_array, ULONG *nb_applications)
{
    STATUS status                                  = ERROR;
    ULONG  **appHandles                            = NULL;
    uint32_t appsCount                             = 0;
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

STATUS APPMGR_Client_AppGetRuntimeInfo(APPMGR_ApplicationHandle application_handle, APPMGR_ApplicationRuntimeInfo*  application_info)
{
    STATUS status                                  = ERROR;

    APPMGR_ENTRY_DBG(("APPMGR_Client_AppGetRuntimeInfo"));
    if(application_info != NULL)
    {
        status = APPMGR_Internal_AppGetRuntimeInfo(application_handle, application_info );
        APPMGR_DBG(("In APPMGR_Client_AppGetRuntimeInfo returns with status %d from internal AppGetRuntimeInfo ",status));
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGR_Client_AppGetRuntimeInfo failed on null param "));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
    }

    
    APPMGR_EXIT_DBG(("APPMGR_Client_AppGetRuntimeInfo"));
    return status;
}


ApplicationInfo* APPMGR_Internal_getCachedAppInfo(APPMGR_ApplicationHandle appHandle)
{
    ApplicationInfo *appInfo = NULL;
    APPMGR_ENTRY_DBG(("getCachedAppClientInfo"));

    APPMGR_ListGetApplication(appHandle, &appInfo);

    APPMGR_EXIT_DBG(("getCachedAppClientInfo"));
    return appInfo;
}

void APPMGR_Internal_notifyClient(STATUS status, ApplicationInfo* installedApp, ULONG requestId, 
										ULONG appHandle)
{
    APPMGR_CMAF_Request_Type cmaf_req_type = APPMGR_CMAF_Invalid_Request;
    APPMGR_Request_Reply_Data replyData = {0};
    
    APPMGR_ENTRY_DBG(("APPMGR_Internal_notifyClient"));

    cmaf_req_type = APPMGR_RPC_MSG_ID_APPLICATION_INSTALL_RESPONSE; 
    replyData.requestId = requestId;
    replyData.status = status;

	if(OK == status)
	{
	   replyData.appHandle = appHandle;
	}
	else
	{
	   replyData.appHandle = 0U; 
	}

    APPMGR_Internal_SendCMAFRequestStatus(NULL, cmaf_req_type, &replyData);
    APPMGR_EXIT_DBG(("APPMGR_Internal_notifyClient"));
}



