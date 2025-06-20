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
*  File Name           :  applist.h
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
#ifndef _APPLIST_H_
#define _APPLIST_H_

#ifdef FEATURE_CMAF


#define ERROR_APP_ALREADY_IN_SAME_STATE 255


typedef struct _AppListItem
{
    ULONG application_handle;
    ApplicationInfo *appInfo;
}AppListItem;
/*****************************************************************************
*
* Function Name :   APPMGR_InitAppList
* Description   :   Initialises the global applist .
*
* Parameters    :   NONE
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_InitAppList( void );


/*****************************************************************************
*
* Function Name :   APPMGR_ListGetNumberOfApplications
* Description   :   Gives the number of applications available in the golbal list .
*
* Parameters    :   OUT  : count - number of applications
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_ListGetNumberOfApplications( uint32_t* count );


/*****************************************************************************
*
* Function Name :   APPMGR_ListAddNumOfApplications
* Description   :   Add the given number of applications in to global list.
*
* Parameters    :   IN  : appInfo - List of application infos to be added
*                   IN  : count - number of applications
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_ListAddNumOfApplications( ApplicationInfo **appInfo, uint32_t count );


/*****************************************************************************
*
* Function Name :   APPMGR_ListAddApplication
* Description   :   Adds the given Application Info into global list.
*
* Parameters    :   IN  : appInfo - App Info to be added into global list
*                          OUT  : appHandle - generated appHandle
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_ListAddApplication( ApplicationInfo *appInfo, ULONG *appHandle );


/*****************************************************************************
*
* Function Name :   APPMGR_ListRemoveApplication
* Description   :   Removes the Application corresponding to given appID from 
*                   global list.
*
* Parameters    :   IN  : appHandle - appID to be removed from global list
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_ListRemoveApplication( ULONG appHandle );


/*****************************************************************************
*
* Function Name :   APPMGR_ListGetApplication
* Description   :   Provides the Application Info corresponding to the app ID 
*                   passed.
*
* Parameters    :   IN  : appHandle - appID for which Application Info is needed
*                   OUT : appInfo - Application Info of the given appID
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_ListGetApplication( ULONG appHandle, ApplicationInfo **appInfo );


/*****************************************************************************
*
* Function Name :   APPMGR_ListGetApplicationByIndex
* Description   :   Provides the Application Info at the given index from the 
*                   golbal list.
*
* Parameters    :   IN  : appIndex - Index from where App Info to be provided.
*                   OUT : appInfo - Application Info from the given index
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_ListGetApplicationByIndex( ULONG appIndex, ApplicationInfo **appInfo );


/*****************************************************************************
*
* Function Name :   APPMGR_ListGetAppHandles
* Description   :   Provides the caller with all App IDs of the applications that
*                   are installed in the system along with number of apps.
*
* Parameters    :   OUT  : count - number of applications available
*                   OUT  : appHandles - List of appIDs
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_ListGetAppHandles( ULONG *count, ULONG **appHandles );

/*****************************************************************************
*
* Function Name :   APPMGR_SetApplicationVisibility
* Description   :   Sets the visibility variable for the application corresponding.
*                   to given App ID with the value supplied. Refer ApplicationVisibility
*                   for possible visibility states
*
* Parameters    :   IN  : appHandle - App ID for which visibility info to be updated
*                   IN  : visibility - Visibility state 
*
* Returns       :   OK, ERROR and ERROR_APP_ALREADY_IN_SAME_STATE
*
*****************************************************************************/
STATUS APPMGR_SetApplicationVisibility( ULONG appHandle, ApplicationVisibility visibility );


/*****************************************************************************
*
* Function Name :   APPMGR_SetApplicationState
* Description   :   Sets the state variable for the application corresponding
*                   to given App ID with the value supplied. Refer ApplicationState
*                   for possible states
*
* Parameters    :   IN  : appHandle - App ID for which state info to be updated
*                   IN  : state - state information
*
* Returns       :   OK, ERROR and ERROR_APP_ALREADY_IN_SAME_STATE
*
*****************************************************************************/
STATUS APPMGR_SetApplicationState( ULONG appHandle, ApplicationState state );


