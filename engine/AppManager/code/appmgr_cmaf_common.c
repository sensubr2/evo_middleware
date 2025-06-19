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
*  File Name           :  appmgr_cmaf_common.c
*  Author              :  
*  Originated          :
*
*  Description         :  Interfaces exposed for App Manager module for maintaining 
*                         common cmaf app life cycle available in appmgr 
*                         server and client.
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

#ifdef DEBUG
#define APPMGR_ENTRY_DBG(x)	printf("\n APPMGR CMAF Common Entry :: "); printf x; printf("\n")
#define APPMGR_EXIT_DBG(x)	printf("\n APPMGR CMAF Common Exit :: "); printf x; printf("\n")
#define APPMGR_ERROR_DBG(x)	printf("\n APPMGR CMAF Common Error :: "); printf x; printf("\n")
#define APPMGR_DBG(x)	printf("\n APPMGR CMAF Common :: "); printf x; printf("\n")
#else
#define APPMGR_ENTRY_DBG(x)
#define APPMGR_EXIT_DBG(x)
#define APPMGR_ERROR_DBG(x)
#define APPMGR_DBG(x)
#endif

#ifndef APPMGR_UNIT_TEST
#ifndef APIMalloc
	#define APIMalloc malloc
#endif

/*Defining APIFree just to avoid confusion.*/
#ifndef APIFree
	#define APIFree free
#endif

#endif

static APPMGR_CMAF_REQUEST_HANDLER f_cmaf_request_handler = NULL;

static STATUS priv_readSystemString(SYSTEMSTRING_Handle handle, uint8_t **value, uint32_t *length);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_RegisterCMAFRequestHandler
* Description   :   Registers Application cmaf request Handler
*
* Parameters    :   IN: appTag & handler
*
* Returns       :   void
*
*****************************************************************************/
void APPMGR_Client_RegisterCMAFRequestHandler(_in_ APP_TAG appTag, _in_ APPMGR_CMAF_REQUEST_HANDLER handler)
{
	APPMGR_ENTRY_DBG(("APPMGR_Client_RegisterCMAFRequestHandler"));
    f_cmaf_request_handler = handler;
	APPMGR_EXIT_DBG(("APPMGR_Client_RegisterCMAFRequestHandler"));
}

//#ifdef UNIT_TEST
//void APPMGR_RequestReplyHandler(APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *replyData)
//{
//	APPMGR_DBG(("APPMGR_RequestReplyHandler with cmaf_req_type[%d] requestId[%d] appHandle[%d] cmaf_req_status[%d]",cmaf_req_type, replyData->requestId, replyData->appHandle, replyData->status));
//}
//#endif /* UNIT_TEST */

void APPMGR_Internal_SendCMAFRequestStatus(void *appTag, APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *replyData)
{
	APPMGR_ENTRY_DBG(("APPMGR_Internal_SendCMAFRequestStatus with cmaf_req_type[%d] ",cmaf_req_type));
//#ifdef UNIT_TEST	
//	if(f_cmaf_request_handler == NULL)
//	{
//		APPMGR_Client_RegisterCMAFRequestHandler(NULL, APPMGR_RequestReplyHandler);
//	}
//#endif /* UNIT_TEST */
	if(f_cmaf_request_handler != NULL && replyData != NULL)
	{
		switch(cmaf_req_type)
		{
			case APPMGR_CMAF_Launch_Request:
			case APPMGR_CMAF_Destroy_Request:
			case APPMGR_CMAF_Install_Request:
			case APPMGR_CMAF_Uninstall_Request:
			{			
				APPMGR_DBG(("APPMGR_Internal_SendCMAFRequestStatus calling registered callback with requestId[%d] appHandle[%d] cmaf_req_status[%d]  ",
					replyData->requestId, replyData->appHandle, replyData->status));
				(f_cmaf_request_handler)(cmaf_req_type, replyData);				
			}
			break;

			default:
			{
				APPMGR_DBG(("APPMGR_Internal_SendCMAFRequestStatus : in default , not taking any action. req type [%d]",cmaf_req_type));
				
			}
			break;
		}		
		
	}
	APPMGR_EXIT_DBG(("APPMGR_Internal_SendCMAFRequestStatus"));
}



