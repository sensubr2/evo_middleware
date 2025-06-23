/*****************************************************************************
*  Copyright (c) 2006  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS IP Application Manager for IP components
*  Task/Module Name    :
*  File Name           :  appip.c
*  Author              :  SHIV KEDIA
*  Originated          :
*
*  Description         :  Generic interface for IP between the NDS iPG/iADK applications
*                         and interactive application engines. Note the terms:
*                         'Application' : Content that is to be executed on the STB (e.g. Java)
*                         'Engine' : The software that executes the application (e.g. JVM)
*
*                      :
*
******************************************************************************
*
*
******************************************************************************/

#include <string.h>
#ifdef FEATURE_IP_SUPPORT

#include "type.h"
#include "apitype.h"
/**/
#include "device.h"

#if API >= 40
#include "xtvtypes.h"  /* general type information */
#include "tv_core.h"  /*  The middleware vendor provides tv_core.h to define the structures used for storing private data. */
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "hditype.h"
#include "apiofs.h"
#include "apioig.h"
#include "apisvm.h"
#include "apiprov.h"
#include "apierror.h"
#include "apiofs.h"
#include "appip.h"
 /**/

/* IP callbacks function pointers */
static APPMGR_IP_CALLBACK_FN	f_IP_getServerInfoList 			= NULL;
static APPMGR_IP_CALLBACK_FN	f_IP_destoryServerInfoList		= NULL;
static APPMGR_IP_CALLBACK_FN	f_IP_getDiagnostics	 			= NULL;
static APPMGR_IP_CALLBACK_FN	f_IP_getInetAddressList	 		= NULL;
static APPMGR_IP_CALLBACK_FN	f_IP_octEventHandler 			= NULL;
static APPMGR_IP_CALLBACK_FN	f_IP_SetDiagErrorInfo      		= NULL;
static APPMGR_IP_CALLBACK_FN	f_oigSendRequest				= NULL;
static APPMGR_IP_CALLBACK_FN	f_oigEventHandler 				= NULL;
static APPMGR_IP_CALLBACK_FN	f_oig_getResponseData      		= NULL;
static APPMGR_IP_CALLBACK_FN	f_oigCancelRequest				= NULL;
static APPMGR_IP_CALLBACK_FN	f_oig_freeResponseData			= NULL;
static APPMGR_IP_CALLBACK_FN	f_ip_provision_info_data    = NULL;
static APPMGR_IP_CALLBACK_FN	f_ServerStatusHandler 		= NULL;
static APPMGR_IP_CALLBACK_FN	f_IP_destoryIPAddList 		= NULL;
static APPMGR_IP_CALLBACK_FN	f_IP_getDiagErrorInfoList 		= NULL;
static APPMGR_IP_CALLBACK_FN	f_IP_destoryDiagErrorInfoList	= NULL;
static APPMGR_IP_CALLBACK_FN    f_getIPConnectionStatus         = NULL;
static APPMGR_IP_CALLBACK_FN    f_getMulticastGroupAddress      = NULL;
static APPMGR_IP_CALLBACK_FN    f_sendPingRequest               = NULL;
static APPMGR_IP_CALLBACK_FN    f_sendNameResolutionRequest     = NULL;
static APPMGR_IP_CALLBACK_FN    f_PingRequestStatusHandler      = NULL;
static APPMGR_IP_CALLBACK_FN    f_NameResolutionRequestStatusHandler    = NULL;

