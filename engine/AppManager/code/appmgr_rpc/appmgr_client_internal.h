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
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :
*  File Name           :  appmgr_client_internal.h
*  Author              :  Anil Chatty
*  Originated          :
*
*  Description         :  internal definitions used for
*						implementation of APPMGR Life cycle API's.
*
******************************************************************************/
#ifndef _APPMGR_CLIENT_INTERNAL_H
#define _APPMGR_CLIENT_INTERNAL_H

#ifdef FEATURE_CMAF

#include "systemstring.h"
#include "systemutil_handle.h"
#include "appinfo.h"

/*for TrueNorth support in evolution.*/
#define APPMGR_RPC_MSG_ID_APPLICATION_INSTALL 0x1050
#define APPMGR_RPC_MSG_ID_APPLICATION_UNINSTALL 0x1051
#define APPMGR_RPC_MSG_ID_GET_APPLICATION_RUNTIME_INFO 0x1053
#define APPMGR_RPC_MSG_ID_APPLICATION_INSTALL_RESPONSE 0x1054
#define APPMGR_RPC_MSG_ID_APPLICATION_UNINSTALL_RESPONSE 0x1055
#define APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS 0x1056

#define APPMGR_RPC_MSG_ID_APP_LAUNCH        0x1043


#define APPMGR_RPC_MSG_ID_APP_HIDE_VIEW     0x1057
#define APPMGR_RPC_MSG_ID_APP_SHOW_VIEW     0x1058


/* Default application handle */
#define APPMGR_CMAF_DEFAULT_APP_HANDLE    (1)

#define UPDATE_STATUS_OK_OR_IPCERROR(status)\
	status = (status == OK)?OK:APPMGR_CLIENT_STATUS_IPC_ERROR


typedef struct
{
  AppType applicationType;
  SYSTEMSTRING_Handle     BundleURL;
} APPMGR_Param_Bag;




/*Used to get the RPC Client Handle */
ULONG APPMGR_Internal_CLIENT_GetIPCClientHandle(void);
/* Used to update the f_application_launch_info with application launch info
   In APPMGRHideComplete this app info will used to start the next app */
STATUS APPMGR_Internal_SetApplicationLaunchInfo(APPMGR_APPLICATION_LAUNCH_INFO *app_lauch_info);
/* Used to get clientTag, since during launch request appinfo wont be updated with apptag in ipcClientHandle*/
void* APPMGR_Internal_GetClientTag(void);

/*used to send cmaf request status to registered application engine*/
void APPMGR_Internal_SendCMAFRequestStatus(void *appTag, APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *replyData);

/*****************************************************************************
*
* Function Name :   APPMGR_Server_AppLaunch
* Description   :   Launches an installed application using appHandle. Current application in 
*                       focus is hidden and the requested application is launched.
*
* Parameters    :    IN : requestId - unique id for the request
*                          IN  : appHandle - Installed application handle.
* Returns       :   OK if application launch is successful, ERROR otherwise.
*
*****************************************************************************/
STATUS APPMGR_Server_AppLaunch (ULONG requestId, ULONG appHandle);

/*****************************************************************************
*
* Function Name :   APPMGR_Server_AppDestroy
* Description   :   Destroys an Hidden application using appHandle.  Currently focused application 
*                        state is not affected. 
*
* Parameters    :   IN  : requestId - unique id for the request
*                          IN :  appHandle - Installed application handle.
*                          IN  : launchPrevApp - set to TRUE, to launch the previous app after destroying. 
* Returns       :   OK if application destroy is successful, ERROR otherwise.
*
*****************************************************************************/
STATUS APPMGR_Server_AppDestroy (ULONG requestId, ULONG appHandle, BOOLEAN launchPrevApp);

/*****************************************************************************
*
* Function Name :   APPMGRApplicationLaunchHandler
* Description   :   Handler for launch request from rpc client browser process
*
* Parameters    :   IN: event -
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationLaunchHandler(_in_ ULONG event, _in_ void* payload);
/*****************************************************************************
*
* Function Name :    APPMGR_Server_AppHideView
* Description   :   APPMGR Server API which posts the Hide RPC message to 
*                   Client, and update state, focus and visibility information.
*                   Hides the current application visible.
*                   This API is an SYNC RPC 
*
* Parameters    :   IN  : appHandle - Application handle.
*                   IN  : showPrevious - Flag to indicate whether to launch prev
*                                        App or not.
*
* Returns       :   OK if HideView callback from client is successfull.
*
*****************************************************************************/
STATUS  APPMGR_Server_AppHideView( ULONG appHandle, BOOLEAN showPrevious );

/*****************************************************************************
*
* Function Name :   APPMGR_Server_AppShowView
* Description   :   APPMGR Server API which posts the Show RPC message to 
*                   Client, and update state, focus and visibility information.
*                   This API is an SYNC RPC 
*
* Parameters    :   IN  : appHandle - Application handle.
*                   IN  : push - pushing to stack is needed or not.
*
* Returns       :   OK if ShowView callback from client is successfull.
*
*****************************************************************************/