STATUS APPMGR_Client_AppParamCreate(APPMGR_ApplicationParametersHandle* handle)
{
	STATUS status = ERROR;
	APPMGR_Param_Bag * bag;

	APPMGR_ENTRY_DBG(("APPMGR_Client_AppParamCreate"));
	APPMGR_DBG(("&handle=%p", handle));

	if(handle == NULL)
	{
		APPMGR_ERROR_DBG(("Invalid parameter"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else
	{
		APPMGR_DBG(("APPMGR_Client_AppParamCreate"));
		bag = (APPMGR_Param_Bag *) APIMalloc(sizeof(APPMGR_Param_Bag));
		if (bag == NULL)
		{
			APPMGR_ERROR_DBG(("Cannot allocate bag !!!"));
		}
		else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_Create((SYSTEMUTIL_HDL_ClientID_t)0U, bag, (SYSTEMUTIL_HDL_Handle_t*)handle)))
		{
			APPMGR_ERROR_DBG(("Cannot create handle !!!"));
		}
		else
		{
			bag->applicationType = APPTYPE_UNKNOWN;
			bag->BundleURL = SYSTEMSTRING_NULL_HANDLE;
			status = OK;
		}
	}
	APPMGR_EXIT_DBG(("APPMGR_Client_AppParamCreate"));
	return status;
}



STATUS APPMGR_Client_AppParamDelete(APPMGR_ApplicationParametersHandle params)
{
	STATUS status = ERROR;
	bool isValid = false;
	APPMGR_Param_Bag* bag;
	SYSTEMUTIL_HDL_Handle_t handle = (SYSTEMUTIL_HDL_Handle_t)params;

	APPMGR_ENTRY_DBG(("APPMGR_Client_AppParamDelete"));
	APPMGR_DBG(("params=%p", params));

  	(void)SYSTEMUTIL_HDL_IsValidHandle(handle, &isValid);
	if (!isValid)
	{
		APPMGR_ERROR_DBG(("Invalid system handle"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(handle, (void**)&bag)))
	{
		APPMGR_ERROR_DBG(("Cannot get object from handle !!"));
	}
	else if (bag == NULL)
	{
		APPMGR_ERROR_DBG(("bag already empty !"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else
	{
		if (bag->BundleURL != SYSTEMSTRING_NULL_HANDLE)
		{
			if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Destroy(bag->BundleURL)))
			{
				APPMGR_ERROR_DBG(("error while destroying ManifestURI SystemStringof handle %p", handle));
			}
		}

		APIFree(bag);

		if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_UnlockHandle(handle)))
		{
			APPMGR_ERROR_DBG(("Cannot unlock object from handle !!"));
		}
		else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_Destroy(handle)))
		{
			APPMGR_ERROR_DBG(("error in destroying handle %p", handle));
		}
		else
		{
			APPMGR_DBG(("system handle %p destroyed", handle));
			status = OK;
		}
  	}

	APPMGR_EXIT_DBG(("APPMGR_Client_AppParamDelete"));
	return status;
}

