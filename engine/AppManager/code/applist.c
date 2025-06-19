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
*  File Name           :  applist.c
*  Author              :  Venkata Narni
*  Originated          :
*
*  Description         :  Interfaces exposed for App Manager module for maintaining 
*                         app list.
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


#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"

#include "api_cmm.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
/* For prototype of debugmessage() */
#include "applog.h"

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_dlist.h"
#include "appinfo.h"
#include "applist.h"
#include "datasource.h"
#include "appmgr_client_internal.h"


#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)  APPMGR_APPMGR_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif

#ifdef UNITTEST
    #define APPMGR_DBG(params) printf("\n APPLIST ::  ");printf params; printf( "\n" );
#endif

#ifdef FEATURE_MULTI_PROC_SYSTEM
#define IGNORE_DEFAULT_APP
#endif



/* Golbal list to hold all the application info that are installed */
static SYSTEMUTIL_DLIST_List_t f_application_list; 

/* List to hold request id's received at appmgr while launch is in progress state */
static SYSTEMUTIL_DLIST_List_t f_launch_req_list;


/* Context used for all cmcf apis */
SYSTEMUTIL_CTX_Context f_appmgr_ctx;

/*app handle counter.*/
static ULONG f_applist_appHandle = 0U, f_applist_probable_next_appHandle = 0U;

/*To store last error code while updating appinfo cache list or installing an app.*/
static STATUS f_cmaf_last_API_status = OK;

#define PRIV_COMMIT_NEXT_HANDLE \
    if(f_applist_probable_next_appHandle > 0U)\
    {\
        f_applist_appHandle = f_applist_probable_next_appHandle;\
        f_applist_probable_next_appHandle = 0U;\
    }\

#define PRIV_CLEAR_NEXT_HANDLE f_applist_probable_next_appHandle = 0U
STATUS APPMGR_ListFindApplicationGeneric( SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t compare, void *data, ULONG *appHandle, ApplicationInfo **listAppInfo);

static int32_t priv_AppListNodeCompare ( const void *dataLeft, const void *dataRight );
static int32_t priv_AppListNodeCompare_focusedApp ( const void *dataLeft, const void *dataRight );
static int32_t priv_AppListFindAppNodeCompare ( const void *dataLeft, const void *dataRight );

static STATUS priv_createListItem(ApplicationInfo * appInfo, AppListItem **item, ULONG *appHandle);
static STATUS priv_getNextHandle(ULONG *handle);
static STATUS APPMGR_RestoreListFromLDS(void);
static void AddDefaultApplicationInfo(void);



static STATUS APPMGR_RestoreListFromLDS(void)
{
    ULONG napps =  0;
    ApplicationInfo **list = NULL;
    STATUS stat = ERROR;

    APPMGR_DBG(("APPMGR_RestoreListFromLDS-->Start\n"));
    if(LocalDatasource_GetAppInfos(&list, &napps) == OK)
    {
        APPMGR_ListAddNumOfApplications( list, napps);
        APIFree(list);
        stat = OK;
    }
    APPMGR_DBG(("APPMGR_RestoreListFromLDS-->Ends\n"));
    return stat;
}