STATUS APPMGR_Server_AppShowView( ULONG appHandle, BOOLEAN push );

/*****************************************************************************
*
* Function Name :   APPMGR_Internal_KillEngine
* Description   :   This API will be called from APPMGRHide to handle the System
*                   messages like CA Error and Signal loss etc.,. This API destroys
*                   all the webapplications running and stops the engine.
*
* Parameters    :   NONE
*
* Returns       :   OK if Destroying and stopping engine is success else ERROR.
*
*****************************************************************************/

STATUS APPMGR_Internal_KillEngine( void );

/*****************************************************************************
*
* Function Name :   AppMgr_Internal_GetSystemInputResolution
* Description   :   This API will get system input resolution. In Java iApps coexistence scenario, 
*                     this info will be retrieved to maintain proper resolution across HTML and Java iApps.
*                   
*
* Parameters    :   OUT resolution - updates with current system input resolution.
*
* Returns       :   OK - On success.
*                   ERROR - On failure.
*
*****************************************************************************/
STATUS AppMgr_Internal_GetSystemInputResolution ( USHORT *resolution );

/*****************************************************************************
*
* Function Name :   AppMgr_Internal_SetSystemInputResolution
* Description   :   This API will set system input resolution. In Java iApps coexistence scenario, 
*                     this info will used to maintain proper resolution across HTML and Java iApps.
*                   
*
* Parameters    :   IN resolution - used to update system input resolution.
*
* Returns       :   OK - On success.
*                   ERROR - On failure.
*
*****************************************************************************/
STATUS AppMgr_Internal_SetSystemInputResolution ( USHORT resolution );



/*****************************************************************************
*
* Function Name :   APPMGR_Internal_GetAppStackDepth
* Description   :   Returns number of application that are currently there in 
*					app manager application stack.
*
* Parameters    :   NONE
*
* Returns       :   USHORT - Number of applications in the stack
*
*****************************************************************************/
USHORT APPMGR_Internal_GetAppStackDepth( void );




STATUS APPMGR_Internal_Client_AppInstallResponse(uint8_t *pl, APPMGR_Request_Reply_Data* replyData);
STATUS APPMGR_Internal_Client_AppUninstallResponse(uint8_t *pl, APPMGR_Request_Reply_Data* replyData);
void APPMGR_Server_AppUninstall(uint8_t *pl);
void APPMGR_Server_AppInstall(uint8_t *pl);
void APPMGR_Internal_notifyClient(STATUS status, ApplicationInfo* installedApp, ULONG requestId, ULONG appHandle);

SYSTEMUTIL_HDL_ClientID_t * APPMGR_internal_GetHandleClientId(void);
STATUS APPMGR_Internal_AppGetRuntimeInfo(ULONG appHandle, APPMGR_ApplicationRuntimeInfo* appRuntimeInfo);

ApplicationInfo* APPMGR_Internal_getCachedAppInfo(APPMGR_ApplicationHandle appHandle);

#endif /* FEATURE_CMAF*/


/*****************************************************************************
*
* Function Name :   APPMGR_Internal_Push
* Description   :   Pushes the given application entry in to the app manager application stack.
*
* Parameters    :   APP_STACK_ENTRY - with all required feilds filled
*
* Returns       :   STATUS - OK : if the push operation is successful else ERROR.
*
*****************************************************************************/
STATUS APPMGR_Internal_Push(APP_STACK_ENTRY *stack_entry);

/*****************************************************************************
*
* Function Name :   APPMGR_Internal_Peek
* Description   :   Returns the stack entry which is there in top of the stack.
*
* Parameters    :   NONE
*
* Returns       :   APP_STACK_ENTRY - pointer of the stack entry there in tos
*                   NULL - if there are no entries in stack.
*
*****************************************************************************/
APP_STACK_ENTRY *APPMGR_Internal_Peek(void);
/*****************************************************************************
*
* Function Name :   APPMGR_Internal_hide
* Description   :   Hides the current app in top of the stack.
*
* Parameters    :   tag - registered engine tag in stack
*                   APPMGR_APP_DESTROY_PARAMS - app info
*
* Returns       :   STATUS - OK : if the push operation is successful else ERROR.

*
*****************************************************************************/

STATUS APPMGR_Internal_hide(APP_TAG tag, APPMGR_APP_DESTROY_PARAMS *appDestroyParams);
/*****************************************************************************
*
* Function Name :   APPMGR_Internal_Pop
* Description   :   pops out the application entry from the App Manager application stack. 
*
* Parameters    :   NONE
*
* Returns       :   NONE
*
*****************************************************************************/
void APPMGR_Internal_Pop(void);




#endif /* _APPMGR_CLIENT_INTERNAL_H */