STATUS APPMGR_Client_AppSetStringProperty(APPMGR_ApplicationParametersHandle params,
                                                              APPMGR_Application_DataPropId propId,
                                                              SYSTEMSTRING_Handle property)
{
	STATUS status = ERROR;
	bool isValid = false;
	APPMGR_Param_Bag * bag;
	SYSTEMUTIL_HDL_Handle_t handle = (SYSTEMUTIL_HDL_Handle_t)params;
	APPMGR_ENTRY_DBG(("APPMGR_Client_AppSetStringProperty"));
	APPMGR_DBG(("params=%p, propId=%d", params, propId));

	if(property == SYSTEMSTRING_NULL_HANDLE)
	{
		APPMGR_ERROR_DBG(("Invalid parameter"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else
	{
		APPMGR_DBG(("APPMGR_Client_AppSetStringProperty"));
		(void)SYSTEMUTIL_HDL_IsValidHandle(handle, &isValid);
		if (!isValid)
		{
			APPMGR_ERROR_DBG(("Invalid system handle"));
			status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
		}
		else if ((!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_IsClonable(property, &isValid))) || (!isValid))
		{
			APPMGR_ERROR_DBG(("Property is not a clonable system string !!!"));
		}
		else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(handle, (void**)&bag)))
		{
			APPMGR_ERROR_DBG(("Cannot get object from handle !!"));
		}
		else if (bag == NULL)
		{
			APPMGR_ERROR_DBG(("param bag is NULL."));
			status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
		}
		else
		{
			switch (propId)
			{
			case APPMGR_Application_DataPropId_SystemString_ApplicationBundleUrl:
				APPMGR_DBG(("Cloning system util string handle [%p]",property));
				if(bag->BundleURL != SYSTEMSTRING_NULL_HANDLE)
				{
					APPMGR_ERROR_DBG(("Property BundleUrl already set"));
				}
				else if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Clone(property, &bag->BundleURL)))
				{
					APPMGR_ERROR_DBG(("Cloning failed !!!"));
				}
				else
				{
					status = OK;
				}
			  break;
			default:
				APPMGR_ERROR_DBG(("Propriety %d cannot be set as parameters", propId));
				status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
			  break;
			}
			if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_UnlockHandle(handle)))
			{
				status = ERROR;
				APPMGR_ERROR_DBG(("Not able to unlock handle"));
			}
		}
	}

	APPMGR_EXIT_DBG(("APPMGR_Client_AppSetStringProperty"));
	return status;
}

STATUS APPMGR_Client_AppGetStringProperty(APPMGR_ApplicationHandle application_handle, 
							APPMGR_Application_DataPropId propId, SYSTEMSTRING_Handle* stringHandle)
{
	STATUS status = ERROR;
	ApplicationInfo *appInfo = NULL;
	uint8_t *stringValue = NULL;

	APPMGR_ENTRY_DBG(("APPMGR_Client_AppGetStringProperty"));

	if (stringHandle == NULL)
	{
		APPMGR_ERROR_DBG(("Invalid parameter StringHandle is NULL!"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(application_handle == 0U || application_handle == APPMGR_OBJECT_ILLEGAL_HANDLE)
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%u]", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(NULL == (appInfo = APPMGR_Internal_getCachedAppInfo(application_handle)))
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%u], no such installed application.", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else
	{
		APPMGR_DBG(("application_handle = %p, propId = %u", application_handle, propId));
		switch(propId)
		{
			case APPMGR_Application_DataPropId_SystemString_Icon_Path:
				if(appInfo->editorialData.numIconInfos > 0)
				{
					stringValue = appInfo->editorialData.IconInfos[0].location;
				}
				break;
			case APPMGR_Application_DataPropId_SystemString_ApplicationName:
				if(appInfo->editorialData.numNameInfos > 0)
				{
					stringValue = appInfo->editorialData.names[0].name;
				}
				break;
			case APPMGR_Application_DataPropId_SystemString_ApplicationVersion:
				stringValue = appInfo->version;
				break;
			case APPMGR_Application_DataPropId_SystemString_RootPath:
				stringValue = appInfo->signallingData.transportData.rootDir;
				break;
			case APPMGR_Application_DataPropId_SystemString_StartObject:
				stringValue = appInfo->signallingData.transportData.startObject;
				break;
			case APPMGR_Application_DataPropId_SystemString_BaseURI:
				stringValue = appInfo->signallingData.transportData.URI;
				break;
			case APPMGR_Application_DataPropId_SystemString_AppDescription:
				if(appInfo->editorialData.numDescInfos > 0)
				{
					stringValue = appInfo->editorialData.descriptions[0].desc;
				}
				break;
			default:
				stringValue = NULL;
				APPMGR_ERROR_DBG(("Unknown property demanded of Application Manager"));
				status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
				break;
		}
		if(stringValue == NULL)
		{
			APPMGR_ERROR_DBG(("property not available."));
		}
		else if(!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Create((const uint8_t *) stringValue,
			(uint8_t) strlen((const char*)stringValue),
			SYSTEMSTRING_ENCODING_UTF8,
			SYSTEMLANG_ANY,
			true,
			stringHandle)))
		{
			APPMGR_ERROR_DBG(("SYSTEMSTRING_Create failed!"));
		}
		else
		{
			status = OK;
			APPMGR_DBG(("string value : %s", stringValue));
		}
		
	}
	APPMGR_EXIT_DBG(("APPMGR_Client_AppGetStringProperty (status %d)",status));
	return (status);
}