STATUS APPMGR_RestoreAppList(void)
{
    STATUS stat = ERROR;
    if(APPMGR_InitAppList()== OK)
    {
        /* Add AppInfo for default application -- JAVA to HTML transition */
        AddDefaultApplicationInfo();
        stat = APPMGR_RestoreListFromLDS();
    }
    return stat;
}
static void AddDefaultApplicationInfo(void)
{
    ApplicationInfo *appInfo1 = NULL;
    ULONG appHandle;
    appInfo1 = (ApplicationInfo *)APIMalloc( sizeof( ApplicationInfo ));
    
    if( NULL != appInfo1  )
    {
        memset(appInfo1,0,sizeof(ApplicationInfo));
        appInfo1->appID = APPMGR_CMAF_DEFAULT_APP_HANDLE;
        appInfo1->providerID = 0;
        appInfo1->appState = ApplicationStateStopped;
        appInfo1->focus = FALSE;
        appInfo1->externalEngine = FALSE;
        appInfo1->type = APPTYPE_HTML;
        appInfo1->downLoadState = DOWNLOAD_FINISHED;
        appInfo1->visibility = ApplicationVisibilityHidden;
        appInfo1->version = APPMGRStrDup((UBYTE*)"Initial");
    
        appInfo1->editorialData.numDescInfos = 1;
        appInfo1->editorialData.descriptions[0].desc = APPMGRStrDup((UBYTE*)"AppDesc");
    
        appInfo1->editorialData.numNameInfos = 1;
        appInfo1->editorialData.names[0].name = APPMGRStrDup((UBYTE*)"AppName");
    
        appInfo1->editorialData.numIconInfos =1;
        appInfo1->editorialData.IconInfos[0].location = APPMGRStrDup((UBYTE*)"IconInfo");
    
    
        appInfo1->signallingData.transportData.rootDir = APPMGRStrDup((UBYTE*)"rootdir");
        appInfo1->signallingData.transportData.URI = APPMGRStrDup((UBYTE*)"BaseUri");
    
        appInfo1->signallingData.transportData.startObject = (UBYTE*)" ";
        /* Add Default Application to handle java - HTML Transistion */
        if( OK == APPMGR_ListAddApplication( appInfo1, &appHandle ) )
        {
            APPMGR_DBG(("CMAF Default App Installed with apphandle [%d] ",appHandle));
        }
        else
        {
            APPMGR_DBG(("CMAF Default App install failed "));
        }
    }

}

STATUS APPMGR_InitAppList( void )
{
    STATUS status = ERROR;
    
    APPMGR_DBG(("Enter -  APPMGR_InitAppList  " ));

    SYSTEMUTIL_DLIST_Init();
    
    if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate( &f_appmgr_ctx, APIMalloc, APIFree, NULL, NULL ) )
    {
        APPMGR_DBG((" ERROR - Failed to create context " ));
    }
    else if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Create( &f_application_list, f_appmgr_ctx, APPMGR_LIST_MAX_APPLICATIONS ) )
    {
        APPMGR_DBG((" ERROR - App List creation failed " ));
        SYSTEMUTIL_CTX_ContextDestroy(f_appmgr_ctx);
    }
    else if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Create( &f_launch_req_list, f_appmgr_ctx, APPMGR_LIST_MAX_APPLICATIONS ) )
    {
        APPMGR_DBG((" ERROR - Launch requestId List creation failed " ));
        SYSTEMUTIL_DLIST_Destroy(f_application_list);
        SYSTEMUTIL_CTX_ContextDestroy(f_appmgr_ctx);
    }
    else
    {
        status = OK;
        f_applist_appHandle = 0U;
        f_cmaf_last_API_status = OK;
    }
     

    APPMGR_DBG(("Exiting APPMGR_InitAppList status[%d] ",status));
    
    return status;
}

STATUS APPMGR_ListGetNumberOfApplications( uint32_t* count )
{
    STATUS status = ERROR;

    APPMGR_DBG ( ( " Enter APPMGR_ListGetNumberOfApplications" ) );

    if( NULL != count  )
    {
        if( SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Count( f_application_list, (SYSTEMUTIL_DLIST_Count_t *) count ) ) )
        {
#ifdef IGNORE_DEFAULT_APP
            /* Index 1 is default added by AppManager as a default application, So It is not given to anyone */
            *count = *count - 1;
#endif
            status = OK;
        }
    }
    else
    {
        APPMGR_DBG ( ( " NULL input pointer " ) );
    }

    APPMGR_DBG ( ( " Exit APPMGR_ListGetNumberOfApplications status [%d] ", status ) );

    return status;
}

