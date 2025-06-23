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
*  File Name           :  appmgr_rpc_client_storage.c
*  Author              :  Anil Chatty
*  Originated         :
*
*  Description        :  Exposes client API's for  
* 					1. application create.(install)
* 					2. get applications. (list of installed applications)
* 					3. application remove. (un-install)
*					
* API prototype and description available at MHC_ENGINES/interactiveheaders/appmgr.h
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
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemstring.h"
#include "systemutil_handle.h"
#include "systemutil_dlist.h"

#include "apievent.h"
#include "api_ieng.h"
#include "appinfo.h"

#include "appmgr_client_internal.h"
#include "applist.h"

/*Using APIMalloc so that memory allocation failure scenarios can be unit tested.*/
#ifndef APPMGR_UNIT_TEST
#ifndef APIMalloc
	#define APIMalloc malloc
#endif

/*Defining APIFree just to avoid confusion.*/
#ifndef APIFree
	#define APIFree free
#endif

#endif


#ifdef DEBUG
#define APPMGR_ENTRY_DBG(x)	printf("\n APPMGR RPC-Client (storage) Entry :: "); printf x; printf("\n")
#define APPMGR_EXIT_DBG(x)	printf("\n APPMGR RPC-Client (storage) Exit :: "); printf x; printf("\n")
#define APPMGR_ERROR_DBG(x)	printf("\n APPMGR RPC-Client (storage) Error :: "); printf x; printf("\n")
#define APPMGR_DBG(x)	printf("\n APPMGR RPC-Client (storage) :: "); printf x; printf("\n")
#else
#define APPMGR_ENTRY_DBG(x)
#define APPMGR_EXIT_DBG(x)
#define APPMGR_ERROR_DBG(x)
#define APPMGR_DBG(x)
#endif

/*static SYSTEMUTIL_HDL_ClientID_t  gHandleClientId = 0U;*/
static SYSTEMUTIL_DLIST_List_t f_clientInfo_list;
static SYSTEMUTIL_CTX_Context f_clientInfo_list_ctx;
static BOOLEAN f_clientInfo_list_initialized = FALSE;



static STATUS APPMGR_Application_Create_Internal(APPMGR_Param_Bag* bag, ULONG requestID);
static BOOLEAN priv_IsCRXArchive(UBYTE* fileName);
static STATUS priv_removeCachedAppClientInfo(APPMGR_ApplicationHandle appHandle);
static int32_t priv_compareNode(const void *dataLeft, const void *dataRight);
static STATUS priv_addAppClientInfoToList(APPMGR_Client_ApplicationInfo *clientInfo);
static STATUS priv_initClientInfoList(void);
static STATUS priv_readAppInfo(uint8_t *outArgs, APPMGR_Client_ApplicationInfo **appClientInfo,
							uint32_t appHandle);

extern IPCUTIL_CLIENT_HANDLE getClientHandle(void);