STATUS APPMGR_Client_AppSetIntegerProperty(APPMGR_ApplicationParametersHandle params,
                                                               APPMGR_Application_DataPropId propId,
                                                               LONG property)
{
	STATUS status = ERROR;
	bool isValid = false;
	APPMGR_Param_Bag * bag;
	SYSTEMUTIL_HDL_Handle_t handle = (SYSTEMUTIL_HDL_Handle_t)params;
	APPMGR_ENTRY_DBG(("APPMGR_Client_AppSetIntegerProperty"));
	APPMGR_DBG(("params=%p, propId=%d, property=%d", params, propId, property));

	(void)SYSTEMUTIL_HDL_IsValidHandle(handle, &isValid);
	if (!isValid)
	{
		APPMGR_ERROR_DBG(("Invalid system handle"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(handle, (void**)&bag)))
	{
		APPMGR_ERROR_DBG(("Cannot lock object from handle !!"));
	}
	else if (bag == NULL)
	{
		APPMGR_ERROR_DBG(("Empty bag in system handle !!!"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else
	{
		switch (propId)
		{
		case APPMGR_Application_DataPropId_Int_ApplicationType:
		  if (property != (int)APPTYPE_HTML)
		  {
			APPMGR_ERROR_DBG(("%d is not a valid application type", property));
		  }
		  else
		  {
			bag->applicationType = (AppType)property;
			status = OK;
		  }
		  break;
		default:
			APPMGR_ERROR_DBG(("Propriety %d cannot be set as parameters", propId));
			status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
		  break;
		}

		if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_UnlockHandle(handle)))
		{
			status = ERROR;
			APPMGR_ERROR_DBG(("Not able to unlock handle"));
		}
	}
	APPMGR_EXIT_DBG(("APPMGR_Client_AppSetIntegerProperty"));
	return status;
}

STATUS APPMGR_Client_AppGetIntProperty(APPMGR_ApplicationHandle application_handle,
                                                    APPMGR_Application_DataPropId propId, uint32_t* value)
{
	STATUS status = ERROR;
	ApplicationInfo *appInfo = NULL;

	APPMGR_ENTRY_DBG(("APPMGR_Client_AppGetIntProperty"));

	if (value == NULL)
	{
		APPMGR_ERROR_DBG(("NULL parameter"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(application_handle == 0U || application_handle == APPMGR_OBJECT_ILLEGAL_HANDLE)
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p]", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(NULL == (appInfo = APPMGR_Internal_getCachedAppInfo(application_handle)))
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p], no such installed application.", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else
	{
		status = OK;
		APPMGR_DBG(("application_handle = [%p], propId = [%u]", application_handle, propId));
		switch(propId)
		{
			case APPMGR_Application_DataPropId_Int_DownloadState:
				*value = (uint32_t)appInfo->downLoadState;
				break;
			case APPMGR_Application_DataPropId_Int_ProviderID:
				*value = (uint32_t)appInfo->providerID;
				break;
			case APPMGR_Application_DataPropId_Int_AppID:
				*value = (uint32_t)appInfo->appID;
				break;
			case APPMGR_Application_DataPropId_Int_ApplicationType:
				*value = (uint32_t)appInfo->type;
				break;
			case APPMGR_Application_DataPropId_Int_TransportProtocol:
				*value = (uint32_t)appInfo->signallingData.transportData.protocol;
				break;
			default:
				status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
				APPMGR_ERROR_DBG(("Unknown property demanded off Application Manager"));
				break;
		}
		APPMGR_DBG(("status : [%u], int value : [%u]", status,*value));
		
	}
	APPMGR_EXIT_DBG(("APPMGR_Client_AppGetIntProperty (status : %u)",status));
	return status;
}

STATUS APPMGR_Client_AppGetPrivateData(APPMGR_ApplicationHandle application_handle,
                                                    SYSTEMSTRING_Handle primaryKey,
                                                    SYSTEMSTRING_Handle secondaryKey,
                                                    SYSTEMSTRING_Handle* stringHandle)
{

	
	uint8_t *pKeyValue = NULL, *sKeyValue = NULL;
	uint32_t pKeyLength =0, sKeyLength = 0;
	ApplicationInfo *appInfo = NULL;
	STATUS status = ERROR;
	uint8_t *stringValue = NULL;
	
	if (stringHandle == NULL || primaryKey == SYSTEMSTRING_NULL_HANDLE 
		|| secondaryKey == SYSTEMSTRING_NULL_HANDLE)
	{
		APPMGR_ERROR_DBG(("Invalid string handle(s)"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(application_handle == 0U || application_handle == APPMGR_OBJECT_ILLEGAL_HANDLE)
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p]", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(NULL == (appInfo = APPMGR_Internal_getCachedAppInfo(application_handle)))
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p], no such installed application.", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(appInfo->signallingData.privateData == NULL)
	{
	       APPMGR_DBG(("no private data for the application"));
	}
	else if(OK != priv_readSystemString(primaryKey, &pKeyValue, &pKeyLength))
	{
		APPMGR_ERROR_DBG(("invalid primary key [%u]", primaryKey));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(OK != priv_readSystemString(secondaryKey, &sKeyValue, &sKeyLength))
	{
		APPMGR_ERROR_DBG(("invalid secondary key [%u]", secondaryKey));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else
	{
		ULONG i;
    	for(i = 0; i < appInfo->signallingData.numPrivateData; i++)
    	{
    		if(strcmp((const char *)appInfo->signallingData.privateData[i].PrimaryKey, (const char *)pKeyValue) == 0)
    		{
    			ULONG j;
    			for( j = 0; j < appInfo->signallingData.privateData[i].numAttributes; j++)
    			{
    				if(strcmp((const char *)appInfo->signallingData.privateData[i].name[j], (const char *)sKeyValue) == 0)
    				{
    					stringValue = appInfo->signallingData.privateData[i].value[j];
						break;
    				}
    			}
    		}

			if(NULL != stringValue)
			{
				break;
			}
	    }
		
		if(stringValue == NULL)
		{
			APPMGR_ERROR_DBG(("property not available."));
		}
		else if(!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Create((const uint8_t *) stringValue,
			(uint8_t) strlen((const char*)stringValue),
			SYSTEMSTRING_ENCODING_UTF8,
			SYSTEMLANG_ANY,
			true,
			stringHandle)))
		{
			APPMGR_ERROR_DBG(("SYSTEMSTRING_Create failed!"));
		}
		else
		{
			status = OK;
			APPMGR_DBG(("string value : %s", stringValue));
		}

	}
	return status;
}

static STATUS priv_readSystemString(SYSTEMSTRING_Handle handle, uint8_t **value, uint32_t *length)
{
	uint32_t actualSize = 0;
	uint32_t maxSize = 0;
	STATUS status = ERROR;
	uint8_t *strVal = NULL;

	*length = 0U;
	*value = NULL;
	
       APPMGR_DBG(("priv_readSystemString"));
	if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_GetByteLength(handle,
		SYSTEMSTRING_ENCODING_UTF8,
		&maxSize)))
	{
		APPMGR_ERROR_DBG(("SYSTEMSTRING_GetByteLength failed"));
	}
	else if(maxSize == 0)
	{
		APPMGR_ERROR_DBG(("0 length string."));
		*length = 0U;
		*value = NULL;
	}
	else if(NULL == (strVal = (uint8_t *) APIMalloc(maxSize + 1)))
	{
		APPMGR_ERROR_DBG(("memory allocation failed"));
	}
	else if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_GetBytes(handle,
	                                               SYSTEMSTRING_ENCODING_UTF8,
	                                               maxSize,
	                                               &actualSize,
	                                               strVal)))
	{
		APPMGR_ERROR_DBG(("SYSTEMSTRING_GetBytes failed"));
	}
	else if(actualSize == 0U)
	{
	    APPMGR_DBG(("empty string"));
		*length = 0U;
		APIFree(strVal);
		strVal = NULL;
		*value = NULL;
	}
	else
	{
	    APPMGR_DBG(("string length [%u]",actualSize));
		*length = actualSize;
		strVal[actualSize] = 0U;
		status = OK;
	    APPMGR_DBG(("string value [%s]",strVal));
		*value = strVal;
	}

	return status;
}

STATUS APPMGR_Client_AppGetPrimaryKeyCount(APPMGR_ApplicationHandle application_handle, ULONG *count)
{
	ApplicationInfo *appInfo;
	STATUS status = ERROR;
	
	if(application_handle == 0U || application_handle == APPMGR_OBJECT_ILLEGAL_HANDLE)
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p]", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(count == NULL)
	{
		APPMGR_ERROR_DBG(("invalid input."));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(NULL == (appInfo = APPMGR_Internal_getCachedAppInfo(application_handle)))
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p], no such installed application.", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(appInfo->signallingData.privateData == NULL)
	{
	    APPMGR_ERROR_DBG(("no private data for the application"));
		*count = 0U;
		status = OK;
	}
	else
	{
		*count = appInfo->signallingData.numPrivateData;
		status = OK;
	}

	return status;
}