STATUS APPMGR_ListAddNumOfApplications( ApplicationInfo **appInfo, uint32_t count )
{
    STATUS status = ERROR;
    
    uint16_t i = 0;
    
    uint32_t numApps;
    AppListItem *listItem = NULL;
    ULONG appHandle = 0;

    APPMGR_DBG( ( "Entering APPMGR_ListAddNumOfApplications [%d]" , count) );
    
    if( NULL == appInfo )
    {
        APPMGR_DBG( ( "NULL input parameter is passed  " ) );
    }
     else if( !SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Count( f_application_list, (SYSTEMUTIL_DLIST_Count_t *) &numApps ) ) )
    {
        APPMGR_DBG( ( "Failed to get the number of applications " ) );
    }
    else if ( ( numApps + count )  <= APPMGR_LIST_MAX_APPLICATIONS )
    {
        for( i = 0 ; i < count; i++ )
        {
            SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;
            if( OK != priv_createListItem(appInfo[i], &listItem, &appHandle) )
            {
                APPMGR_DBG( ( "Failed to create list item" ) );
            }
            else if( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_NodeCreate( &appInfoNode, f_appmgr_ctx, listItem ) ) )
            {
                APPMGR_DBG( ( "Failed to create node for App Info " ) );
            }
            else if ( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Append( f_application_list, appInfoNode ) ) )
            {
                APPMGR_DBG( ( "Failed to add node for app info " ) );
            }
            else
            {
                status = OK;
                PRIV_COMMIT_NEXT_HANDLE;
            }
            PRIV_CLEAR_NEXT_HANDLE;/*in case of an error.*/
        }
        /* To Do: Incase of failing to append any of the appInfoNode node, clean up all appInfoNode added in the loop needs to be cleaned up*/
    }
    else
    {
        APPMGR_DBG( ( "Max number of applications of applications reached " ) );
    }
    
    APPMGR_DBG( ( "Exit APPMGR_ListAddNumOfApplications with status [%d]", status  ) );
    
    return status;
}

STATUS APPMGR_ListAddApplication( ApplicationInfo *appInfo, ULONG *appHandle )
{
    STATUS status = ERROR;
    
    uint32_t count = 0;
    
    SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;
    AppListItem *listItem = NULL;
    
    APPMGR_DBG( ( "Entering APPMGR_ListAddApplication " ) );
    
    if( NULL == appInfo || NULL == appHandle)
    {
        APPMGR_DBG( ( "NULL Input parameter(s)" ) );
    }
    else if( !SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Count( f_application_list, (SYSTEMUTIL_DLIST_Count_t *) &count ) ) )
    {
        APPMGR_DBG( ( "Failed to get the number of applications " ) );
    }
    else if( count < APPMGR_LIST_MAX_APPLICATIONS )
    {
        if( OK != priv_createListItem(appInfo, &listItem, appHandle) )
        {
            APPMGR_DBG( ( "Failed to create list item " ) );
        }
        else if( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_NodeCreate( &appInfoNode, f_appmgr_ctx, listItem ) ) )
        {
            APPMGR_DBG( ( "Failed to create node for App Info " ) );
            APIFree(listItem);
        }
        else if ( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Append( f_application_list, appInfoNode ) ) )
        {
            APPMGR_DBG( ( "Failed to add node for app info " ) );
            SYSTEMUTIL_DLIST_NodeDestroy( appInfoNode );
            APIFree(listItem);
        }
        else
        {
            status = OK;
            *appHandle = listItem->application_handle;
            PRIV_COMMIT_NEXT_HANDLE;
        }
        PRIV_CLEAR_NEXT_HANDLE;
    }
    else
    {
        APPMGR_DBG( ( "Max application number reached " ) );
    }
   
    APPMGR_DBG( ( "Exit APPMGR_ListAddApplication with status [%d]", status ) );
    
    return status;
}

STATUS APPMGR_ListRemoveApplication( ULONG appHandle )
{
    STATUS status = ERROR;
    
    SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;

    AppListItem *item = NULL;
    
    APPMGR_DBG( ( "Entering APPMGR_ListRemoveApplication " ) );

    appInfoNode = SYSTEMUTIL_DLIST_Find( f_application_list, &appHandle, priv_AppListNodeCompare );
    
    if( NULL ==  appInfoNode )
    {
        APPMGR_DBG( ( "Failed to get the Application info for the given handle" ) );
    }
    else
    {
        item = SYSTEMUTIL_DLIST_NodeGet( appInfoNode );
        if( NULL == item)
        {
            APPMGR_DBG( ( "Invalid App Info to be freed  " ) );
        }
        else if( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Remove( f_application_list, appInfoNode ) ) )
        {
            APPMGR_DBG( ( "Failed to remove the node from list  " ) );
        }
        else
        {
            if( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_NodeDestroy( appInfoNode ) ) )
            {
                APPMGR_DBG( ( "Failed to destory the node " ) );
                /* Adding the removed node back to list as destory failed */
                SYSTEMUTIL_DLIST_Append( f_application_list, appInfoNode);
            }
            else
            {
                status = OK;
          item->appInfo = NULL;
          APIFree(item);
            }
            /* AppInfo pointer shall be freed by AppInfo_Destroy  No need of freeing here */
        }
    }
    
    APPMGR_DBG( ( "Exit APPMGR_ListRemoveApplication " ) );
    
    return status;
}