STATUS APPMGR_Client_AppInstall(ULONG requestId, APPMGR_ApplicationParametersHandle params)
{
	STATUS status = ERROR;
	bool isValid = false;
	APPMGR_Param_Bag* bag;
	SYSTEMUTIL_HDL_Handle_t    param_handle = (SYSTEMUTIL_HDL_Handle_t)params;

	APPMGR_ENTRY_DBG(("APPMGR_Client_AppInstall"));
	APPMGR_DBG(("params=%p", params));

	(void)SYSTEMUTIL_HDL_IsValidHandle(param_handle, &isValid);
	if (!isValid)
	{
		APPMGR_ERROR_DBG(("Invalid system handle"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(param_handle, (void**)&bag)))
	{
		APPMGR_ERROR_DBG(("Cannot get object from handle !!"));
	}
	else if (bag == NULL)
	{
		APPMGR_ERROR_DBG(("Empty bag in system handle !!!"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else
	{
		APPMGR_DBG(("bag->applicationType %d",bag->applicationType));
		switch (bag->applicationType)
		{
		case APPTYPE_HTML:
			if (bag->BundleURL == SYSTEMSTRING_NULL_HANDLE)
			{
				APPMGR_ERROR_DBG(("error in parameters to create application"));
				status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
			}
			else
			{
				status = APPMGR_Application_Create_Internal(bag,requestId);
			}
			break;

	  	default:
	    		APPMGR_ERROR_DBG(("Wrong param type : %d ", bag->applicationType));
				status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
			break;
		}
	}
	
	if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_UnlockHandle(param_handle)))
	{
		status = ERROR;
		APPMGR_ERROR_DBG(("Not able to unlock handle"));
	}
	APPMGR_EXIT_DBG(("APPMGR_Client_AppInstall"));
	return status;
}

/*SYSTEMUTIL_HDL_ClientID_t * APPMGR_internal_GetHandleClientId(void)
{
  return &gHandleClientId;
}*/
static STATUS APPMGR_Application_Create_Internal(APPMGR_Param_Bag* bag, ULONG requestID)
{
	IPCUtil_Message msg = {0};
	ULONG msg_len = 0U;
	STATUS status = ERROR;
	ULONG urlLength = 0U;
	uint32_t urlSize  = 0U;
	uint8_t *url      = NULL;
	
	if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_GetByteLength(bag->BundleURL, SYSTEMSTRING_ENCODING_UTF8, &urlSize)))
	{
		APPMGR_ERROR_DBG(("Failed to get URL size"));
	}
	else
	{
		APPMGR_DBG(("URL Size = %d", urlSize));
		url = (uint8_t*)APIMalloc(urlSize+1U);
		if (url == NULL)
		{
	  		APPMGR_ERROR_DBG(("Failed to allocate URL string (%d)", urlSize));
		}
		else
		{
	  		(void)memset(url, 0, (size_t)(urlSize+1U));
	  		if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_GetBytes(bag->BundleURL,
	                                                 SYSTEMSTRING_ENCODING_UTF8,
	                                                 urlSize,
	                                                 &urlSize,
	                                                 url)))
	  		{
	    			APPMGR_ERROR_DBG(("Failed to get bundle URL"));
	  		}
	  		else
	  		{
	    			url[urlSize] = 0U;
				if (priv_IsCRXArchive(url))
				{
					APPMGR_DBG(("url [%s]", url));
					urlLength = strlen((char *)url)+ 1;
					msg_len = sizeof(ULONG)*2 + urlLength;
					IPCUtil_AllocateMessage(&msg, msg_len, 0);
					*(msg.msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_INSTALL;
					IPCUtil_SerializeUint32(&msg, requestID);
					IPCUtil_SerializeUint32(&msg, urlLength);
					IPCUtil_SerializeString(&msg, url);
					status = (STATUS)IPCClient_SendMsg((IPCUTIL_CLIENT_HANDLE)getClientHandle(), &msg);
					UPDATE_STATUS_OK_OR_IPCERROR(status);
					
					IPCUtil_FreeMessage(&msg);
				}
				else
				{
					APPMGR_ERROR_DBG(("Invalid application archive  url supplied [%s]", url));
					status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
				}
	  		}
  			APIFree(url);
		}
	}
	
	APPMGR_DBG(("application create async msg send status [%d]",status));
	return status;
}

static BOOLEAN priv_IsCRXArchive(UBYTE* fullFileName)
{
	BOOLEAN status =FALSE;
	char *extention = NULL;
	char* fileName = NULL;
	APPMGR_DBG(("priv_IsCRXArchive: checking filename [%s]",fullFileName));

	/*Even if the file in FFS it is expected to be in some folder.*/
	if(NULL == (fileName = strrchr((char*)fullFileName,'/')) || strlen(fileName) < 6)
	{/*atleast 1 charter filename and extention, ex: a.crx*/
		APPMGR_ERROR_DBG(("fileName not found."));
	}
	else if( NULL == (extention = strrchr((char*)fileName, '.')))
	{
		APPMGR_ERROR_DBG(("file without extention."));
	}
	else if(strcmp(".crx",extention) != 0 && strcmp(".CRX",extention) != 0)
	{/*a valid extention is expected either to be fully in lower case or fully in upper case.*/
		APPMGR_ERROR_DBG(("not a crx archive"));
	}
	else
	{
		APPMGR_DBG(("file is a crx archive."));
		status = TRUE;
	}
	return status;
}