/*****************************************************************************
*
* Function Name	 :   APPMGRRegisterIPCallbacks
* Description    :   API to register new IP package interfaces . 
*
* Returns        :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegisterIPCallbacks(APPMGR_IP_CALLBACK_ENTRY *callbackList)
{
    STATUS ret = OK;

    if (callbackList == NULL)
    {
        ret = PARAMETER_ERROR;
    }
    else
    {
        do{
            if (callbackList->opId != APPMGR_CB_IP_TERMINATOR)
            {
                switch(callbackList->opId)
                {
                   case APPMGR_CB_GET_SERVER_INFO_LIST:
                        {
                            f_IP_getServerInfoList = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_DESTORY_SERVER_INFO_LIST:
                        {
                            f_IP_destoryServerInfoList = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_IP_GET_DIAGNOSTICS:
                        {
                            f_IP_getDiagnostics = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_IP_GET_INET_ADDRESS_LIST:
                        {
                            f_IP_getInetAddressList= callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_IP_OCT_EVENT_HANDLER:
                        {
                            f_IP_octEventHandler = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_OIG_SEND_REQUEST:
                        {
                            f_oigSendRequest = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_OIG_EVENT_HANDLER:
                        {
                            f_oigEventHandler = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_OIG_GET_RESPONSE_DATA:
                        {
                            f_oig_getResponseData = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_OIG_CANCEL_REQUEST:
                        {
                            f_oigCancelRequest = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_OIG_FREE_RESPONSE_DATA:
                        {
                            f_oig_freeResponseData = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_IP_SET_DIAGNOSTICS_ERROR_INFO:
                        {
                            f_IP_SetDiagErrorInfo = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_GET_DIAG_ERROR_INFO_LIST:
                        {
                        f_IP_getDiagErrorInfoList = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_DESTORY_DIAG_ERROR_INFO_LIST:
                        {
                        f_IP_destoryDiagErrorInfoList = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_GET_PROVISION_INFO:
                        {
                            f_ip_provision_info_data = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_SERVER_STATUS_HANDLER:
                        {
                            f_ServerStatusHandler = callbackList->callback;
                        }
                        break;
                    case APPMGR_CB_DESTORY_IP_ADD_LIST:
                        {
                            f_IP_destoryIPAddList = callbackList->callback;
                        }
                        break;

                    case APPMGR_CB_GET_IP_CONNECTION_STATUS:
                    {
                        f_getIPConnectionStatus = callbackList->callback;
                    }
                    break;

                    case APPMGR_CB_GET_MULTICAST_GROUP_ADDRESS:
                    {
                        f_getMulticastGroupAddress = callbackList->callback;
                    }
                    break;

                    case APPMGR_CB_SEND_PING_REQUEST:
                    {
                            f_sendPingRequest = callbackList->callback;
                    }
                    	break;

                    case APPMGR_CB_SEND_NAME_RESOLUTION_REQUEST:
                    {
                            f_sendNameResolutionRequest= callbackList->callback;
                    }
                    break;
                        
                    case APPMGR_CB_PING_REQUEST_STATUS_HANDLER:
                    {
                            f_PingRequestStatusHandler = callbackList->callback;
                    }
                    break;

                    case APPMGR_CB_NAME_RESOLUTION_REQUEST_STATUS_HANDLER:
                    {
                            f_NameResolutionRequestStatusHandler = callbackList->callback;
                    }
                    break;
                    default:
                    {
                        ret = FEATURE_NOT_SUPPORTED;
                    }
                    break;
                };
                callbackList++;
            }
        } while (callbackList->opId != APPMGR_CB_IP_TERMINATOR);
    }
    return ret;
}

/*****************************************************************************
*
* Function Name :   APPMGRIPInvokeOperation
* Description   :   API to use new IP interfaces. 
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGRIPInvokeOperation(ULONG opId, void * data)
{
    STATUS                  ret = FEATURE_NOT_SUPPORTED;
    APPMGR_IP_CALLBACK_FN   fnPtr = NULL;

    switch(opId)
    {
        case APPMGR_CB_GET_SERVER_INFO_LIST:
        {
            fnPtr = f_IP_getServerInfoList;
        }
        break;
        case APPMGR_CB_DESTORY_SERVER_INFO_LIST:
        {
            fnPtr = f_IP_destoryServerInfoList;
        }
        break;
        case APPMGR_CB_IP_GET_DIAGNOSTICS:
        {
            fnPtr = f_IP_getDiagnostics;
        }
        break;
        case APPMGR_CB_IP_GET_INET_ADDRESS_LIST:
        {
            fnPtr = f_IP_getInetAddressList;
        }
        break;
        case APPMGR_CB_IP_OCT_EVENT_HANDLER:
        {
            fnPtr = f_IP_octEventHandler;
        }
        break;
        case APPMGR_CB_OIG_SEND_REQUEST:
        {
            fnPtr = f_oigSendRequest;
        }
        break;
        case APPMGR_CB_OIG_EVENT_HANDLER:
        {
            fnPtr = f_oigEventHandler;
        }
        break;
        case APPMGR_CB_OIG_GET_RESPONSE_DATA:
        {
            fnPtr = f_oig_getResponseData;
        }
        break;
        case APPMGR_CB_OIG_CANCEL_REQUEST:
        {
            fnPtr = f_oigCancelRequest;
        }
        break;
        case APPMGR_CB_OIG_FREE_RESPONSE_DATA:
        {
            fnPtr = f_oig_freeResponseData;
        }
        break;
        case APPMGR_CB_IP_SET_DIAGNOSTICS_ERROR_INFO:
        {
        fnPtr  =  f_IP_SetDiagErrorInfo;
        }
        break;
        case APPMGR_CB_GET_DIAG_ERROR_INFO_LIST:
        {
            fnPtr = f_IP_getDiagErrorInfoList;
        }
        break;
        case APPMGR_CB_DESTORY_DIAG_ERROR_INFO_LIST:
        {
            fnPtr = f_IP_destoryDiagErrorInfoList;
        }
        break;
        case APPMGR_CB_GET_PROVISION_INFO:
        {
            fnPtr = f_ip_provision_info_data;
        }
        break;
        case APPMGR_CB_SERVER_STATUS_HANDLER:
        {
            fnPtr = f_ServerStatusHandler;
        }
        break;
        case APPMGR_CB_DESTORY_IP_ADD_LIST:
        {
            fnPtr = f_IP_destoryIPAddList;
        }
        break;
        case APPMGR_CB_GET_IP_CONNECTION_STATUS:
        {
            fnPtr = f_getIPConnectionStatus; 
        }
        break;   

        case APPMGR_CB_GET_MULTICAST_GROUP_ADDRESS:
        {
            fnPtr = f_getMulticastGroupAddress; 
        }
        break;
        case APPMGR_CB_SEND_PING_REQUEST:
        {
            fnPtr = f_sendPingRequest; 
        }
        break;

        case APPMGR_CB_SEND_NAME_RESOLUTION_REQUEST:
        {
            fnPtr = f_sendNameResolutionRequest; 
        }
        break;

        case APPMGR_CB_PING_REQUEST_STATUS_HANDLER:
        {
            fnPtr = f_PingRequestStatusHandler; 
        }
        break;

        case APPMGR_CB_NAME_RESOLUTION_REQUEST_STATUS_HANDLER:
        {
            fnPtr = f_NameResolutionRequestStatusHandler;
        }
        break;

        default:
        {
            fnPtr = NULL;
        }
        break;
    };

    if (fnPtr != NULL)
    {
        ret = fnPtr(opId, data);
    }

    return ret;
}
#endif /* FEATURE_IP_SUPPORT */