STATUS APPMGR_ListGetApplication( ULONG appHandle, ApplicationInfo **appInfo )
{
    STATUS status = ERROR;

    SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;
    AppListItem *item = NULL;
    
    APPMGR_DBG( ( "Entering APPMGR_ListGetApplication [%d]", appHandle ) );

    appInfoNode = SYSTEMUTIL_DLIST_Find( f_application_list, &appHandle, priv_AppListNodeCompare );
    if( SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == appInfoNode )
    {
        APPMGR_DBG( ( "Failed to get the appInfo for the given handle" ) );
    }
    else
    {
        if( appInfo != NULL )
        {
            item = ( AppListItem*)SYSTEMUTIL_DLIST_NodeGet( appInfoNode );
            if( item != NULL )
            {
                status = OK;
          *appInfo = item->appInfo;
            }
        }
    }
    
    APPMGR_DBG( ( "Exit APPMGR_ListGetApplication [%d] ", status ) );
    
    return status;
}

STATUS APPMGR_ListGetApplicationByIndex( ULONG appIndex, ApplicationInfo **appInfo )
{
    STATUS status = ERROR;

    uint32_t count = 0;

    uint32_t i = 0;
    
    SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;
    AppListItem *item = NULL;
        
    APPMGR_DBG( ( "Entering APPMGR_ListGetApplicationByIndex " ) );
    
    if( ! SYSTEM_STATUS_IS_OK ( SYSTEMUTIL_DLIST_Count( f_application_list, &count ) ) )
    {
        APPMGR_DBG( ( "Failed to get the number of applications " ) );
    }
    else if( appIndex > count )
    {
        APPMGR_DBG( ( " Invalid index passed" ) );
    }
    else
    {    
        appInfoNode = SYSTEMUTIL_DLIST_First(f_application_list);
        
        if( NULL != appInfoNode )
        {
            if( appIndex != 0 )
            {
                for(i=1; i<= appIndex; i++ )
                {
                    appInfoNode = SYSTEMUTIL_DLIST_Next( f_application_list, appInfoNode );
                }
            }
        }

        if( NULL != appInfoNode )
        {
            item = (ApplicationInfo *)SYSTEMUTIL_DLIST_NodeGet( appInfoNode );
            if( item != NULL )
            {
                status = OK;
          *appInfo = item->appInfo;
            }
        }
        else
        {
            APPMGR_DBG( ( " Unable to find the appID at given Index " ) );
        }
     }
    

    APPMGR_DBG( ( "Exit APPMGR_ListGetApplicationByIndex with status [%d]", status ) );

    return status;
}