STATUS APPMGR_Client_AppGetAllPrimaryKeys(APPMGR_ApplicationHandle application_handle, 
													SYSTEMSTRING_Handle *primaryKeys_array, ULONG count)
{
	ApplicationInfo *appInfo;
	STATUS status = ERROR;
	uint8_t *stringValue = NULL;
	
	if(application_handle == 0U || application_handle == APPMGR_OBJECT_ILLEGAL_HANDLE)
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p]", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(count == 0 || primaryKeys_array == NULL)
	{
		APPMGR_ERROR_DBG(("invalid input. count [%u] primaryKeys array [%p]",count,primaryKeys_array));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(NULL == (appInfo = APPMGR_Internal_getCachedAppInfo(application_handle)))
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p], no such installed application.", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(appInfo->signallingData.privateData == NULL)
	{
	       APPMGR_ERROR_DBG(("no private data for the application"));
	}
	else
	{
		ULONG i;
	    for(i = 0; i < appInfo->signallingData.numPrivateData && i < count; i++)
	    {
	    	stringValue = appInfo->signallingData.privateData[i].PrimaryKey;
			if(!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Create((const uint8_t *) stringValue,
				(uint8_t) strlen((const char*)stringValue),
				SYSTEMSTRING_ENCODING_UTF8,
				SYSTEMLANG_ANY,
				true,
				&primaryKeys_array[i])))
			{
				APPMGR_ERROR_DBG(("SYSTEMSTRING_Create failed for index [%u], aborting.",i));
				status = ERROR;
				break;
			}
			else
			{
				APPMGR_DBG(("string value : %s", stringValue));
				status = OK;
			}	    	
	    }
	}
	return status;
}