STATUS APPMGR_Client_AppList(APPMGR_ApplicationHandle *application_array, ULONG *nb_applications)
{
	STATUS status = ERROR;
	ULONG ii, actualCount = 0U;
	APPMGR_Client_ApplicationInfo *clientInfo = NULL;
	SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;

	APPMGR_ENTRY_DBG(("APPMGR_Client_AppList"));
	APPMGR_DBG(("application_array [%p], nb_applications [%u]",application_array, nb_applications));
	if(application_array == NULL || nb_applications == NULL || *nb_applications == 0)
	{
		APPMGR_ERROR_DBG(("Invalid parameter"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(!f_clientInfo_list_initialized)
	{
		APPMGR_DBG(("There are no installed applications."));
		*nb_applications = 0U;
	}
	else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Count(f_clientInfo_list, (SYSTEMUTIL_DLIST_Count_t *) &actualCount)))
	{
		APPMGR_DBG(("unable to get installed applications count."));
		*nb_applications = 0U;
		status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
	}
	else if(0U == actualCount)
	{
		APPMGR_DBG(("There are no installed applications."));
		*nb_applications = 0U;
		status = OK;/*when pait caching is implemented in multi-process code, 
						need to check last-error code here as well.*/
	}
	else if(NULL == (appInfoNode = SYSTEMUTIL_DLIST_First(f_clientInfo_list)))
	{
		APPMGR_ERROR_DBG(("Error in accessing cached list."));
		*nb_applications = 0U;
		status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
	}
	else
	{
		APPMGR_DBG(("nb_applications value [%d], max allowd number [%d], actual count [%d]",*nb_applications,APPMGR_LIST_MAX_APPLICATIONS,actualCount));
		if(*nb_applications > APPMGR_LIST_MAX_APPLICATIONS)
		{
			APPMGR_DBG(("re-setting nb_applications value to %d",APPMGR_LIST_MAX_APPLICATIONS));
			*nb_applications = APPMGR_LIST_MAX_APPLICATIONS;
		}

		if(*nb_applications > actualCount)
		{
			APPMGR_DBG(("re-setting nb_applications value to %d",actualCount));
			*nb_applications = actualCount;
		}
		
		status = OK;
		for (ii = 0U; ii < *nb_applications; ii++)
		{
			if(NULL != appInfoNode)
			{
				clientInfo = (APPMGR_Client_ApplicationInfo *)SYSTEMUTIL_DLIST_NodeGet(appInfoNode);
				if(NULL != clientInfo)
				{
					application_array[ii] = clientInfo->application_handle;
				}
				else
				{
					status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
					application_array[ii] = 0U;
					APPMGR_DBG(("Failed to get the node data from index [%d] ", ii));
				}
			}
			else
			{
				status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
				application_array[ii] = 0U;
				APPMGR_DBG(("Failed to get the node from index [%d] ", ii));
			}
			appInfoNode = SYSTEMUTIL_DLIST_Next(f_clientInfo_list, appInfoNode);
		}
	}

	APPMGR_EXIT_DBG(("APPMGR_Client_AppList"));
	return status;
}

STATUS APPMGR_Client_AppUninstall (ULONG requestId, APPMGR_ApplicationHandle app_handle)
{
	IPCUtil_Message msg = {0};
	ULONG msg_len = 0;
	STATUS status = ERROR;

	APPMGR_ENTRY_DBG(("APPMGR_Client_AppUninstall"));
	APPMGR_DBG(("APPMGR_Client_AppUninstall app_handle [%p]", app_handle));
	if(app_handle != APPMGR_OBJECT_ILLEGAL_HANDLE && app_handle != 0U)
	{
		msg_len = 2*sizeof(ULONG);
		IPCUtil_AllocateMessage(&msg, msg_len, 0);
		*(msg.msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_UNINSTALL;
		IPCUtil_SerializeUint32(&msg, requestId);
		IPCUtil_SerializeUint32(&msg, app_handle);
		status = (STATUS)IPCClient_SendMsg((IPCUTIL_CLIENT_HANDLE)getClientHandle(), &msg);
		UPDATE_STATUS_OK_OR_IPCERROR(status);
		IPCUtil_FreeMessage(&msg);
		APPMGR_DBG(("Application remove request status %d",status));
	}
	else
	{
		APPMGR_ERROR_DBG(("Invalid application handle."));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	APPMGR_EXIT_DBG(("APPMGR_Client_AppUninstall"));
	return status;
}

STATUS APPMGR_Client_AppGetRuntimeInfo(APPMGR_ApplicationHandle application_handle, APPMGR_ApplicationRuntimeInfo*  application_info)
{
	IPCUtil_Message msg = {0};
	uint8_t *outArgs = NULL;
	ULONG msg_in_len = 0, msg_out_len = 0;
	STATUS status = ERROR;

	APPMGR_ENTRY_DBG(("APPMGR_Client_AppGetRuntimeInfo"));

	if (application_info == NULL)
	{
		APPMGR_ERROR_DBG(("Invalid parameter, application_info pointer is NULL!"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(application_handle == 0U || application_handle == APPMGR_OBJECT_ILLEGAL_HANDLE)
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%u]", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else
	{
		msg_in_len = sizeof(ULONG);/*app handle*/
		msg_out_len = sizeof(ULONG) * 4; /*status + APPMGR_ApplicationRuntimeInfo*/
		IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
		*(msg.msg_id) = APPMGR_RPC_MSG_ID_GET_APPLICATION_RUNTIME_INFO;
		IPCUtil_SerializeUint32(&msg, application_handle);
		
		status = (STATUS)IPCClient_SendSyncMsg((IPCUTIL_CLIENT_HANDLE)getClientHandle(), &msg);
		UPDATE_STATUS_OK_OR_IPCERROR(status);

		APPMGR_DBG(("ipc send sync msg status [%d]", status));

		if(status == OK)
		{
			memset(application_info,0,sizeof(APPMGR_ApplicationRuntimeInfo));
			outArgs = (uint8_t *)IPCUtil_GetOutBuffer(&msg);				
			outArgs = (uint8_t *) IPCUtil_DeserializeUint32((const uint8_t *)outArgs, (uint32_t *)&application_info->state);
			outArgs = (uint8_t *) IPCUtil_DeserializeUint32((const uint8_t *)outArgs, (uint32_t *)&application_info->visibility);
			outArgs = (uint8_t *) IPCUtil_DeserializeUint32((const uint8_t *)outArgs, (uint32_t *)&application_info->has_focus);
		}

	}
	
	APPMGR_EXIT_DBG(("APPMGR_Client_AppGetRuntimeInfo"));
	return status;
}



STATUS APPMGR_Internal_Client_AppInstallResponse(uint8_t *pl, APPMGR_Request_Reply_Data* replyData)
{
	ULONG appHandle = 0U;
	STATUS status = ERROR;
	APPMGR_Client_ApplicationInfo *clientInfo = NULL;
	
	pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&status);
	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&replyData->requestId);
	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&appHandle);
	if(0U == appHandle || APPMGR_OBJECT_ILLEGAL_HANDLE == appHandle)
	{
		APPMGR_ERROR_DBG(("invalid app handle [%u]",appHandle));
	}
	else if(OK != priv_readAppInfo(pl,&clientInfo, appHandle))
	{
		APPMGR_ERROR_DBG(("Failed to read app info."));
		appHandle = 0U;
		status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
	}
	else if(OK != priv_addAppClientInfoToList(clientInfo))
	{
		AppInfo_Destroy(clientInfo->appInfo);
		APIFree(clientInfo);
		clientInfo = NULL;
		appHandle = 0U;		
		status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;		
		APPMGR_ERROR_DBG(("Failed to add app info to client cache list"));
	}
	APPMGR_DBG(("install status [%d]",status));
	
	replyData->appHandle = appHandle;
	replyData->status = status;

	return status;
}

STATUS APPMGR_Internal_Client_AppUninstallResponse(uint8_t *pl, APPMGR_Request_Reply_Data* replyData)
{	
	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&replyData->requestId);
	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&replyData->appHandle);
	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&replyData->status);

	APPMGR_DBG(("Application remove status in server [%d], for apphandle [%d] in request [%d]",
		replyData->status,replyData->appHandle,replyData->requestId));
	if(OK == replyData->status)
	{
		replyData->status = priv_removeCachedAppClientInfo(replyData->appHandle);
		APPMGR_DBG(("Application remove status in local cache. [%d]",replyData->status));
	}

	return replyData->status;
}