STATUS APPMGR_ListFindApplicationGeneric( SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t compare, void *data, ULONG *appHandle, ApplicationInfo **listAppInfo)
{
    STATUS status = ERROR;
    SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;
    AppListItem *item = NULL;
    APPMGR_DBG( ( "Entering APPMGR_ListFindApplicationGeneric") );
    if(NULL == appHandle || NULL == listAppInfo)
    {
        APPMGR_ERROR_DBG(("invalid parameter(s)."));
    }
    else
    {
        appInfoNode = SYSTEMUTIL_DLIST_Find( f_application_list, data, compare);
        if( SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == appInfoNode )
        {
            APPMGR_DBG( ( "Failed to find list node") );
        }
        else
        {
            item = ( AppListItem*)SYSTEMUTIL_DLIST_NodeGet( appInfoNode );
            if( item != NULL )
            {
                 status = OK;
                 *appHandle = item->application_handle;
                *listAppInfo = item->appInfo;
            }
        }
    }
    APPMGR_DBG( ( "Exit APPMGR_ListFindApplicationGeneric [%d] ", status ) );
    return status;
}
/* Check if this API is required */
STATUS APPMGR_ListGetAppHandles( ULONG *count, ULONG **appHandles )
{
    STATUS status = ERROR;

    uint16_t i = 0;

    SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;

    AppListItem *item = NULL;

    uint8_t nb_apps = 0;
    
    APPMGR_DBG( ( "Entering APPMGR_ListGetAppHandles " ) );

    if( NULL == appHandles || NULL == count )
    {
        APPMGR_DBG( ( "NULL input parameter " ) );
        status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
    }
    else
    {
        
        if( !SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Count( f_application_list, (SYSTEMUTIL_DLIST_Count_t *) count ) ) )
        {
            APPMGR_DBG( ( "Failed to get the number of applications " ) );
            status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
        }
        else
        {
#ifdef IGNORE_DEFAULT_APP
            nb_apps = (*count) - 1;
#else
            nb_apps = *count;
#endif
            if( nb_apps <= 0 )
            {
                *count = 0;
                status = APPMGR_ListGetLastErrorCode();                
                return status;
            }
            
            /* This memory should be freed by the caller of this function */
            *appHandles = (ULONG *)APIMalloc( nb_apps * sizeof( ULONG ) );
            if( NULL == *appHandles )
            {
                APPMGR_DBG( ( "Failed to allocate memory " ) );
                *count = 0;
                status = ERROR;
            }
            else
            {
                *count = nb_apps;
                appInfoNode = SYSTEMUTIL_DLIST_First( f_application_list );
                if( NULL != appInfoNode )
                {
#ifndef IGNORE_DEFAULT_APP
                    item = ( AppListItem* ) SYSTEMUTIL_DLIST_NodeGet( appInfoNode );
                    if( NULL != item )
#endif
                    {
#ifndef IGNORE_DEFAULT_APP
                        (*appHandles)[0] = item->application_handle;
                        i = 1;
                        status = OK;
#else
                        i = 0;
#endif

                        for(; i < nb_apps; i++ )
                        {
                            appInfoNode = SYSTEMUTIL_DLIST_Next( f_application_list,  appInfoNode );
                            if( NULL != appInfoNode )
                            {
                                item = ( AppListItem* ) SYSTEMUTIL_DLIST_NodeGet( appInfoNode );
                                if( NULL != item )
                                {
                                    (*appHandles)[i] = item->application_handle;
                                    status = OK;
                                }
                                else
                                {
                                    status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
                                    APPMGR_DBG( ( "Failed to get the node data from index [%d] ", i ) );
                                }
                            }
                            else
                            {
                                status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
                                APPMGR_DBG( ( "Failed to get the node from index [%d] ", i ) );
                            }
                        } /* End of for */
                    }
#ifndef IGNORE_DEFAULT_APP
                    else
                    {
                        status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
                        APPMGR_DBG( ( "Failed to get the first node data " ) );    
                    }
#endif                    
                }
                else
                {
                    status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
                    APPMGR_DBG( ( "Failed to get the first node in the list " ) );
                }
            }
        }
    }
    
    APPMGR_DBG( ( "Exit APPMGR_ListGetAppHandles with status [%d]", status ) );
    return status;
}

/* Matching criteria definition - compares the appId of AppInfo passed */
static int32_t priv_AppListNodeCompare ( const void *dataLeft, const void *dataRight )
{

    int32_t found_match = -1;

    AppListItem *item = NULL;

    ULONG *appHandle = (ULONG *)dataRight;

    item = (AppListItem*)dataLeft;

    if( item && appHandle )
    {
        if( item->application_handle == *appHandle )
        {
            found_match = 0;
        }
    }

    return found_match;
}

static int32_t priv_AppListNodeCompare_focusedApp ( const void *dataLeft, const void *dataRight )
{

    int32_t found_match = -1;

    AppListItem *item = NULL;

    item = (AppListItem*)dataLeft;

    if( item )
    {
        if( item->appInfo->focus == TRUE )
        {
            found_match = 0;
        }
    }

    return found_match;
}


/* Operations on list */

STATUS APPMGR_GetFocusedApplication( ULONG *appHandle )
{
    STATUS status = ERROR;

    SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;
    AppListItem *item = NULL;
    
    APPMGR_DBG( ( "Enter APPMGR_GetFocusedApplication " ) );

    if( NULL != appHandle )
    {
        appInfoNode = SYSTEMUTIL_DLIST_Find( f_application_list, NULL, priv_AppListNodeCompare_focusedApp );
        if( SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == appInfoNode )
        {
            APPMGR_DBG( ( "Failed to get the appInfo for the given handle" ) );
        }
        else
        {
            item = ( AppListItem*)SYSTEMUTIL_DLIST_NodeGet( appInfoNode );
            if( item != NULL )
            {
                status = OK;
                *appHandle = item->application_handle;
            }
        }
    }
    else
    {
        APPMGR_DBG( ( "NULL input parameter passed " ) );
    }
    
    APPMGR_DBG( ( "Exit APPMGR_GetFocusedApplication with status [%d] ", status ) );
        
    return status;

}