STATUS APPMGR_Client_AppGetSecondaryKeyCount(APPMGR_ApplicationHandle application_handle, 
														SYSTEMSTRING_Handle primaryKey, ULONG *count)
{
	ApplicationInfo *appInfo;
	uint8_t **pKeyValue;
	uint32_t pKeyLength;
	STATUS status = ERROR;
	
	if (primaryKey == SYSTEMSTRING_NULL_HANDLE )
	{
		APPMGR_ERROR_DBG(("Invalid primary key handle"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(application_handle == 0U || application_handle == APPMGR_OBJECT_ILLEGAL_HANDLE)
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p]", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(count == NULL)
	{
		APPMGR_ERROR_DBG(("invalid input."));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(NULL == (appInfo = APPMGR_Internal_getCachedAppInfo(application_handle)))
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p], no such installed application.", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(appInfo->signallingData.privateData == NULL)
	{
	    APPMGR_ERROR_DBG(("no private data for the application"));
		*count = 0U;
	}
	else if(OK != priv_readSystemString(primaryKey, &pKeyValue, &pKeyLength))
	{
		APPMGR_ERROR_DBG(("invalid primary key [%u]", primaryKey));
	}
	else
	{
		ULONG i;
	    	for(i = 0; i < appInfo->signallingData.numPrivateData; i++)
	    	{
	    		if(strcmp((const char *)appInfo->signallingData.privateData[i].PrimaryKey, (const char *)pKeyValue) == 0)
	    		{
	    			*count = appInfo->signallingData.privateData[i].numAttributes;
					status = OK;
					break;
	    		}
	    	}
	}

	return status;
}

STATUS APPMGR_Client_AppGetAllSecondaryKeys(APPMGR_ApplicationHandle application_handle, 
	SYSTEMSTRING_Handle primaryKey, SYSTEMSTRING_Handle *secondaryKeys_array, SYSTEMSTRING_Handle *values_array, 
	ULONG count)
{
	ApplicationInfo *appInfo;
	STATUS status = ERROR;
	uint8_t *stringValue = NULL, *stringKey = NULL;
	uint8_t **pKeyValue;
	uint32_t pKeyLength;
	
	if (primaryKey == SYSTEMSTRING_NULL_HANDLE )
	{
		APPMGR_ERROR_DBG(("Invalid primary key handle"));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(application_handle == 0U || application_handle == APPMGR_OBJECT_ILLEGAL_HANDLE)
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p]", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(count == 0 || secondaryKeys_array == NULL || values_array == NULL)
	{
		APPMGR_ERROR_DBG(("invalid input. count [%u] keys array [%p], values array [%p]",
			count,secondaryKeys_array,values_array));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(NULL == (appInfo = APPMGR_Internal_getCachedAppInfo(application_handle)))
	{
		APPMGR_ERROR_DBG(("invalid application_handle [%p], no such installed application.", application_handle));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else if(appInfo->signallingData.privateData == NULL)
	{
	    APPMGR_DBG(("no private data for the application"));
	}
	else if(OK != priv_readSystemString(primaryKey, &pKeyValue, &pKeyLength))
	{
		APPMGR_ERROR_DBG(("invalid primary key [%u]", primaryKey));
		status = APPMGR_CLIENT_STATUS_INVALIDPARAMS;
	}
	else
	{
		ULONG i;
	    	for(i = 0; i < appInfo->signallingData.numPrivateData; i++)
	    	{
	    		if(strcmp((const char *)appInfo->signallingData.privateData[i].PrimaryKey, (const char *)pKeyValue) == 0)
	    		{
	    			ULONG j;
	    			for( j = 0; j < appInfo->signallingData.privateData[i].numAttributes && j < count; j++)
	    			{
    					stringValue = appInfo->signallingData.privateData[i].value[j];
    					stringKey = appInfo->signallingData.privateData[i].name[j];
					if(!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Create((const uint8_t *) stringValue,
						(uint8_t) strlen((const char*)stringValue),
						SYSTEMSTRING_ENCODING_UTF8,
						SYSTEMLANG_ANY,
						true,
						&secondaryKeys_array[j])))
					{
						APPMGR_ERROR_DBG(("SYSTEMSTRING_Create failed for 'value' index [i(%u),j(%u)], aborting.",i,j));
						status = ERROR;
						break;
					}
					else if(!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Create((const uint8_t *) stringKey,
						(uint8_t) strlen((const char*)stringKey),
						SYSTEMSTRING_ENCODING_UTF8,
						SYSTEMLANG_ANY,
						true,
						&values_array[j])))
					{
						APPMGR_ERROR_DBG(("SYSTEMSTRING_Create failed for 'key' index [i(%u),j(%u)], aborting.",i,j));
						status = ERROR;
						break;
					}
					else
					{
						APPMGR_DBG(("key : [%s], value : [%s]", stringKey, stringValue));
						status =OK;
					}	    	
	    			}
				break;
	    		}
	    	}

	}
	return status;
}