static STATUS priv_readAppInfo(uint8_t *outArgs, APPMGR_Client_ApplicationInfo **appClientInfo
	, uint32_t appHandle)
{
	uint16_t length = 0U;
	uint8_t *value = NULL;
	STATUS status = ERROR;
	APPMGR_Client_ApplicationInfo *clientInfo = NULL;
	ApplicationInfo *appInfo = NULL;

	outArgs = (uint8_t *) IPCUtil_DeserializeUint16(outArgs, (uint16_t *)&length);
	if(length == 0U)
	{
		APPMGR_ERROR_DBG(("0 length."));
	}
	else if(NULL == (value = APIMalloc(length)))
	{
		APPMGR_ERROR_DBG(("memory allocation failed."));
	}
	else
	{
		outArgs = (uint8_t *) IPCUtil_DeSerializeData(outArgs, value, length);
		if(OK != AppInfo_DeSerialize(&appInfo, (UBYTE *) value, (ULONG) length))
		{
			APPMGR_ERROR_DBG(("unable to create appinfo from buffer."));
		}
		else if(NULL == (clientInfo = APIMalloc(sizeof(APPMGR_Client_ApplicationInfo))))
		{
			APPMGR_ERROR_DBG(("memory allocation failed."));
			AppInfo_Destroy(appInfo);
		}
		else
		{
			appInfo->refCount = 1U;
			clientInfo->application_handle = appHandle;
			clientInfo->appInfo = appInfo;
			*appClientInfo = clientInfo;
			status = OK;
			APPMGR_DBG(("read app info successful."));
		}
		APIFree(value);
	}
	return status;
}