STATUS APPMGR_SetApplicationVisibility( ULONG appHandle, ApplicationVisibility visibility )
{
    STATUS status = ERROR;

    ApplicationInfo *appInfo = NULL;
    
    APPMGR_DBG( ( "Enter APPMGR_SetApplicationVisibility with status " ) );

    status = APPMGR_ListGetApplication( appHandle, &appInfo );
    if( status != OK )
    {
        APPMGR_DBG( ( "Failed to get application info for the given handle [%d] ", status ) );
    }
    else
    {
        if( appInfo->visibility != visibility )
        {
            appInfo->visibility = visibility;
        }
        else
        {
            status = ERROR_APP_ALREADY_IN_SAME_STATE;
            APPMGR_DBG( ( "Visibility for the given app is already in the same state " ) );            
        }
    }


    APPMGR_DBG( ( "Exit APPMGR_SetApplicationVisibility with status [%d] ", status ) );
    
    return status;
}

STATUS APPMGR_SetApplicationState( ULONG appHandle, ApplicationState state )
{
    STATUS status = ERROR;

    ApplicationInfo *appInfo = NULL;
    
    
    APPMGR_DBG( ( "Enter APPMGR_SetApplicationState with appHandle [%d] ", appHandle) );

    status = APPMGR_ListGetApplication( appHandle, &appInfo );
    if( status != OK )
    {
        APPMGR_DBG( ( "Failed to get application info for the given handle [%d] ", status ) );
    }
    else
    {
        if( appInfo->appState != state )
        {
            appInfo->appState = state;
        }
        else
        {
            APPMGR_DBG( ( " Application is already in the same state " ) );
            status = ERROR_APP_ALREADY_IN_SAME_STATE;
        }
    }

    APPMGR_DBG( ( "Exit APPMGR_SetApplicationState with status [%d] ", status ) );
    
    return status;    
}

STATUS APPMGR_SetApplicationFocus( ULONG appHandle, BOOLEAN focus )
{
    STATUS status = ERROR;

    ApplicationInfo *appInfo = NULL;
    
    APPMGR_DBG( ( "Enter APPMGR_SetApplicationFocus with appHandle [%d] ", appHandle ) );

    status = APPMGR_ListGetApplication( appHandle, &appInfo );
    if( status != OK )
    {
        APPMGR_DBG( ( "Failed to get application info for the given handle [%d] ", status ) );
    }
    else
    {
        appInfo->focus = focus;
    }

    APPMGR_DBG( ( "Exit APPMGR_SetApplicationFocus with status [%d] ", status ) );
    
    return status;    
}

STATUS APPMGR_GetApplicationState( ULONG appHandle, ApplicationState *state )
{
    STATUS status = ERROR;
    
    ApplicationInfo *appInfo = NULL;
    
    APPMGR_DBG( ( "Enter APPMGR_GetApplicationState with appHandle [%d]", appHandle ) );

    if( NULL != state )
    {
        status = APPMGR_ListGetApplication( appHandle, &appInfo );
        if( status != OK )
        {
            APPMGR_DBG( ( "Failed to get application info for the given handle [%d] ", status ) );
        }
        else
        {
            *state = appInfo->appState;
        }
    }
    else
    {
        APPMGR_DBG( ( "NULL input parameter passed " ) );
    }

    APPMGR_DBG( ( "Exit APPMGR_GetApplicationState with status [%d] ", status ) );
    
    return status;    
}