/*****************************************************************************
*
* Function Name :   APPMGR_SetApplicationFocus
* Description   :   Updates the focus variable for the application corresponding 
*                   to given App ID with the value supplied
*
* Parameters    :   IN  : appHandle - App ID for which focus info to be updated
*                   IN  : focus - TRUE, FALSE for set focus and reset focus
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_SetApplicationFocus( ULONG appHandle, BOOLEAN focus );


/*****************************************************************************
*
* Function Name :   APPMGR_GetApplicationState
* Description   :   Gives the caller the application current state of the given
*                   Application ID. Refer ApplicationState for possible states
*
* Parameters    :   IN  : appHandle - App ID for which state info to be find.
*                   OUT : state - State of the application
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_GetApplicationState( ULONG appHandle, ApplicationState *state );


/*****************************************************************************
*
* Function Name :   APPMGR_GetFocusedApplication
* Description   :   Gives the caller the application id of currently focused
*                   Application.
*
* Parameters    :   OUT  : appHandle - App ID of the application that is in focus
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_GetFocusedApplication( ULONG *appHandle );


/*****************************************************************************
*
* Function Name :   APPMGR_Application_HasFocus
* Description   :   Verifies if the application corrresponding to app id has 
*                   focus or not.
*                   
*
* Parameters    :   IN  : appHandle - Application ID stored in the App Info
*
* Returns       :   FALSE - If the application is not in focus
*                   TRUE  - If the application is in focus
*
*****************************************************************************/
BOOLEAN APPMGR_Application_HasFocus( ULONG appHandle );
/*****************************************************************************
*
* Function Name :   APPMGR_ListGetNumberOfLaunchRequestIds
* Description   :   Gives the number of requestId's queued by launch requests
*
* Parameters    :   OUT  : count - number of applications
*
* Returns       :   OK, ERROR
*
*****************************************************************************/

STATUS APPMGR_ListGetNumberOfLaunchRequestIds( uint32_t* count );
/*****************************************************************************
*
* Function Name :   APPMGR_ListAddRequestId
* Description   :   Adds the given requestId to end of global list.
*
* Parameters    :   IN  : requestId - RequestId to be added into global list
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_ListAddRequestId( ULONG requestId );

/*****************************************************************************
*
* Function Name :   APPMGR_ListGetApplication
* Description   :   Retrieves the RequestId from head of the list.
*                   passed.
*
* Parameters    :   IN  : requestId - RequestId to be from global list
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGR_ListGetRequestId( ULONG *requestId);

STATUS APPMGR_ListFindApplication( ApplicationInfo *appInfo, ULONG *appHandle, ApplicationInfo **listAppInfo);

STATUS APPMGR_ListUpdateApplication( ApplicationInfo *appInfo, ULONG appHandle);

/*****************************************************************************
*
* Function Name : APPMGR_ListSetLastErrorCode
* Description      : Used internally by AppManager to record install and cache api status. This
*				value is later used by the 'APPMGR_Client_AppList' api.
* Parameters      :   IN  : status - OK, ERROR or APPMGR_Client_API_Status
*
*****************************************************************************/
void APPMGR_ListSetLastErrorCode(STATUS status);

/*****************************************************************************
*
* Function Name : APPMGR_ListGetLastErrorCode
* Description      : Used internally by AppManager to get value set by. 
*				'APPMGR_ListSetLastErrorCode'.
* Return             : OK, ERROR or APPMGR_Client_API_Status
*
*****************************************************************************/
STATUS APPMGR_ListGetLastErrorCode();

/*****************************************************************************
*
* Function Name : APPMGR_RestoreAppList
* Description      : Restore application list from the previously saved applications (from LDS). 

* Return             : OK, ERROR 
*
*****************************************************************************/
STATUS APPMGR_RestoreAppList(void);


#endif /* FEATURE_CMAF */

#endif /* _APPLIST_H_*/