ApplicationInfo* APPMGR_Internal_getCachedAppInfo(APPMGR_ApplicationHandle appHandle)
{
	APPMGR_Client_ApplicationInfo *clientInfo = NULL;
	SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;

	if(f_clientInfo_list_initialized == FALSE)
	{
		APPMGR_ERROR_DBG(("list is not yet initialized."));
	}
	else if(0U == appHandle || APPMGR_OBJECT_ILLEGAL_HANDLE == appHandle)
	{
		APPMGR_ERROR_DBG(("invalid app handle [%u]",appHandle));
	}
	else
	{
		appInfoNode = SYSTEMUTIL_DLIST_Find(f_clientInfo_list, &appHandle, priv_compareNode);
		if( SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == appInfoNode )
		{
		    APPMGR_DBG(("Failed to get the appInfo for the given handle"));
		}
		else
		{
		        clientInfo = (APPMGR_Client_ApplicationInfo *)SYSTEMUTIL_DLIST_NodeGet( appInfoNode );
		}
	}
	return (clientInfo == NULL ? NULL : clientInfo->appInfo);
}

static STATUS priv_removeCachedAppClientInfo(APPMGR_ApplicationHandle appHandle)
{
	STATUS status = ERROR;
	APPMGR_Client_ApplicationInfo *clientInfo = NULL;
	SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;

	appInfoNode = SYSTEMUTIL_DLIST_Find(f_clientInfo_list, &appHandle, priv_compareNode);
	if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == appInfoNode)
	{
		APPMGR_DBG(("client info not found in list."));
       	status = OK;
	}
       else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Remove(f_clientInfo_list, appInfoNode)))
       {
		APPMGR_ERROR_DBG(("Failed to remove the node from list  "));
       }
	else
	{
	       clientInfo = (APPMGR_Client_ApplicationInfo *)SYSTEMUTIL_DLIST_NodeGet(appInfoNode);
	       if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeDestroy(appInfoNode)))
	       {
			APPMGR_ERROR_DBG(("Failed to destory the node, adding it back to list."));
			/* Adding the removed node back to list as destory failed */
			if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append( f_clientInfo_list, appInfoNode)))
			{
				APPMGR_ERROR_DBG(("Failed adding client info node back into list!"));
			}
	       }
		else
		{
			AppInfo_Destroy(clientInfo->appInfo);
			clientInfo->appInfo = NULL;
			APIFree(clientInfo);
			clientInfo = NULL;
			APPMGR_DBG(("client info [%u] has been removed from list.",appHandle));
			status = OK;
		}
	}
	return status;
}