BOOLEAN APPMGR_Application_HasFocus( ULONG appHandle )
{
    STATUS status = ERROR;
    
    BOOLEAN hasFocus = FALSE;

    ApplicationInfo *appInfo = NULL;
    
    APPMGR_DBG( ( "Enter APPMGR_Application_HasFocus " ) );


    status = APPMGR_ListGetApplication( appHandle, &appInfo );
    if( status != OK )
    {
        APPMGR_DBG( ( "Failed to get application info for the given handle [%d] ", status ) );    
    }
    else
    {
        hasFocus = appInfo->focus;
    }

    APPMGR_DBG( ( "Exit APPMGR_Application_HasFocus with status [%d] focus [%d] ", status , hasFocus ) );
    
    return hasFocus;
}
STATUS APPMGR_ListGetNumberOfLaunchRequestIds( uint32_t* count )
{
    STATUS status = ERROR;

    APPMGR_DBG ( ( " Enter APPMGR_ListGetNumberOfLaunchRequestIds" ) );

    if( NULL != count  )
    {
        if( SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Count( f_launch_req_list, (SYSTEMUTIL_DLIST_Count_t *) count ) ) )
        {
            status = OK;
        }
    }
    else
    {
        APPMGR_DBG ( ( " NULL input pointer " ) );
    }

    APPMGR_DBG ( ( " Exit APPMGR_ListGetNumberOfLaunchRequestIds status [%d] ", status ) );

    return status;
}

STATUS APPMGR_ListAddRequestId( ULONG requestId )
{
    STATUS status = ERROR;
    ULONG *dataNode= NULL;
    uint32_t count = 0;
    
    SYSTEMUTIL_DLIST_ListNode_t reqInfoNode = NULL;
    
    APPMGR_DBG( ( "Entering APPMGR_ListAddRequestId " ) );
    
    if( OK != APPMGR_ListGetNumberOfLaunchRequestIds( &count ) )
    {
        APPMGR_DBG( ( "Failed to get the number of applications " ) );
    }
    else if( count < APPMGR_LIST_MAX_APPLICATIONS )
    {
        dataNode = (ULONG *)APIMalloc(sizeof(ULONG));
        if(dataNode != NULL )
        {
            *dataNode = requestId;
        }
        
        if( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_NodeCreate( &reqInfoNode, f_appmgr_ctx, dataNode ) ) )
        {
            APPMGR_DBG( ( "Failed to create node for App Info " ) );
        }
        else if ( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Append( f_launch_req_list, reqInfoNode ) ) )
        {
            APPMGR_DBG( ( "Failed to add node for app info " ) );
        }
        else
        {
            status = OK;
        }
    }
    else
    {
        APPMGR_DBG( ( "Max application number reached " ) );
    }
   
    APPMGR_DBG( ( "Exit APPMGR_ListAddApplication with status [%d]", status ) );
    
    return status;

}
STATUS APPMGR_ListGetRequestId( ULONG *requestId)
{
    STATUS status = ERROR;
    ULONG *dataNode= NULL; 
    SYSTEMUTIL_DLIST_ListNode_t reqInfoNode = NULL;
    
    APPMGR_DBG( ( "Entering APPMGR_ListGetRequestId ") );

    reqInfoNode = SYSTEMUTIL_DLIST_First(f_launch_req_list);
    if( SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == reqInfoNode )
    {
        APPMGR_DBG( ( "Failed to get the requestId from f_launch_req_list " ) );
    }
    else
    {
        if( requestId != NULL )
        {
            dataNode = ( ULONG *)SYSTEMUTIL_DLIST_NodeGet( reqInfoNode );
            if( dataNode != NULL )
            {
                status = OK;
                *requestId = *dataNode;    
                APIFree(dataNode);
            }
            
            if( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Remove( f_launch_req_list, reqInfoNode ) ) )
            {
                APPMGR_DBG( ( "Failed to remove the node from list    " ) );
            }
            else if( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_NodeDestroy( reqInfoNode ) ) )
            {
                APPMGR_DBG( ( "Failed to destroy the node from list    " ) );
            }
        }
    }
    
    APPMGR_DBG( ( "Exit APPMGR_ListGetRequestId [%d] ", status ) );
    
    return status;

}

static STATUS priv_createListItem(ApplicationInfo * appInfo, AppListItem **item, ULONG *appHandle)
{
    AppListItem *lItem = NULL;
    STATUS status = ERROR;

    if(NULL == appInfo || NULL == item)
    {
            APPMGR_ERROR_DBG( ( "invalid param(s)." ) );
    }
    else if(NULL == (lItem = APIMalloc(sizeof(AppListItem))))
    {
            APPMGR_ERROR_DBG( ( "memory allocation failed." ) );
    }
    else if(OK != priv_getNextHandle(appHandle))
    {
            APPMGR_ERROR_DBG( ( "unable to generate app handle." ) );
            APIFree(lItem);
            lItem = NULL;
    }
    else
    {
        status = OK;
        lItem->appInfo = appInfo;
        lItem->application_handle = *appHandle;
        *item = lItem;
    }

    return status;
}

static STATUS priv_getNextHandle(ULONG *handle)
{
    STATUS status = ERROR;

    f_applist_probable_next_appHandle = f_applist_appHandle + 1;

    if(APPMGR_OBJECT_ILLEGAL_HANDLE == f_applist_probable_next_appHandle)
    {
        APPMGR_ERROR_DBG(("cannot generate handle, reached upper limit."));
        /*attempt to find unused handles, until then dont change it.*/
    }
    else
    {
        *handle = f_applist_probable_next_appHandle;/*starting from 1.*/
        status = OK;
        APPMGR_DBG(("next handle is [%u]",*handle));
    }

    return status;
}

STATUS APPMGR_ListFindApplication( ApplicationInfo *appInfo, ULONG *appHandle, ApplicationInfo **listAppInfo)
{
    STATUS status = ERROR;

    SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;
    AppListItem *item = NULL;
    
    APPMGR_DBG( ( "Entering APPMGR_ListFindApplication") );

    if(NULL == appInfo || NULL == appHandle || NULL == listAppInfo)
    {
        APPMGR_ERROR_DBG(("invalid parameter(s)."));
    }
    else
    {
    
        appInfoNode = SYSTEMUTIL_DLIST_Find( f_application_list, appInfo, priv_AppListFindAppNodeCompare);
        if( SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == appInfoNode )
        {
            APPMGR_DBG( ( "Failed to find appInfo for provider id [%lu] and app id [%lu] in list.",appInfo->providerID,appInfo->appID) );
        }
        else
        {
            item = ( AppListItem*)SYSTEMUTIL_DLIST_NodeGet( appInfoNode );
            if( item != NULL )
            {
                 status = OK;
                 *appHandle = item->application_handle;
                *listAppInfo = item->appInfo;
            }
        }
    }
    APPMGR_DBG( ( "Exit APPMGR_ListGetApplication [%d] ", status ) );
    
    return status;
}

STATUS APPMGR_ListUpdateApplication( ApplicationInfo *appInfo, ULONG appHandle)
{
    STATUS status = ERROR;

    SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;
    AppListItem *item = NULL;
    
    APPMGR_DBG( ( "Entering APPMGR_ListUpdateApplication [%u]", appHandle ) );

    if(NULL == appInfo || APPMGR_OBJECT_ILLEGAL_HANDLE == appHandle)
    {
        APPMGR_ERROR_DBG(("invalid parameter(s)."));
    }
    else
    {
    
        appInfoNode = SYSTEMUTIL_DLIST_Find( f_application_list, &appHandle, priv_AppListNodeCompare);
        if( SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == appInfoNode )
        {
            APPMGR_DBG( ( "Failed to get the appInfo for the given handle" ) );
        }
        else
        {
            item = ( AppListItem*)SYSTEMUTIL_DLIST_NodeGet( appInfoNode );
            if( item != NULL )
            {
                 status = OK;
             item->appInfo = appInfo;
            }
        }
    }
    APPMGR_DBG( ( "Exit APPMGR_ListUpdateApplication [%d] ", status ) );
    
    return status;
}

static int32_t priv_AppListFindAppNodeCompare ( const void *dataLeft, const void *dataRight )
{

    int32_t found_match = -1;

    AppListItem *item = NULL;

    ApplicationInfo *searchAppInfo = (ApplicationInfo *)dataRight;

    item = (AppListItem*)dataLeft;

    if( item && searchAppInfo )
    {
        if( item->appInfo->providerID == searchAppInfo->providerID &&
        item->appInfo->appID == searchAppInfo->appID)
        {
            found_match = 0;
        }
    }

    return found_match;
}

void APPMGR_ListSetLastErrorCode(STATUS status)
{
    f_cmaf_last_API_status = status;

}

STATUS APPMGR_ListGetLastErrorCode()
{
    return f_cmaf_last_API_status;
}


/* End of file */