static int32_t priv_compareNode(const void *dataLeft, const void *dataRight)
{
    int32_t found_match = -1;
    APPMGR_Client_ApplicationInfo *clientInfo = NULL;
    APPMGR_ApplicationHandle *appHandle =(APPMGR_ApplicationHandle *)dataRight;

    clientInfo = (APPMGR_Client_ApplicationInfo *)dataLeft;

    if(clientInfo && appHandle)
    {
	 APPMGR_DBG(("priv_compareNode: [%p] and [%p]",clientInfo->application_handle, *appHandle));
        if(clientInfo->application_handle == *appHandle)
        {
		APPMGR_DBG(("priv_compareNode: found match"));
            found_match = 0;
        }
    }
    return found_match;
}

static STATUS priv_addAppClientInfoToList(APPMGR_Client_ApplicationInfo *clientInfo)
{
	SYSTEMUTIL_DLIST_ListNode_t appInfoNode = NULL;
	STATUS status = ERROR;

	if(f_clientInfo_list_initialized == FALSE && ERROR == priv_initClientInfoList())
	{
		APPMGR_ERROR_DBG(("Failed to initialize list"));
	}
	else if(ERROR == priv_removeCachedAppClientInfo(clientInfo->application_handle))
	{
		APPMGR_ERROR_DBG(("Failed to remove cached client info from list."));
	}
	else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeCreate(&appInfoNode, 
		f_clientInfo_list_ctx, (void *)clientInfo)))
	{
		APPMGR_ERROR_DBG(("Failed to create node for App client Info."));
	}
	else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append(f_clientInfo_list, appInfoNode)))
	{
		APPMGR_ERROR_DBG(("Failed to add app client info node into list."));
		SYSTEMUTIL_DLIST_NodeDestroy(appInfoNode);
	}
	else
	{
		APPMGR_DBG(("added app client info [%d] to list.",clientInfo->application_handle));
		status = OK;
	}
	return status;
}

static STATUS priv_initClientInfoList()
{
	STATUS status = ERROR;    

	if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate( &f_clientInfo_list_ctx, APIMalloc, APIFree, NULL, NULL))
	{
		APPMGR_ERROR_DBG(("Failed to create context"));
	}
	else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Create( &f_clientInfo_list , f_clientInfo_list_ctx, APPMGR_LIST_MAX_APPLICATIONS))
	{
		APPMGR_ERROR_DBG(("App List creation failed"));
	}
	else
	{
		status = OK;
		f_clientInfo_list_initialized = TRUE;
	}     

	return status;
}

#ifdef APPMGR_UNIT_TEST
void test_set_f_clientInfo_list_initialized(BOOLEAN value)
{
	f_clientInfo_list_initialized = value;
}
#endif

