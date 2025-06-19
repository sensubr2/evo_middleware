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
*  File Name           :  appmgr_rpc_server.c
*  Author              :  Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Generic interface between the NDS iPG/iADK applications
*                         and interactive application engines. Note the terms:
*                         'Application' : Content that is to be executed on the STB (e.g. Java)
*                         'Engine' : The software that executes the application (e.g. JVM)
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   Feb 06 2007 16:26:10  $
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
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "process.h"
#include "apievent.h"
#include "api_ieng.h"

#include "system_common.h"
#include "systemutil_handle.h"
#include "systemstring.h"

/* For prototype of debugmessage() */
#include "applog.h"

#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
#include "string.h"
#include "type.h"
#include "apitype.h"
#include "api_ieng.h"
#include "apiofs.h"
#endif

#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "appstoreclient.h"
#ifdef FEATURE_CMAF
#include "appmgr_client_internal.h"

#endif
#endif

#ifdef ENABLE_ANDROID_SUPPORT
#include "ashmem_wrapper.h"
#endif

#include "apierror.h"
#include "apiplay.h"
#include "mediaplayer.h"

static IPCUTIL_CLIENT_HANDLE client_handle = 0xFFFF;

typedef struct {
    BOOLEAN                         used;
    APPMGR_CONTENT_TYPE             contentType;
    APPMGR_VERSION_CALLBACK         version;
    APPMGR_STATE_CALLBACK           state;
    APPMGR_START_CALLBACK           start;
    APPMGR_HIDE_CALLBACK            hide;
    APPMGR_REDRAW_CALLBACK          redraw;
    APPMGR_HANDLE_TRIGGER_CALLBACK  handleTrigger;
    APPMGR_HANDLE_ERROR_CODE_CALLBACK errorCode;
    APPMGR_ENGINE_TYPE             engineType;
    APPMGR_HANDLE_LOW_MEMORY_CALLBACK    lowMemoryHandler;
    APPMGR_MESSAGE_RECEIVED_CALLBACK messageReceived;
    APPMGR_SHOWVIEW_CALLBACK         showView;
    APPMGR_HIDEVIEW_CALLBACK         hideView;
} ENGINE;

static ENGINE registeredEngines = {{0}};
static APPMGR_ALARM_EVENT_HANDLER alarm_handler = NULL;
static const EVENTHDL *handler_list = NULL;
#ifdef FEATURE_OVERLAY_APP
static APPENG_STATE_CHANGE_HANDLER f_state_change_handler = NULL;
static APPMGR_PROPERTY_CHANGE_HANDLER f_property_change_handler = NULL;
static APPENG_MESSAGE_NOTIFY_HANDLER f_message_notify_handler = NULL;
static APPMGR_GRAPHICS_PLANE_PARAM f_app_gfx_plane_info = {0};
#endif
#if defined(FEATURE_CMAF) && defined(FEATURE_APPSTORE)
static APPMGR_ConfigureKeysRequestListener f_configure_keys_listener = NULL;
#endif
static SYSTEMUTIL_CTX_Context   appmgr_event_context;
static SYSTEMITC_API_QUEUE     appmgr_event_queue;


#ifdef DEBUG
#if 0 /* This should not be part of normal Debug build */
#define APPMGR_ENTRY_DBG(x) printf("\n APPMGR RPC-Client Entry :: "); printf x; printf("\n")
#define APPMGR_EXIT_DBG(x)  printf("\n APPMGR RPC-Client Exit :: "); printf x; printf("\n")
#endif
#define APPMGR_ERROR_DBG(x) printf("\n APPMGR RPC-Client Error :: "); printf x; printf("\n")
#define APPMGR_DBG(x)   printf("\n APPMGR RPC-Client :: "); printf x; printf("\n")
#else
#define APPMGR_ENTRY_DBG(x)
#define APPMGR_EXIT_DBG(x)
#define APPMGR_ERROR_DBG(x)
#define APPMGR_DBG(x)
#endif
#define DUMMY_APP_TAG 0x10 /*TODO :: should come from config file... There is only one engine here.*/

IPCUTIL_CLIENT_HANDLE getClientHandle()
{
    return client_handle;
}

SYSTEM_STATUS AppMgr_RPC_Client_RequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    APPMGR_ENTRY_DBG(("AppMgr_RPC_Client_RequestHandler"));

    switch(req_id)
    {
        case APPMGR_RPC_MSG_ID_APP_START:
            {
                APPMGR_START_DATA   start;
                UBYTE shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
                UBYTE *shm_data     = NULL;
                uint32_t unique_key    = 0;
                uint16_t urlLength = 0;
                uint16_t appType = 0;
                STATUS status = ERROR;
#ifdef FEATURE_NGBH_SUPPORT
                ULONG extraInfolen = 0;
#endif

                /* APPMGR_START_DATA+ URL size + Actual URL + Extra Info Size (NGB) + AppType  */
                APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_START"));
                /* Structure */
                pl = IPCUtil_DeSerializeData(pl, (uint8_t *)&start, sizeof(APPMGR_START_DATA));
                pl = IPCUtil_DeserializeUint16(pl, &urlLength);
                /* URL */
                start.szStartURL = malloc(urlLength + 1);
                if (urlLength > APPMGR_MAX_URL_LENGTH_FOR_IPC)
                {
                    pl = IPCUtil_DeserializeUint32(pl, &unique_key);
                    APPMGR_SHARED_MEM_KEY_CREATE(shm_key, APPMGR_RPC_MSG_ID_APP_START, (unsigned int)unique_key);
                    shm_data = (UBYTE*)APPMGRRPC_MapSharedMemory(shm_key, urlLength);
                    if (shm_data != NULL)
                    {
                        memcpy(start.szStartURL, (uint8_t*)shm_data, (urlLength+1));
                        APPMGRRPC_UnmapSharedMemory(shm_key);
                    }
                }
                else
                {
                    pl = IPCUtil_DeSerializeString(pl, start.szStartURL);
                }
                /* NGB Extra info */
#ifdef FEATURE_NGBH_SUPPORT
                pl = IPCUtil_DeserializeUint32(pl, &extraInfolen);
                if(extraInfolen)
                {
                    start.extraInfo = malloc(extraInfolen + 1); /*Where to release this mem..?*/
                    if(start.extraInfo)
                    {
                        pl = IPCUtil_DeSerializeString(pl, start.extraInfo);
                        APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_START client-->extra Info = %s\n",
                                    start.extraInfo));
                    }
                }
#endif
                pl = IPCUtil_DeserializeUint16(pl, &appType);
                APPMGR_DBG(("urlLength[%d] szStartURL[%s] engine_type[%d]\n ",
                            urlLength, start.szStartURL, start.engine_type));
                APPMGR_DBG(("area_tag[0x%x] offscreen_area_tag[0x%x]\n",
                            start.area_tag, start.offscreen_area_tag));
                APPMGR_DBG(("protect_still_plane[%d] video_shown[%d] is_overlay_app[%d]\n",
                            start.protect_still_plane,start.video_shown,start.is_overlay_app ));
                APPMGR_DBG(("onscreen_plane_id[0x%x] offscreen_plane_id[0x%x] client_gfx_hndl[%d]\n",
                            start.onscreen_plane_id, start.offscreen_plane_id, start.client_gfx_hndl));

                if(registeredEngines.start != NULL)
                {
                    status = (registeredEngines.start) (start.appHandle, &start);
                }
                else
                {
                    APPMGR_ERROR_DBG((" AppMgr_RPC_Client_RequestHandler: \
                                APPMGR_RPC_MSG_ID_APP_START   registeredEngines.start is NULL"));
                }
                free(start.szStartURL);
                IPCUtil_AllocateMessage(msg, sizeof(uint32_t), 0);
                *(msg->msg_id) = APPMGR_RPC_MSG_ID_APP_START;
                IPCUtil_SerializeUint32(msg, status);
            }
            break;

        case APPMGR_RPC_MSG_ID_APP_STOP:
        {
            APPMGR_APP_DESTROY_PARAMS appDestroyParams={0};
            ULONG *self_msg = NULL;
            ULONG len = 0;


            APPMGR_DBG(("AppMgr_RPC_Client_RequestHandler -> APPMGR_RPC_MSG_ID_APP_STOP"));
            SYSTEM_STATUS   stat = 0;

            pl = IPCUtil_DeserializeUint32(pl, &appDestroyParams.appHandle);
            pl = IPCUtil_DeserializeUint32(pl, &appDestroyParams.launchPrevApp);
            pl = IPCUtil_DeserializeUint32(pl, &appDestroyParams.isForceStopNeeded);

            len = sizeof(ULONG) * 3;

            self_msg = (ULONG*) malloc(len);
            if(self_msg)
            {
                *self_msg = appDestroyParams.appHandle;
                *(self_msg + 1) = appDestroyParams.launchPrevApp;
                *(self_msg + 2) = appDestroyParams.isForceStopNeeded;

                stat = SYSTEMITC_API_PostEvent(&appmgr_event_queue, APPMGR_RPC_MSG_ID_APP_STOP, (void *)self_msg, len);
                APPMGR_DBG(("AppMgr_RPC_Client_RequestHandler -> APPMGR_RPC_MSG_ID_APP_STOP stat[%ld]", stat));
                free(self_msg);

                IPCUtil_AllocateMessage(msg, sizeof(uint32_t), 0);
                *(msg->msg_id) = APPMGR_RPC_MSG_ID_APP_STOP;
                IPCUtil_SerializeUint32(msg, OK);
            }
        }
        break;
#ifdef FEATURE_CMAF
        case APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS:
        {
            APPMGR_CMAF_Request_Type cmaf_req_type = APPMGR_CMAF_Invalid_Request;
            APPMGR_Request_Reply_Data replyData = {0};
            ULONG *self_msg = NULL;
            ULONG len = 0;
            SYSTEM_STATUS   stat = 0;

            APPMGR_DBG(("AppMgr_RPC_Client_RequestHandler() --> APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS"));

            pl = IPCUtil_DeserializeUint32(pl, &cmaf_req_type);
            pl = IPCUtil_DeserializeUint32(pl, &replyData.requestId);
            pl = IPCUtil_DeserializeUint32(pl, &replyData.appHandle);
            pl = IPCUtil_DeserializeUint32(pl, &replyData.status);

            APPMGR_DBG(("APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS deserilaize cmaf_req_type[%d] requestId[%d] appHandle[%d] cmaf_req_status[%d] ",cmaf_req_type, replyData.requestId, replyData.appHandle, replyData.status));

            len = sizeof(ULONG) * 4;
            self_msg = (ULONG*) malloc(len);
            if(self_msg)
            {
                *self_msg = cmaf_req_type;
                *(self_msg + 1) = replyData.requestId;
                *(self_msg + 2) = replyData.appHandle;
                *(self_msg + 3) = replyData.status;


                stat = SYSTEMITC_API_PostEvent(&appmgr_event_queue, APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS, (void *)self_msg, len);
                APPMGR_DBG(("AppMgr_RPC_Client_RequestHandler -> APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS stat[%ld]", stat));
                free(self_msg);
            }

            IPCUtil_AllocateMessage(msg, sizeof(uint32_t), 0);
            *(msg->msg_id) = APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS;
            IPCUtil_SerializeUint32(msg, OK);
        }
        break;


        case APPMGR_RPC_MSG_ID_APP_HIDE_VIEW:
        {
            ULONG appHandle = APPMGR_OBJECT_ILLEGAL_HANDLE;
            APPMGR_APP_HIDEVIEW_PARAMS hideViewParams = {0};

            APPMGR_DBG(("AppMgr_RPC_Client_RequestHandler -> APPMGR_RPC_MSG_ID_APP_HIDE_VIEW"));

            pl = IPCUtil_DeserializeUint32(pl, &appHandle);

            /* Calling hideView callback of the engine */
            if(registeredEngines.hideView!= NULL)
            {
                APPMGR_DBG((" AppMgr_RPC_Client_RequestHandler() --> APPMGR_RPC_MSG_ID_APP_HIDE_VIEW calling engine hideiew cb with appHandle[%d] ",appHandle));
                registeredEngines.hideView( appHandle , &hideViewParams);
            }
            else
            {
                APPMGR_ERROR_DBG((" AppMgr_RPC_Client_RequestHandler() --> APPMGR_RPC_MSG_ID_APP_HIDE_VIEW registeredEngines.hideview is NULL"));
            }

            IPCUtil_AllocateMessage(msg, sizeof(uint32_t), 0);
            *(msg->msg_id) = APPMGR_RPC_MSG_ID_APP_HIDE_VIEW;
            IPCUtil_SerializeUint32(msg, OK);
        }
        break;

        case APPMGR_RPC_MSG_ID_APP_SHOW_VIEW:
        {
            ULONG appHandle = APPMGR_OBJECT_ILLEGAL_HANDLE;
            APPMGR_APP_SHOWVIEW_PARAMS showViewParams = {0};

            APPMGR_DBG(("AppMgr_RPC_Client_RequestHandler -> APPMGR_RPC_MSG_ID_APP_SHOW_VIEW"));

            pl = IPCUtil_DeserializeUint32(pl, &appHandle);

            /* Calling showView callback of the engine */
            if(registeredEngines.showView!= NULL)
            {
                APPMGR_DBG((" AppMgr_RPC_Client_RequestHandler() --> APPMGR_RPC_MSG_ID_APP_SHOW_VIEW calling engine showView cb with appHandle[%d] ",appHandle));
                registeredEngines.showView( appHandle, &showViewParams );
            }
            else
            {
                APPMGR_ERROR_DBG((" AppMgr_RPC_Client_RequestHandler() --> APPMGR_RPC_MSG_ID_APP_SHOW_VIEW registeredEngines.showView is NULL"));
            }
            IPCUtil_AllocateMessage(msg, sizeof(uint32_t), 0);
            *(msg->msg_id) = APPMGR_RPC_MSG_ID_APP_SHOW_VIEW;
            IPCUtil_SerializeUint32(msg, OK);
        }
#endif /* FEATURE_CMAF */
        break;
        case APPMGR_RPC_MSG_ID_EVENT:
        {

            if(handler_list != NULL)
            {
                uint32_t event_id = 0;
                uint16_t payload_len = 0;
                void *payload = NULL;
                STATUS status = STATUS_NOT_HANDLED;
                const EVENTHDL *h;

                pl = IPCUtil_DeserializeUint32(pl, &event_id);
                pl = IPCUtil_DeserializeUint16(pl, &payload_len);

                if(payload_len != 0)
                {
                    payload = malloc(payload_len);
                    pl = IPCUtil_DeSerializeData(pl, payload, payload_len);
                }
                APPMGR_DBG((" AppMgr_RPC_Client_RequestHandler()--> case: APPMGR_RPC_MSG_ID_EVENT"));
                APPMGR_DBG(("event_id = [%ld]\n payload_len = [%d]\n payload = [%x]\n", event_id, payload_len, payload));

                h = handler_list;

                while(h->Handler)
                {
                    if ((event_id & h->event_mask) == h->event)  /* found handler */
                    {
                        if(h->ProxyHandler != NULL)
                        {
                            status = (*h->ProxyHandler)(event_id, payload);
                        }
                        else
                        {
                            APPMGR_ERROR_DBG(("ProxyHandler was NULL!!!!!"));
                        }
                        /*STATUS_CONTINUE will now be handled by AppMgrEventDispatcherThread*/
                        /*STATUS_DEFER_DEFAULT means no processing needed in client side*/
                        if (status == OK)
                        {

                            /* Consumable by the handler - post in event queue */
                            SYSTEM_STATUS   stat = 0;
                            uint8_t *buf = NULL;
                            buf = malloc(payload_len + sizeof(uint16_t) +sizeof(uint32_t));
                            if(buf != NULL)
                            {
                                (void )memcpy(buf, (void *)(&event_id), sizeof(uint32_t));/*event id also will be part of payload*/
                                (void )memcpy( (buf + sizeof(uint32_t)), (void *)(&payload_len), sizeof(uint16_t));/*next is payload length*/
                                if(payload_len != 0)
                                {
                                    (void )memcpy((buf + sizeof(uint32_t) + sizeof(uint16_t))/*first four bytes is for event id*/, payload, payload_len);
                                }
                                stat = SYSTEMITC_API_PostEvent(&appmgr_event_queue, APPMGR_RPC_MSG_ID_EVENT, buf, (payload_len + sizeof(uint32_t) + sizeof(uint16_t)));
                                free(buf);
                            }
                            else
                            {
                                APPMGR_ERROR_DBG(("Couldn't post to event queue!!!! buf allocation failed !!!"));
                            }
                            break;
                        }
                        else if(status == STATUS_CONTINUE)
                        {
                            /*Assumption that last handler in the list returns OK then only this event will be posted in event thread queue.*/
                            /*Reason - Duplicate events cannot be posted in event thread queue.*/
                            h++;
                            continue;
                        }
                        else if(status == STATUS_DEFER_DEFAULT)
                        {
                            break;
                        }
                        else
                        {
                            APPMGR_ERROR_DBG(("UnExpected status exit from the current handler list"));
                            break;
                        }
                    }
                    else
                    {
                        /* It is not the handler for the this event, try next
                           handler */
                        h++;
                    }
                }

                IPCUtil_AllocateMessage(msg, sizeof(uint32_t), 0);
                *(msg->msg_id) = APPMGR_RPC_MSG_ID_EVENT;
                IPCUtil_SerializeUint32(msg, status);
                APPMGR_DBG((" AppMgr_RPC_Client_RequestHandler()--> case: APPMGR_RPC_MSG_ID_EVENT"));
                APPMGR_DBG(("status = [%d]\n", status));


                free(payload);
            }
        }
        break;

        case APPMGR_RPC_MSG_ID_HIDE_COMPLETE:
            APPMGR_DBG(("APPMGR_RPC_MSG_ID_HIDE_COMPLETE"));
            break;

        case APPMGR_RPC_MSG_ID_REGISTER_GRAPHICS_CALLBACK:
            APPMGR_DBG(("APPMGR_RPC_MSG_ID_REGISTER_GRAPHICS_CALLBACK"));
            break;

        case APPMGR_RPC_MSG_ID_APP_VISIBILITY_CHANGE:
            APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_VISIBILITY_CHANGE"));
            break;

        case APPMGR_RPC_MSG_ID_APP_STATE_CHANGE:
            APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_STATE_CHANGE"));
            break;

        case APPMGR_RPC_MSG_ID_APP_PROPERTY_CHANGE:
            APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_PROPERTY_CHANGE"));
            break;

        case APPMGR_RPC_MSG_ID_ALARM_RESPONSE:
        {
            APPMGR_DBG(("APPMGR_RPC_MSG_ID_ALARM_RESPONSE"));
            STATUS status = ERROR;
            uint16_t msg_len = 0;
            status = (alarm_handler)();

            msg_len += sizeof(uint32_t);
            IPCUtil_AllocateMessage(msg, msg_len, 0);
            *(msg->msg_id) = APPMGR_RPC_MSG_ID_ALARM_RESPONSE;
            IPCUtil_SerializeUint32(msg, status);
            APPMGR_DBG((" AppMgr_RPC_Client_RequestHandler()--> case: APPMGR_RPC_MSG_ID_ALARM_RESPONSE"));
            APPMGR_DBG(("status = [%d]\n", status));
        }
        break;
#ifdef FEATURE_NGBH_SUPPORT
#ifdef FEATURE_APPSTORE
        case APPMGR_RPC_MSG_ID_CATLOGUE_EVENT:
            {
                ULONG catEvent = 0;
                ULONG reqHandle = 0;
                ULONG *self_msg = NULL;
                ULONG len = 0;
                ULONG filelen = 0;
                UBYTE *fileData = NULL;
                uint16_t msg_len = 0;

                APPMGR_DBG(("APPMGR_RPC_MSG_ID_CATLOGUE_EVENT--> Start\n"));
                pl = IPCUtil_DeserializeUint32(pl, &catEvent);
                pl = IPCUtil_DeserializeUint32(pl, &reqHandle);
                len = sizeof(ULONG) * 2;

                self_msg = malloc(len);
                if(self_msg)
                {
                    *self_msg = catEvent;
                    *(self_msg + 1) = reqHandle;
                    APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPSTORE_CATLOGUE_EVENT-->Sending SelfEvent event = %u handle = %u \n", catEvent,reqHandle ));
                    SYSTEMITC_API_PostEvent(&appmgr_event_queue, APPMGR_RPC_MSG_ID_CATLOGUE_EVENT, self_msg, len);
                    free(self_msg);
                }

                msg_len += sizeof(uint32_t);
                IPCUtil_AllocateMessage(msg, msg_len, 0);
                *(msg->msg_id) = APPMGR_RPC_MSG_ID_CATLOGUE_EVENT;
                IPCUtil_SerializeUint32(msg, OK);
                APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPSTORE_CATLOGUE_EVENT---> Ends\n"));
            }
            break;
            case APPMGR_RPC_MSG_ID_APPDOWNLOAD_EVENT:
                {
                    ULONG downloadEvent = 0;
                    uint16_t msg_len = 0;

                    pl = IPCUtil_DeserializeUint32(pl, &downloadEvent);
                    APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPDOWNLOAD_EVENT-Appmgrclient event = %u \n", downloadEvent));
                    SYSTEMITC_API_PostEvent(&appmgr_event_queue, APPMGR_RPC_MSG_ID_APPDOWNLOAD_EVENT, &downloadEvent, sizeof(downloadEvent));

                    msg_len += sizeof(uint32_t);
                    IPCUtil_AllocateMessage(msg, msg_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_APPDOWNLOAD_EVENT;
                    IPCUtil_SerializeUint32(msg, OK);
                    break;
                }
#endif
#endif

#ifdef FEATURE_CMAF
#ifdef FEATURE_APPSTORE
    case APPMGR_RPC_MSG_ID_APPLICATION_INSTALL_RESPONSE:
    {
        STATUS status = ERROR;
        ULONG *self_msg = NULL;
        ULONG len = 0;
        SYSTEM_STATUS   sys_status = 0;
        APPMGR_Request_Reply_Data replyData;

        APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPLICATION_INSTALL_RESPONSE\n"));
        memset(&replyData,0,sizeof(APPMGR_Request_Reply_Data));
        status = APPMGR_Internal_Client_AppInstallResponse(pl,&replyData);

        len = sizeof(ULONG) * 4;
        self_msg = (ULONG*) malloc(len);
        if(self_msg)
        {
            *self_msg = APPMGR_CMAF_Install_Request;
            *(self_msg + 1) = replyData.requestId;
            *(self_msg + 2) = replyData.appHandle;
            *(self_msg + 3) = replyData.status;

            sys_status = SYSTEMITC_API_PostEvent(&appmgr_event_queue, APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS, (void *)self_msg, len);
                APPMGR_DBG(("APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS self post status [%ld]", sys_status));
            free(self_msg);
        }


        IPCUtil_AllocateMessage(msg, sizeof(uint32_t), 0);
        *(msg->msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_INSTALL_RESPONSE;
        IPCUtil_SerializeUint32(msg, status);
        break;
    }
    case APPMGR_RPC_MSG_ID_APPLICATION_UNINSTALL_RESPONSE:
    {
        STATUS status = ERROR;
        ULONG *self_msg = NULL;
        ULONG len = 0;
        SYSTEM_STATUS   sys_status = 0;
        APPMGR_Request_Reply_Data replyData;

        APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPLICATION_UNINSTALL_RESPONSE\n"));
        memset(&replyData,0,sizeof(APPMGR_Request_Reply_Data));
        status = APPMGR_Internal_Client_AppUninstallResponse(pl,&replyData);
        len = sizeof(ULONG) * 4;
        self_msg = (ULONG*) malloc(len);

        if(self_msg)
        {
            *self_msg = APPMGR_CMAF_Uninstall_Request;
            *(self_msg + 1) = replyData.requestId;
            *(self_msg + 2) = replyData.appHandle;
            *(self_msg + 3) = replyData.status;

            sys_status = SYSTEMITC_API_PostEvent(&appmgr_event_queue, APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS, (void *)self_msg, len);
                APPMGR_DBG(("APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS self post status [%ld]", sys_status));
            free(self_msg);
        }

        IPCUtil_AllocateMessage(msg, sizeof(uint32_t), 0);
        *(msg->msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_UNINSTALL_RESPONSE;
        IPCUtil_SerializeUint32(msg, status);
        break;
    }
#endif
#endif
        default:
            break;
    }
    APPMGR_EXIT_DBG(("AppMgr_RPC_Client_RequestHandler"));
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS APPMGR_RPC_Client_EventListener (uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    APPMGR_ENTRY_DBG(("APPMGR_RPC_Client_EventListener"));
    switch(event_id)
    {
#ifdef FEATURE_OVERLAY_APP
        case APPMGR_RPC_MSG_ID_APP_STATE_CHANGE:
            {
                APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_STATE_CHANGE"));
                uint32_t application_handle;
                APPMGR_APP_STATE current_state;
                APPMGR_APP_STATE previous_state;

                pl = IPCUtil_DeserializeUint32(pl, &application_handle);
                pl = IPCUtil_DeserializeUint32(pl, &current_state);
                pl = IPCUtil_DeserializeUint32(pl, &previous_state);
                APPMGR_DBG((" APPMGR_RPC_Client_EventListener()--> case: APPMGR_RPC_MSG_ID_APP_STATE_CHANGE"));
                APPMGR_DBG(("current_state = [%d]\n, previous_state = [%d]\n", current_state, previous_state));
                if(f_state_change_handler != NULL)
                    (f_state_change_handler)(application_handle, previous_state, current_state);
            }
            break;
        case APPMGR_RPC_MSG_ID_APP_PROPERTY_CHANGE:
            {
                APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_PROPERTY_CHANGE"));
                uint32_t application_handle;
                uint32_t property_type;

                pl = IPCUtil_DeserializeUint32(pl, &application_handle);
                //TODO :: check sizeof enum
                pl = IPCUtil_DeserializeUint32(pl, &property_type);
                APPMGR_DBG((" APPMGR_RPC_Client_EventListener()--> case: APPMGR_RPC_MSG_ID_APP_PROPERTY_CHANGE"));
                APPMGR_DBG(("application_handle = [%d]\n, property_type = [%d]\n", application_handle, property_type));

                if(f_state_change_handler != NULL)
                    (f_property_change_handler)(application_handle ,property_type);
            }
            break;
        case APPMGR_RPC_MSG_ID_APP_VISIBILITY_CHANGE:
            {
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
                APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_VISIBILITY_CHANGE"));
                int32_t visibility;
                MEDIAPLAYER_STREAMING_INFO  streaming_info = { 0 };
                STATUS status;
                CONTEXT_ID context_id = 0;
			
                pl = IPCUtil_DeserializeInt32(pl, &visibility);

                APPMGR_DBG((" APPMGR_RPC_Client_EventListener()--> case: APPMGR_RPC_MSG_ID_GRAPHICS_NOTIFY"));
                APPMGR_DBG(("client_id = [%d], visibility = [%d] plane_handle = [0x%x] callback_fn = [0x%x]\n", f_app_gfx_plane_info.client_id, visibility, f_app_gfx_plane_info.plane_handle, f_app_gfx_plane_info.callback_fn));
					
                if(f_app_gfx_plane_info.callback_fn == NULL)
                {
                    break;
                }

                ENGAPIContextGetPrimaryContextID(&context_id);
                status = ENGAPIMEDIAPLAYERGetCurrentStreamingInfo (context_id, &streaming_info);
                if (status == OK && (streaming_info.content_type==MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY && (streaming_info.play_state!=MEDIAPLAYER_STATE_PLAY_STOPPED && streaming_info.play_state!=MEDIAPLAYER_STATE_PLAY_STOPPING)) ) {
                	break;
                }

                (f_app_gfx_plane_info.callback_fn)(f_app_gfx_plane_info.client_id,f_app_gfx_plane_info.plane_handle,visibility);
#endif
            }
            break;
        case APPMGR_RPC_MSG_ID_APP_MESSAGE:
            {
                APPMGR_APP_MESSAGE_DATA message_data = {0};
                void *addr = NULL;
                int        fd;

                APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_MESSAGE"));
                pl = IPCUtil_DeserializeUint32(pl, &message_data.message_id);
                pl = IPCUtil_DeserializeUint32(pl, &message_data.application_handle);
                pl = IPCUtil_DeserializeUint32(pl, &message_data.sender_application_id);
                pl = IPCUtil_DeserializeUint32(pl, &message_data.sender_provider_id);
                pl = IPCUtil_DeserializeUint32(pl, &message_data.message_size);
                message_data.message_payload = malloc(message_data.message_size + 1);
                if(message_data.message_payload != NULL)
                {
#ifdef ENABLE_ANDROID_SUPPORT
                    fd = android_shm_open((const char*)APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY, 0, false);
#else
                    fd = shm_open(APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY, O_RDONLY, 0777);
#endif
                    if (fd == -1)
                    {
                        APPMGR_ERROR_DBG(("shm_open failed\n"));
                    }
                    else
                    {
                        addr = mmap(0, message_data.message_size, PROT_READ,
                                   MAP_SHARED, fd, 0);
                        if (addr == (void *) -1)
                        {
                            APPMGR_ERROR_DBG(("mmap failed\n"));
                            addr = NULL;
                        }
                        else
                        {
                            memcpy(message_data.message_payload, addr, message_data.message_size);
                        }
                    }
                }
                /*unlink the shared memory now*/
#ifdef ENABLE_ANDROID_SUPPORT
                android_shm_unlink((const char*)APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY, false);
#else
                shm_unlink(APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY);
#endif

                APPMGR_DBG((" APPMGR_RPC_Client_EventListener()--> case: APPMGR_RPC_MSG_ID_APP_PROPERTY_CHANGE"));
                APPMGR_DBG(("message_data.message_id = [%d]\n message_data.application_handle = [%d]\n message_data.sender_application_id = [%d]\n", message_data.message_id, message_data.application_handle, message_data.sender_application_id));
                APPMGR_DBG(("message_data.sender_provider_id = [%d]\n, message_data.message_size = [%d]\n message_payload = [%s]\n", message_data.sender_provider_id, message_data.message_size, message_data.message_payload));
                if(f_state_change_handler != NULL)
                    (f_message_notify_handler)(&message_data);

                free(message_data.message_payload);
            }
            break;
#endif

        /*TODO :: uncomment me after updating apiipc.h*/
        #if 0
        case APPMGR_RPC_MSG_HANDLE_LOW_MEMORY:
            {
                STATUS status = ERROR;
                APPMGR_DBG(("APPMGR_RPC_MSG_HANDLE_LOW_MEMORY"));
                if(registeredEngines.lowMemoryHandler != NULL)
                {
                    status = (registeredEngines.lowMemoryHandler) ();
                    APPMGR_DBG(("APPMGR_RPC_MSG_HANDLE_LOW_MEMORY status [%d]", status));
                }
                else
                {
                    APPMGR_DBG(("registeredEngines.lowMemoryHandler is NULL"));
                }
            }
            break;
        #endif
        case APPMGR_RPC_MSG_ID_SEND_CONFIG_KEYS:
        {
#if defined(FEATURE_CMAF) && defined(FEATURE_APPSTORE)
            APPMGR_CONFIGURE_KEYS_PARAMS message_data = {0};
            int    i;

            APPMGR_DBG(("APPMGR_RPC_MSG_ID_SEND_CONFIG_KEYS"));
            pl = IPCUtil_DeserializeUint16(pl, &message_data.keys_count);

            APPMGR_DBG(("APPMGR_RPC_MSG_ID_SEND_CONFIG_KEYS : keys_count = %d \n", message_data.keys_count));

            uint32_t msg_size = sizeof(uint32_t) *  message_data.keys_count;
            message_data.keys_list = malloc(msg_size + 1);
            if(message_data.keys_list != NULL)
            {
                pl = IPCUtil_DeSerializeData(pl, message_data.keys_list, msg_size);
                for(i =0; i < message_data.keys_count; i++)
                {
                    APPMGR_DBG(("APPMGR_RPC_MSG_ID_SEND_CONFIG_KEYS keys [%d]", message_data.keys_list[i]));
                }
                if(f_configure_keys_listener != NULL)
                {
                    (f_configure_keys_listener)(&message_data);
                }
                free(message_data.keys_list);
                message_data.keys_list = NULL;
            }
#endif/*#if defined(FEATURE_CMAF) && defined(FEATURE_APPSTORE)*/
        }
        break;

        default:
            break;
    }
    APPMGR_EXIT_DBG(("APPMGR_RPC_Client_EventListener"));
    return SYSTEMUTIL_STATUS_OK;
}

/*-------------------------------------------------------*/
static void *appmgr_Malloc (uint32_t aSize) {
  return malloc (aSize);
}


/*-------------------------------------------------------*/
static SYSTEM_STATUS appmgr_Free (void *aPtr) {
   free (aPtr);
   return 0;
}


/*-------------------------------------------------------*/
static int appmgr_PrintMsg (char *aMsg) {
  (void) aMsg;
  return 0;
}

/*-------------------------------------------------------*/
static int appmgr_PrintError (char *aMsg) {
  (void) aMsg;
  return 0;
}

static void* AppMgrEventDispatcherThread(void* data)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
#ifdef ENABLE_LP64_SUPPORT
    size_t pl_sz;
    uintptr_t event;
#else
    uint32_t pl_sz;
    uint32_t event;
#endif /*ENABLE_LP64_SUPPORT*/
    const EVENTHDL *h;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    APPMGR_ENTRY_DBG(("AppMgrEventDispatcherThread"));
    while(1)
    {

        status = SYSTEMITC_API_PendEvent(&appmgr_event_queue, SYSTEMITC_API_PEND_FOREVER);
        if (status == SYSTEMITC_OK)
        {
            /* Read event*/
            pl_sz = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&appmgr_event_queue, &event, &pl[0], &pl_sz);

            if (status == SYSTEMITC_OK)
            {
                switch(event)
                {
                    case APPMGR_RPC_MSG_ID_EVENT:
                    {
                        if(handler_list != NULL)
                        {
                            ULONG event_id;
                            USHORT payload_len;
                            h = handler_list;
                            (void)memcpy((void *)&event_id, pl, sizeof(ULONG));/*first four bytes in payload is for event id*/
                            (void)memcpy((void *)&payload_len, (pl + sizeof(ULONG)), sizeof(USHORT));/*next is payload length*/

                            while(h->Handler)
                            {
                                if ((event_id & h->event_mask) == h->event)  /* found handler */
                                {
                                    if(payload_len != 0)
                                    {
                                        status = (*h->Handler)(event_id, (pl + sizeof(ULONG) + sizeof(USHORT)));/*first four bytes in payload is for event id*/
                                    }
                                    else
                                    {
                                        status = (*h->Handler)(event_id, NULL);/*first four bytes in payload is for event id*/
                                    }
                                    if (status == OK)
                                    {
                                        /* Consumed by the handler - Do not pass to any other
                                        handler */
                                        break;
                                    }
                                    else if (status == STATUS_DEFER_DEFAULT)
                                    {
                                        APPMGR_ERROR_DBG(("This event shouldn't reach here!!!!"));
                                        break;
                                    }
                                    else if (status == STATUS_CONTINUE)
                                    {
                                        /* Handled by the current handler, needs to be passed on
                                        to the other handlers in the same Engine also, so
                                        continue in the same loop */
                                        h++;
                                    }
                                    else
                                    {
                                        break;
                                    }
                                }
                                else
                                {
                                    /* It is not the handler for the this event, try next
                                    handler */
                                    h++;
                                }
                            }
                        }
                    }
                    break;
                    case APPMGR_RPC_MSG_ID_APP_STOP:
                    {
                        APPMGR_APP_DESTROY_PARAMS appDestroyParams={0};
                        ULONG *msg = pl;

                        APPMGR_DBG((" AppMgrEventDispatcherThread() --> APPMGR_RPC_MSG_ID_APP_STOP"));
                        appDestroyParams.appHandle = *msg;
                        appDestroyParams.launchPrevApp = *(msg + 1);
                        appDestroyParams.isForceStopNeeded = *(msg + 2);
                        if(registeredEngines.hide != NULL)
                        {
                            APPMGR_DBG((" AppMgrEventDispatcherThread() --> APPMGR_RPC_MSG_ID_APP_STOP calling engine hide cb with appHandle[%d] launchPrevApp[%d]",appDestroyParams.appHandle, appDestroyParams.launchPrevApp));
                            status = registeredEngines.hide(appDestroyParams.appHandle, &appDestroyParams);
                        }
                        else
                        {
                            APPMGR_ERROR_DBG((" AppMgrEventDispatcherThread() --> APPMGR_RPC_MSG_ID_APP_STOP registeredEngines.hide is NULL"));
                        }
                    }
                    break;
#ifdef FEATURE_CMAF
                    case APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS:
                    {
                        APPMGR_CMAF_Request_Type cmaf_req_type = APPMGR_CMAF_Invalid_Request;
                        APPMGR_Request_Reply_Data replyData = {0};
                        ULONG *msg = pl;


                        APPMGR_DBG((" AppMgrEventDispatcherThread() --> APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS"));
                        cmaf_req_type = *msg;
                        replyData.requestId = *(msg + 1);
                        replyData.appHandle = *(msg + 2);
                        replyData.status = *(msg + 3);
                        APPMGR_DBG((" AppMgrEventDispatcherThread() --> APPMGR_RPC_MSG_ID_CMAF_REQUEST_STATUS with cmaf_req_type[%d] requestId[%d] appHandle[%d] cmaf_req_status[%d]",cmaf_req_type, replyData.requestId, replyData.appHandle, replyData.status));
                        APPMGR_Internal_SendCMAFRequestStatus(NULL, cmaf_req_type, &replyData);

                    }
                    break;
#endif /* FEATURE_CMAF */
#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
                    case APPMGR_RPC_MSG_ID_CATLOGUE_EVENT:
                    {
                        ULONG event_id = 0;
                        ULONG *msg = pl;
                        CatalogPageData catpayload = {0};
                        event_id = *msg;
                        catpayload.reqHandle = *(msg + 1);
                        APPMGR_DBG(("SARATH: APPMGR_RPC_MSG_ID_CATLOGUE_EVENT --> EventDispatcher-: event id = %u \n", event_id));
                        APPSTORE_CLIENT_HandleCatalogueEvent(event_id, &catpayload);
                        break;
                    }
                    case APPMGR_RPC_MSG_ID_APPDOWNLOAD_EVENT:
                        {
                            ULONG downloadEvent = 0;
                            ULONG *msg = pl;
                            downloadEvent = *msg;
                            APPMGR_DBG(("SARATH: APPMGR_RPC_MSG_ID_APPDOWNLOAD_EVENT->EvenDispatcher: event id = %u \n", downloadEvent));
                            APPSTORE_CLIENT_HandleDownloadEvent(downloadEvent, NULL); /*Local catalogue will be sent to the app for the time being.*/
                        }
                    break;
#endif
#endif
                    default:
                        APPMGR_DBG(("AppMgrEventDispatcherThread: default case event[%ld]", event));
                    break;
                }
            }
            else
            {
                APPMGR_ERROR_DBG(("AppMgrEventDispatcherThread: Failed to read the event queue"));
            }
        }
        else
        {
            APPMGR_ERROR_DBG(("AppMgrEventDispatcherThread: Failed to pend on event queue"));
        }
    }
    APPMGR_EXIT_DBG(("AppMgrEventDispatcherThread"));
    return NULL;
}

STATUS AppMgr_RPC_Client_Init(UBYTE *proc_name)
{
    STATUS stat = OK;
    static IPC_CLIENT_INFO client_info = {{0}};
    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t   bufferlen;
    SYSTEMUTIL_THR_Thread_t   appmgr_event_dispatcher_thread = SYSTEMUTIL_THR_INITIALIZER;
    UBYTE  section[4*MAX_IPC_NAME_LENGTH] = {0};
    UBYTE  key[4*MAX_IPC_NAME_LENGTH] = {0};

    if(NULL == proc_name)
    {
        APPMGR_ERROR_DBG((" proc_name is NULL \n"));
        return ERROR;
    }

    APPMGR_DBG(("proc_name Name is [%s] !!!!!\n", proc_name));

    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != status)
    {
        APPMGR_ERROR_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
    }
    else
    {
        bufferlen = MAX_IPC_NAME_LENGTH;
        snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_NAME", proc_name);
        snprintf(section, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONFIG", proc_name);

        APPMGR_DBG(("procName[%s] processConfig[%s] \n", key, section));
        status = SYSTEMCONFIG_GetStringValue(cfg_file, section, key, &bufferlen, client_info.process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            APPMGR_ERROR_DBG(("Can't Read process name \n"));
        }
        else
        {
            bufferlen = MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, MW_PROCESS_CONFIG_SECTION_ID,
                "MW_PROCESS_NAME", &bufferlen, client_info.server_process_name );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                APPMGR_ERROR_DBG(("Can't Read MW_PROCESS_NAME process name \n"));
            }
            else
            {
                bufferlen = MAX_IPC_NAME_LENGTH;
                status = SYSTEMCONFIG_GetStringValue( cfg_file, MW_PROCESS_CONFIG_SECTION_ID,
                    "MW_SERVER_APP_MGR_INTERFACE", &bufferlen, client_info.interface_name );
                if( SYSTEMCONFIG_STATUS_OK != status)
                {
                    APPMGR_ERROR_DBG(("Can't Read MW_SERVER_APP_MGR_INTERFACE interface name \n"));
                }
                else
                {
                    /* Read server index configured in process.cfg */
                    status = SYSTEMCONFIG_GetIntegerValue(cfg_file, MW_PROCESS_CONFIG_SECTION_ID,
                                                          "MW_SERVER_COMP_NAME_INDEX",
                                                          &client_info.server_comp_name_index);
                    if (SYSTEMCONFIG_STATUS_OK != status)
                    {
                        APPMGR_ERROR_DBG(("Can't Read MW_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
                    }
                    else
                    {
#ifdef FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT
                        snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_CLIENT_VERSION", proc_name );
                        status = SYSTEMCONFIG_GetIntegerValue(cfg_file, section, key, &client_info.version );
                        if (SYSTEMCONFIG_STATUS_OK != status)
#endif
                        {
                            client_info.version = getpid() + 1100;
                        }
                        client_info.req_handler = AppMgr_RPC_Client_RequestHandler;
                        client_info.event_handle = APPMGR_RPC_Client_EventListener;

                        client_handle = IPCClient_Create(&client_info);

                        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&appmgr_event_context, appmgr_Malloc,
                            appmgr_Free, appmgr_PrintMsg, appmgr_PrintError)))
                        {
                            stat = ERROR;
                            APPMGR_ERROR_DBG(("SYSTEMUTIL_CTX_ContextCreate Failed"));
                        }
                        else
                        {
                            if (SYSTEMITC_API_CreateEventQueue(&appmgr_event_queue) != SYSTEMITC_OK)
                            {
                                stat = ERROR;
                                APPMGR_ERROR_DBG(("SYSTEMITC_API_CreateEventQueue Failed"));
                            }
                            else
                            {
                                /*TODO :: check with NITIN :: set proper stacksize using SYSTEMUTIL_THR_SetStack as all handlers will be executed under this thread*/
                                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_SetDetachState(&appmgr_event_dispatcher_thread, SYSTEMUTIL_THR_STATE_JOINABLE)))
                                {
                                    stat = ERROR;
                                    APPMGR_ERROR_DBG(("SYSTEMUTIL_THR_SetDetachState failed !!!!!"));
                                }
                                else
                                {
                                    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Create(&appmgr_event_dispatcher_thread, "AppMgr_Event_Dispatcher_Thread",
                                                                    AppMgrEventDispatcherThread, (void*) NULL, appmgr_event_context)))
                                    {
                                        stat = ERROR;
                                        APPMGR_ERROR_DBG(("SYSTEMUTIL_THR_Create failed !!!!!"));
                                    }
                                    else
                                    {
                                        APPMGR_DBG(("AppMgr_Event_Dispatcher_Thread created succesfully !!!!!"));
#ifdef FEATURE_CMAF
                                        APPMGR_DBG(("initializing SYSTEMSTRING."));
                                        SYSTEMSTRING_Init();
#endif
                                    }
                                }
                            }
                        }
                    }
                 }
            }
        }
    }
    (void)SYSTEMCONFIG_CloseFile(cfg_file);


    return stat;
}

STATUS AppMgr_RPC_Client_Exit()
{
    APPMGR_ENTRY_DBG(("AppMgr_RPC_Client_Exit "));

    //AppMgr_WebkitBrowser_Exit();


    IPCClient_Term(client_handle);
    APPMGR_EXIT_DBG(("AppMgr_RPC_Client_Exit "));

    return OK;
}

STATUS APPMGRRegister (APPMGR_CONTENT_TYPE contentType,APPMGR_ENGINE_TYPE engineType, APP_TAG *appTag)
{
    APPMGR_ENTRY_DBG(("APPMGRRegister "));
    *appTag = DUMMY_APP_TAG;
    registeredEngines.used = TRUE;
    registeredEngines.contentType = contentType;
    registeredEngines.engineType = engineType;
    APPMGR_EXIT_DBG(("APPMGRRegister "));
    return OK;
}

STATUS APPMGRSetCallbacks (APP_TAG appTag, APPMGR_ENGINE_CALLBACKS *engineCallbacks )
{
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG(("APPMGRSetCallbacks "));
    if(engineCallbacks != NULL )
    {
        registeredEngines.version           = engineCallbacks->version;
        registeredEngines.state             = engineCallbacks->state;
        registeredEngines.start             = engineCallbacks->start;
        registeredEngines.hide              = engineCallbacks->stop;
        registeredEngines.redraw            = engineCallbacks->redraw;
        registeredEngines.handleTrigger     = engineCallbacks->handleTrigger;
        registeredEngines.errorCode         = engineCallbacks->errorCode;
        registeredEngines.lowMemoryHandler  = engineCallbacks->lowMemoryHandler;
        registeredEngines.messageReceived   = engineCallbacks->messageReceived;
        registeredEngines.showView          = engineCallbacks->showView;
        registeredEngines.hideView          = engineCallbacks->hideView;
        status = OK;
    }

    APPMGR_EXIT_DBG(("APPMGRSetCallbacks "));
    return status;
}

void APPMGRHideComplete(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_len = 0;
    uint16_t out_len = 0;

    APPMGR_ENTRY_DBG(("APPMGRHideComplete"));
    msg_len += sizeof(BOOLEAN); /*requestId*/
    msg_len += sizeof(BOOLEAN); /*appHandle*/
    msg_len += sizeof(ULONG); /*launchPrevApp*/
    msg_len += sizeof(ULONG); /*isEngineStopNeeded*/
    msg_len += sizeof(ULONG); /*isForceStopNeeded*/
    msg_len += sizeof(ULONG); /*status*/


    IPCUtil_AllocateMessage(&msg, msg_len, out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_HIDE_COMPLETE;

    if(appDestroyParams != NULL)
    {
        appDestroyParams->isEngineStopNeeded = TRUE; /*Set to TRUE to maintain legacy behaviour */

        IPCUtil_SerializeUint32(&msg, appDestroyParams->requestId);
        IPCUtil_SerializeUint32(&msg, appDestroyParams->appHandle);
        IPCUtil_SerializeUint32(&msg, appDestroyParams->launchPrevApp);
        IPCUtil_SerializeUint32(&msg, appDestroyParams->isEngineStopNeeded);
        IPCUtil_SerializeUint32(&msg, appDestroyParams->isForceStopNeeded);
        IPCUtil_SerializeUint32(&msg, appDestroyParams->status);
    }
    else
   {
          APPMGR_DBG(("APPMGRHideComplete received appDestroyParams[null] param error \n"));
   }


    IPCClient_SendMsg(client_handle, &msg);
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRHideComplete"));
}

STATUS APPMGRApplicationFinished (BOOLEAN exitAllInteractive)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_len = 0;
    uint16_t out_len = 0;
    BOOLEAN launchPrevApp=TRUE;
#ifdef FEATURE_CMAF
    ULONG requestId = 0;
    ULONG appHandle = APPMGR_OBJECT_ILLEGAL_HANDLE;
#endif
    STATUS status = ERROR;

    msg_len += sizeof(BOOLEAN); /*exitAllInteractive*/
    msg_len += sizeof(BOOLEAN); /*launchPrevApp*/
#ifdef FEATURE_CMAF
    msg_len += sizeof(ULONG); /*requestId*/
    msg_len += sizeof(ULONG); /*appHandle*/
#endif
    APPMGR_ENTRY_DBG(("APPMGRApplicationFinished"));

    IPCUtil_AllocateMessage(&msg, msg_len, out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_FINISHED;

    IPCUtil_SerializeUint32(&msg, exitAllInteractive);
    IPCUtil_SerializeUint32(&msg, launchPrevApp);
#ifdef FEATURE_CMAF
    IPCUtil_SerializeUint32(&msg, requestId);
    IPCUtil_SerializeUint32(&msg, appHandle);
#endif

    status = IPCClient_SendMsg(client_handle, &msg);
    APPMGR_DBG(("status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRApplicationFinished"));
    return status;
}

STATUS APPMGR_RegisterGraphicsCallback ( int client_id, void* plane_handle, APPMGR_GFX_CALLBACK_FUNC  callback_fn )
{
    IPCUtil_Message msg = {0};
    uint16_t msg_len = 0;
    uint16_t out_len = 0;
    STATUS status = ERROR;

#ifdef FEATURE_OVERLAY_APP
    APPMGR_ENTRY_DBG(("APPMGR_RegisterGraphicsCallback"));

    f_app_gfx_plane_info.client_id = client_id;
    f_app_gfx_plane_info.plane_handle = plane_handle;
    f_app_gfx_plane_info.callback_fn = callback_fn;

    msg_len += sizeof(int); /*client_id*/
    msg_len += sizeof(ULONG); /*plane_handle*/
    msg_len += sizeof(ULONG); /*callback_fn*/

    IPCUtil_AllocateMessage(&msg, msg_len, out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_REGISTER_GRAPHICS_CALLBACK;

    IPCUtil_SerializeInt32(&msg, client_id);
    IPCUtil_SerializeUint32(&msg, plane_handle);
    IPCUtil_SerializeUint32(&msg, callback_fn);

    status = IPCClient_SendMsg(client_handle, &msg);
    APPMGR_DBG(("status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGR_RegisterGraphicsCallback"));
#endif

    return status;
}

STATUS APPMGR_SetHandlerList(const EVENTHDL *h)
{
    APPMGR_ENTRY_DBG(("APPMGR_SetHandlerList"));
    handler_list = h;
    APPMGR_EXIT_DBG(("APPMGR_SetHandlerList"));
    return OK;
}

STATUS APPMGRPushRunHandlerList(const EVENTHDL* list)
{
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG(("APPMGRPushRunHandlerList"));
    status = APPMGR_SetHandlerList(list);
    APPMGR_DBG(("status [%d]\n", status));
    APPMGR_EXIT_DBG(("APPMGRPushRunHandlerList"));
    return status;
}

STATUS APPMGRPopRunHandlerList(void)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRPopRunHandlerList"));
    status = APPMGR_SetHandlerList(NULL);
    APPMGR_DBG(("status [%d]\n", status));
    APPMGR_EXIT_DBG(("APPMGRPopRunHandlerList"));
    return status;
}

STATUS APPMGRRegisterForAlarmEvent(UBYTE client_id, APPMGR_ALARM_EVENT_HANDLER event_handler,ULONG *alarm_handle)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_len = 0;
    uint16_t out_len = 0;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRRegisterForAlarmEvent"));
    msg_len += sizeof(uint8_t);/*client_id*/

    out_len += sizeof(uint32_t);/*client handle*/

    IPCUtil_AllocateMessage(&msg, msg_len, out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_REGISTER_ALARM;

    IPCUtil_SerializeUint8(&msg, client_id);

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRRegisterForAlarmEvent"));
    APPMGR_DBG(("status [%d]\n client_id[%ld]\n", status, client_id));

    if(status == OK)
    {
        uint8_t * ptr = IPCUtil_GetOutBuffer(&msg);
        IPCUtil_DeserializeUint32(ptr,alarm_handle);
        APPMGR_DBG(("alarm_handle[%x]", *alarm_handle));
        alarm_handler = event_handler;
    }
    else
    {
        APPMGR_ERROR_DBG(("IPCClient_SendSyncMsg STATUS FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRRegisterForAlarmEvent"));
    return status;
}

STATUS APPMGRUnRegisterForAlarmEvent(ULONG alarm_handle)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_len = 0;
    uint16_t out_len = 0;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRUnRegisterForAlarmEvent"));
    msg_len += sizeof(uint32_t);/*client_handle*/

    IPCUtil_AllocateMessage(&msg, msg_len, out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_UNREGISTER_ALARM;

    IPCUtil_SerializeUint32(&msg, alarm_handle);
    APPMGR_DBG((" APPMGRUnRegisterForAlarmEvent alarm_handle[%x]", alarm_handle));
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG((" APPMGRUnRegisterForAlarmEvent status[[%d]\n]", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRUnRegisterForAlarmEvent"));
    return status;
}

STATUS APPMGRSetAlarmCall(ULONG alarm_handle, ULONG duration)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_len = 0;
    uint16_t out_len = 0;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRSetAlarmCall"));
    msg_len += sizeof(uint32_t);/*client_handle*/
    msg_len += sizeof(uint32_t);/*duration*/


    IPCUtil_AllocateMessage(&msg, msg_len, out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_SET_ALARM;

    IPCUtil_SerializeUint32(&msg, alarm_handle);
    IPCUtil_SerializeUint32(&msg, duration);

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("alarm_handle[%x] duration[%d]\n status[%d]\n", alarm_handle, duration, status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRSetAlarmCall"));
    return status;
}

#ifdef FEATURE_OVERLAY_APP
void APPMGRRegisterApplicationStateChangeHandler(_in_ APP_TAG appTag, _in_ APPENG_STATE_CHANGE_HANDLER handler)
{
    APPMGR_ENTRY_DBG(("APPMGRRegisterApplicationStateChangeHandler"));
    if(appTag == DUMMY_APP_TAG)
        f_state_change_handler = handler;
    APPMGR_EXIT_DBG(("APPMGRRegisterApplicationStateChangeHandler"));
}

void APPMGRRegisterApplicationPropertyChangeHandler(_in_ APP_TAG appTag, _in_ APPMGR_PROPERTY_CHANGE_HANDLER handler)
{
    APPMGR_ENTRY_DBG(("APPMGRRegisterApplicationPropertyChangeHandler"));
    if(appTag == DUMMY_APP_TAG)
        f_property_change_handler = handler;
    APPMGR_EXIT_DBG(("APPMGRRegisterApplicationPropertyChangeHandler"));
}

void APPMGRRegisterApplicationMessageHandler(_in_ APP_TAG appTag, _in_ APPENG_MESSAGE_NOTIFY_HANDLER handler)
{
    APPMGR_ENTRY_DBG(("APPMGRRegisterApplicationMessageHandler"));
    if(appTag == DUMMY_APP_TAG)
        f_message_notify_handler = handler;
    APPMGR_EXIT_DBG(("APPMGRRegisterApplicationMessageHandler"));
}
#endif

STATUS APPMGRInvokeOperation(ULONG opId, void *data)
{
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG(("APPMGRInvokeOperation"));
    switch(opId)
    {

        case APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN :
            {
                APPMGR_DBG(("APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN"));
                IPCUtil_Message msg = {0};
                uint16_t msg_len = 0;
                uint16_t out_len = 0;
                BOOLEAN* is_off_screen_canvas_required  = (BOOLEAN*)data;

                msg_len += sizeof(uint32_t);/*for opId*/

                out_len += sizeof(BOOLEAN);/*boolean var*/


                IPCUtil_AllocateMessage(&msg, msg_len, out_len);

                *(msg.msg_id) = APPMGR_RPC_MSG_ID_INVOKE_OPERATION;

                IPCUtil_SerializeUint32(&msg, opId);

                status = IPCClient_SendSyncMsg(client_handle, &msg);
                APPMGR_DBG(("APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN()--> case : APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN "));
                APPMGR_DBG(("status [%d]\n", status));
                if(status == OK)
                {
                    uint8_t * ptr = IPCUtil_GetOutBuffer(&msg);

                    IPCUtil_DeserializeUint32(ptr, is_off_screen_canvas_required);
                    APPMGR_DBG(("APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN()--> case : APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN "));
                    APPMGR_DBG(("is_off_screen_canvas_required [%d]\n", is_off_screen_canvas_required));
                }
                else
                {
                    APPMGR_ERROR_DBG(("IPCClient_SendSyncMsg FAILED"));
                }
                IPCUtil_FreeMessage(&msg);
            }
            break;
        default:
            break;
    }
    APPMGR_EXIT_DBG(("APPMGRInvokeOperation"));
    return status;
}


STATUS APPMGRHandleDVBURL(UBYTE *szURL)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_in_len = 0;
    uint32_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRHandleDVBURL"));
    msg_in_len += sizeof(uint8_t);/*for url_len*/
    msg_in_len += strlen(szURL) + 1;/*for url*/


    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_HANDLE_DVB_URL;

    IPCUtil_SerializeUint8(&msg, (uint8_t)strlen(szURL));
    IPCUtil_SerializeString(&msg, szURL);
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRHandleDVBURL() --> URL_LEN[%d]\n szURL[%s]\n status [%d]\n", strlen(szURL), szURL, status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRHandleDVBURL"));
    return status;
}

STATUS APPMGRGetISO639Language (ISO639 *iso639_language)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_in_len = 0;
    uint32_t msg_out_len = 0;
    UBYTE *args = NULL;
    uint32_t status = ERROR;
    int i=0;

    APPMGR_ENTRY_DBG(("APPMGRGetISO639Language"));
    msg_out_len += sizeof(ISO639);


    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_GET_ISO_639;

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRGetISO639Language--> status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        for(i = 0; i < 3; i++)
        {
            args = (uint8_t *) IPCUtil_DeserializeUint8(args, &(iso639_language->lang[i]));
            APPMGR_DBG((" APPMGRGetISO639Language--> iso639_language->lang[i] = [%c]", i,  iso639_language->lang[i]));
        }
    }
     IPCUtil_FreeMessage(&msg);
     APPMGR_EXIT_DBG(("APPMGRGetISO639Language"));
     return status;
}


#ifdef FEATURE_OVERLAY_APP
STATUS APPMGRGetApplicationList (_in_ APPMGR_APPLICATION_FILTER *application_filter,
                                 _out_ USHORT* count,
                                 _out_ APPMGR_APPLICATION_HANDLE *application_handle_list)
{

    IPCUtil_Message msg = {0};
    uint32_t msg_in_len = 0;
    uint32_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = OK;
    uint8_t i =0;

    APPMGR_ENTRY_DBG(("APPMGRGetApplicationList"));
    msg_in_len += sizeof(APPMGR_APPLICATION_FILTER);

    msg_out_len += sizeof(uint16_t);
    msg_out_len += (MAX_ALLOWED_SIMULTANEOUS_APPLICATIONS * sizeof(APPMGR_APPLICATION_HANDLE));

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
   *(msg.msg_id) = APPMGR_RPC_MSG_ID_GET_APPLICATION_LIST;

    IPCUtil_SerializeUint32(&msg, application_filter->filter_mask);
    IPCUtil_SerializeUint32(&msg, application_filter->state_mask);
    IPCUtil_SerializeUint32(&msg, application_filter->type_mask);
    IPCUtil_SerializeUint32(&msg, application_filter->execution_mode_mask);
    APPMGR_DBG(("APPMGRGetApplicationList -- application_filter->filter_mask [%x]\n application_filter->state_mask [%x]\n application_filter->type_mask [%x]\n application_filter->execution_mode_mask [%x]",   application_filter->filter_mask, \
                                                                                                                                                                                                                application_filter->state_mask, \
                                                                                                                                                                                                                application_filter->type_mask, \
                                                                                                                                                                                                                application_filter->execution_mode_mask));
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRGetApplicationList--> status [%d]\n", status));

    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = (uint8_t *) IPCUtil_DeserializeUint16(args, count);
        APPMGR_DBG(("APPMGRGetApplicationList -- count [%d]\n",*count));
        for(i = 0; i < *count; i++)
        {
            args = (uint8_t *) IPCUtil_DeserializeUint32(args, &(application_handle_list[i]));
            APPMGR_DBG(("APPMGRGetApplicationList -- application_handle_list[%d]\n [%d]\n", i,application_handle_list[i]));
        }
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRGetApplicationList"));
    return status;
}

STATUS APPMGRGetAppId(UBYTE appId[APP_ID_DESCRIPTOR_LEN], UBYTE *url)
{

    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    UBYTE i =0;
    USHORT url_len = 0;

    APPMGR_ENTRY_DBG(("APPMGRGetAppId"));
    url_len = strlen(url) + 1;
    msg_in_len += sizeof(uint16_t);
    msg_in_len += url_len;

    msg_out_len += (APP_ID_DESCRIPTOR_LEN * sizeof(uint8_t));

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_GET_APP_ID;

    IPCUtil_SerializeUint16(&msg, url_len);
    IPCUtil_SerializeString(&msg, url);
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG((" APPMGRGetAppId -- url_len [%d]\n url[%s]\n IPCClient_SendSyncMsg status [%d]\n", url_len, url, status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args,appId,APP_ID_DESCRIPTOR_LEN);
        for(i = 0; i < APP_ID_DESCRIPTOR_LEN; i++)
        {
            APPMGR_DBG(("appId[%d]\n [%d]\n ", i, appId[i]));
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRGetAppId"));
    return status;
}
#endif



STATUS APPMGRShowApplication (APPMGR_SHOW_DATA appmgr_data)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG(("APPMGRShowApplication"));

    msg_in_len += sizeof(uint16_t);
    msg_in_len += strlen(appmgr_data.url) + 1;
    msg_in_len += sizeof(uint32_t);
    msg_in_len += sizeof(uint8_t);
    msg_in_len += sizeof(uint16_t);
    if(appmgr_data.appName != NULL)
    {
        msg_in_len += strlen(appmgr_data.appName) + 1;
    }


    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_SHOW_APPLICATION;

    IPCUtil_SerializeUint16(&msg, (strlen(appmgr_data.url) + 1));
    IPCUtil_SerializeString(&msg, appmgr_data.url);
    IPCUtil_SerializeUint32(&msg,appmgr_data.engineType);
    IPCUtil_SerializeUint8(&msg,appmgr_data.appType);
    if(appmgr_data.appName != NULL)
    {
        IPCUtil_SerializeUint16(&msg, (strlen(appmgr_data.appName) + 1));
        IPCUtil_SerializeString(&msg, appmgr_data.appName);
    }
    else
    {
        IPCUtil_SerializeUint16(&msg, 0);
    }
    APPMGR_DBG(("APPMGRShowApplication -- string length of appmgr_data.url[%d]\n appmgr_data.url[%s]\n\n appmgr_data.engineType[%ld]\n appmgr_data.appType[%d]\n ", strlen(appmgr_data.url),\
                                                                                                                                                                appmgr_data.url, \
                                                                                                                                                                appmgr_data.engineType, \
                                                                                                                                                                appmgr_data.appType));

    status = IPCClient_SendMsg(client_handle, &msg);
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRShowApplication"));
    return status;
}



STATUS APPMGRClearApplicationStack(void)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APPMGRClearApplicationStack"));
    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ClEAR_APPLICATION_STACK;

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRClearApplicationStack -- IPCClient_SendSyncMsg status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGRClearApplicationStack"));
    return status;
}

#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
STATUS APPMGR_CLIENT_RegisterHotKey(ULONG  KeyEvent,  ULONG appID, ULONG orgID, UBYTE* extraInfo)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    STATUS ret = ERROR;
    ULONG len = 0;

    APPMGR_DBG(("APPMGR_CLIENT_registerHotKey: KeyEvent = %u appID = %u orgID = %u", KeyEvent, appID, orgID));
    msg_in_len += sizeof(ULONG);
    msg_in_len += sizeof(ULONG);
    msg_in_len += sizeof(ULONG);
    msg_in_len += sizeof(ULONG); /*sizeof extra Info*/

    if(extraInfo)
    {
        len = strlen(extraInfo);
        if(len)
        {
            msg_in_len = msg_in_len + len + 1;
        }
    }

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_REGISTER_HOT_KEY_APP;
    IPCUtil_SerializeUint32(&msg,KeyEvent);
    IPCUtil_SerializeUint32(&msg,appID);
    IPCUtil_SerializeUint32(&msg,orgID);
    IPCUtil_SerializeUint32(&msg, len);
    if(len)
    {
         IPCUtil_SerializeString(&msg, extraInfo);
    }
    ret = IPCClient_SendSyncMsg(client_handle, &msg);
    IPCUtil_FreeMessage(&msg);
    APPMGR_DBG(("APPMGR_CLIENT_registerHotKey-->Ends"));

    return ret;
}
STATUS APPMGR_CLIENT_Catalogue_Destroy(AppCatalog *appcat)
{
    STATUS ret = ERROR;
    if(appcat)
    {
        ret = AppCatalog_Destroy(appcat);
    }
    return ret;
}
STATUS APPMGR_CLIENT_APPDB_CurrentApplication (ApplicationInfo **appInfo)
{
    IPCUtil_Message msg = {0};
    ULONG msg_len = 0;
    ULONG msg_out_len = 0;
    UBYTE *outArgs = NULL;
    STATUS ret = ERROR;
    ULONG appID = -1;
    ULONG providerID = -1;
    ApplicationInfo *aInfo = NULL;

    APPMGR_DBG(("APPMGR_CLIENT_APPDB_CurrentApplication->Start\n"));
    msg_out_len = sizeof(ULONG) * 2;
    IPCUtil_AllocateMessage(&msg, 0, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_APPDB_CURRENT_APP;
    ret = IPCClient_SendSyncMsg(client_handle, &msg);
    outArgs = IPCUtil_GetOutBuffer(&msg);
    outArgs = (uint8_t *) IPCUtil_DeserializeUint32(outArgs, &appID);
    outArgs = (uint8_t *) IPCUtil_DeserializeUint32(outArgs, &providerID);

    if(ret == OK)
    {
        APPMGR_DBG(("APPMGR_CLIENT_APPDB_CurrentApplication-->current appID = %d providerID = %d", appID, providerID));
        ret = LocalDatasource_GetAppInfo(appID, providerID, &aInfo);
        *appInfo = aInfo;
    }
    IPCUtil_FreeMessage(&msg);
    return ret;
}
STATUS APPMGR_CLIENT_APPDB_GetAppInfo (ULONG appID, ULONG providerID, ApplicationInfo **appInfo)
{
    STATUS ret = ERROR;
    ApplicationInfo *aInfo = NULL;
    ret = LocalDatasource_GetAppInfo(appID,providerID, &aInfo);
    *appInfo = aInfo;
    return ret;
}
STATUS APPMGR_CLIENT_DownloadManager_Delete (ULONG appID, ULONG orgID)
{
    IPCUtil_Message msg = {0};
    ULONG msg_len = 0;
    STATUS ret = ERROR;
    APPMGR_DBG(("APPMGR_CLIENT_DownloadManager_Delete-> appId = %d orgID = %d", appID, orgID));
    if(appID != INVALID_APPID && orgID != INVALID_ORGID)
    {
        msg_len = sizeof(ULONG)/*appID*/ + sizeof(ULONG)/*orgID*/;
        IPCUtil_AllocateMessage(&msg, msg_len, 0);
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_DOWNLOADMGR_DELETE_APP;
        IPCUtil_SerializeUint32(&msg,appID);
        IPCUtil_SerializeUint32(&msg,orgID);
        ret = IPCClient_SendSyncMsg(client_handle, &msg);
        IPCUtil_FreeMessage(&msg);
    }
    else
    {
        APPMGR_DBG(("APPMGR_CLIENT_DownloadManager_Delete-->Invalid Org or appID"));
    }
    return ret;
}
STATUS APPMGR_CLIENT_DownloadManager_DeleteAll (void)
{
    IPCUtil_Message msg = {0};
    ULONG msg_len = 0;
    STATUS ret = ERROR;
    IPCUtil_AllocateMessage(&msg, 0, 0);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_DOWNLOADMGR_DELETE_ALL;
    ret = IPCClient_SendSyncMsg(client_handle, &msg);
    IPCUtil_FreeMessage(&msg);
    return ret;
}
static STATUS APPMGR_CLIENT_AppCatalog_Open(AppCatalog *catalogue, UBYTE* paitURL, UBYTE *version,  BOOLEAN transactionmode)
{
        IPCUtil_Message msg = {0};
        uint16_t msg_in_len = 0;
        uint16_t msg_out_len = 0;
        ULONG *self_msg = NULL;
        ULONG len = 0;
        AppXMLFileLocator locator = {0};
        STATUS ret = ERROR;
        BOOLEAN versionSame = FALSE;

        if(version != NULL)
        {
            if(XAIT_getFileLocator(paitURL, version, &locator) == OK)
            {
                if(XAIT_checkVersion(&locator))
                {
                    APPMGR_DBG(("XML Version is same\n"));
                    versionSame = TRUE;
                }

            }
        }
        else
        {
            APPMGR_DBG(("Could not find any version. proceding to download XMl \n"));
        }
        if(catalogue->sources[catalogue->index.sourceIndex]->type == DATASOURCE_LOCAL || versionSame)/*Post a self event*/
        {
            APPMGR_DBG(("APPMGR_CLIENT_AppCatalog_Open-->Posting a self Event for reading from LDS"););
            len = sizeof(ULONG) * 2;
            self_msg = malloc(len);
            *self_msg = EV_APPCATALOG_PAGE_ACQUIRED;
            *(self_msg + 1) = catalogue; /*created catalogue is the request handle now:-)*/
            SYSTEMITC_API_PostEvent(&appmgr_event_queue, APPMGR_RPC_MSG_ID_CATLOGUE_EVENT, self_msg, len);
            free(self_msg);
            ret = OK;
        }
        else /*Send a request to Server*/
        {
            APPMGR_DBG(("APPSTORE_CLIENT_AppCatalog_Open--> catalogue = %u URL = %s transactionmode = %d", catalogue, paitURL, transactionmode));
            msg_in_len = sizeof(AppCatalog * ) + strlen(paitURL) + 1 + sizeof(ULONG);
            IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_APPCATALOGUE_OPEN;
            IPCUtil_SerializeUint32(&msg, catalogue); /*Handle to the appstore session*/
            IPCUtil_SerializeString(&msg, paitURL);
            IPCUtil_SerializeUint32(&msg, transactionmode);
            IPCClient_SendMsg(client_handle, &msg);
            IPCUtil_FreeMessage(&msg);
            ret = OK;
        }
        return ret;
}
STATUS APPMGR_CLIENT_APPDB_ShowApplication(ApplicationInfo *appInfo, UBYTE *extraInfo)
{
    IPCUtil_Message msg = {0};
    ULONG appID = 0;
    ULONG providerID = 0;
    ULONG msg_len = 0;
    ULONG len = 0;
    STATUS ret = ERROR;
    if(appInfo)
    {
        appID = appInfo->appID;
        providerID = appInfo->providerID;
        APPMGR_DBG(("APPMGR_CLIENT_APPDB_ShowApplication-> appId = %d orgID = %d", appID, providerID));

        msg_len = sizeof(ULONG)/*appID*/ + sizeof(ULONG)/*orgID*/ + sizeof(ULONG);
        if(extraInfo != NULL)
        {
            len = strlen(extraInfo);
            printf("APPMGR_CLIENT_APPDB_ShowApplication-->Extra Info = %s \n", extraInfo);
            if(len)
            {
                msg_len = msg_len + len + 1;
            }
        }

        IPCUtil_AllocateMessage(&msg, msg_len, 0);
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_APPDB_SHOW_APPICATION;
        IPCUtil_SerializeUint32(&msg,appID);
        IPCUtil_SerializeUint32(&msg,providerID);
        IPCUtil_SerializeUint32(&msg,len);
        if(len)
        {
            IPCUtil_SerializeString(&msg, extraInfo);
        }
        IPCClient_SendMsg(client_handle, &msg);
        IPCUtil_FreeMessage(&msg);
        ret = OK;
    }
    return ret;
}

STATUS APPMGR_CLIENT_Catalogue_download(AppCatalog** catalog, UBYTE * paitURL, UBYTE *version, appCatalogFilter*  filter)
{
    STATUS status = ERROR;
    AppXMLFileLocator locator = {0};
    if(paitURL != NULL)
    {
        status = AppCatalog_Create(catalog, 1);
        if(OK == status)
        {
            status = AppCatalog_AddSource(*catalog, paitURL);
            if(OK == status)
            {
                /*Set the filter here*/
                if(filter)
                {
                    status = AppCatalog_SetFilter(*catalog, filter);
                }
                if(OK == status)
                {
                    status = APPMGR_CLIENT_AppCatalog_Open(*catalog, paitURL, version, TRUE);/*True Always for the time being*/ /*<<TODO>>*/
                    if(status != OK)
                    {
                        APPMGR_DBG(("AppCatalog_Open for %s failed!!!", paitURL));
                    }
                }
                else
                {
                    APPMGR_DBG(("AppCatalog_AddSource for %s failed!!!", paitURL));
                }
            }
            else
            {
                APPMGR_DBG(("AppCatalog_AddSource for %s failed!!!", paitURL));
            }
        }
        else
        {
            APPMGR_DBG(("AppCatalog_Create failed!!!"));
        }
    }
    else
    {
        APPMGR_DBG(("AppCatalog_Download - invalid PAIT url !!"));
    }
    return status;
}
STATUS APPMGR_CLIENT_DownloadManager_DownloadApps(ApplicationInfo * * appinfos,  int  ninfos)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    int i = 0;
    STATUS ret = ERROR;

    if(appinfos)
    {
        APPMGR_DBG(("APPMGR_CLIENT_DownloadManager_DownloadApps->downloading apps n = %d", ninfos));

        msg_in_len = sizeof(ULONG)/*nInfos*/ + (sizeof(ULONG)/*appID*/ + sizeof(ULONG)/*orgID*/) * ninfos;
        IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_DOWNLOADMGR_DOWNLOADAPPS;

        IPCUtil_SerializeUint32(&msg, ninfos);
        ret = OK;
        for(i = 0; i < ninfos; i ++ )
        {
            if(appinfos[i])
            {
                APPMGR_DBG(("APPMGR_CLIENT_DownloadManager_DownloadApps-->Sending appID = %d orgID = %d", appinfos[i]->appID, appinfos[i]->providerID));
                IPCUtil_SerializeUint32(&msg, appinfos[i]->appID);
                IPCUtil_SerializeUint32(&msg, appinfos[i]->providerID);
            }
            else
            {
                ret = ERROR;
            }
        }
        if(ret == OK)
        {
            IPCClient_SendMsg(client_handle, &msg);
        }
        IPCUtil_FreeMessage(&msg);
    }
    return ret;
}



STATUS APPMGR_CLIENT_DownloadManager_cancelAllDownloads(void)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;

    APPMGR_DBG(("APPMGR_CLIENT_DownloadManager_cancelAllDownloads"));
    IPCUtil_AllocateMessage(&msg, 0, 0);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_DOWNLOADMGR_CANCEL;
    IPCClient_SendMsg(client_handle, &msg);
    IPCUtil_FreeMessage(&msg);

    return OK;
}
STATUS APPMGR_CLIENT_APPDB_Bootupprocess(void)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;

    APPMGR_DBG(("APPMGR_CLIENT_APPDB_Bootupprocess"));
    IPCUtil_AllocateMessage(&msg, 4, 0);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_BOOTUP_PROCESS;
    IPCClient_SendMsg(client_handle, &msg);
    IPCUtil_FreeMessage(&msg);

    return OK;
}
#endif /*FEATURE_NGBH_SUPPORT*/
#endif /*FEATURE_APPSTORE*/

#ifdef FEATURE_OVERLAY_APP
STATUS APPMGRExitOverlayApplication(void)
{
    IPCUtil_Message msg = {0};
    uint8_t *args = NULL;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APPMGRExitOverlayApplication"));
    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_EXIT_OVERLAY_APPLICATION;

    status = IPCClient_SendMsg(client_handle, &msg);
    if(status != OK)
    {
        APPMGR_ERROR_DBG(("IPCClient_SendMsg STATUS FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGRExitOverlayApplication"));
    return status;
}

STATUS APPMGRForceExitOverlayApplication(BOOLEAN exitSuspendedApp)
{
    IPCUtil_Message msg = {0};
    uint8_t *args = NULL;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APPMGRForceExitOverlayApplication"));
    IPCUtil_AllocateMessage(&msg, 0, 0);

    if(exitSuspendedApp)
    {
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_EXIT_SUSPENDED_APPLICATION;
    }
    else
    {
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_FORCE_EXIT_OVERLAY_APPLICATION;
    }

    status = IPCClient_SendMsg(client_handle, &msg);
    if(status != OK)
    {
        APPMGR_ERROR_DBG(("IPCClient_SendMsg STATUS FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGRForceExitOverlayApplication"));
    return status;
}

//continue from here
APPMGR_APP_STATE APPMGRGetOverlayAppState(void)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    uint32_t status = ERROR;
    uint32_t app_state = 0xFFFF; //TODO :: check for invalid app state definition
    APPMGR_ENTRY_DBG(("APPMGRGetOverlayAppState"));

    msg_out_len += sizeof(uint32_t);

    IPCUtil_AllocateMessage(&msg, 0, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_GET_OVERLAY_APP_STATE;
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRGetOverlayAppState -- IPCClient_SendSyncMsg status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = (uint8_t *) IPCUtil_DeserializeUint32(args, &app_state);
        APPMGR_DBG(("APPMGRGetOverlayAppState -- app_state [%x]", app_state));
    }
    else
    {
        APPMGR_ERROR_DBG((" APPMGRGetOverlayAppState IPCClient_SendSyncMsg FAILED"));
    }
     IPCUtil_FreeMessage(&msg);
     APPMGR_EXIT_DBG((" APPMGRGetOverlayAppState"));
     return app_state;
}

STATUS APPMGRGetApplicationInfo (_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                 _out_ APPMGR_APPLICATION_INFO* application_info)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    uint16_t url_len = 0;
    APPMGR_ENTRY_DBG(("APPMGRGetApplicationInfo"));

    msg_in_len += sizeof(uint32_t);  /* for application_handle */

    msg_out_len += sizeof(uint16_t); /* for rectangle.x */
    msg_out_len += sizeof(uint16_t); /* for rectangle.y */
    msg_out_len += sizeof(uint16_t); /* for rectangle.height */
    msg_out_len += sizeof(uint16_t); /* for rectangle.weidth */
    msg_out_len += sizeof(uint32_t); /* for application_id */
    msg_out_len += sizeof(uint32_t); /* for provider_id */
    msg_out_len += sizeof(uint16_t); /*for url length*/
    msg_out_len += APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE;
    msg_out_len += sizeof(uint32_t); /* for is_full_screen */
    msg_out_len += sizeof(uint32_t); /* for default_application */
    msg_out_len += sizeof(uint32_t); /* for application_handle */
    msg_out_len += sizeof(uint16_t); /* for appTag */
    msg_out_len += sizeof(uint32_t); /* for current_state */
    msg_out_len += sizeof(uint32_t); /* for previous_state */
    msg_out_len += sizeof(uint32_t); /* for is_service_bound */
    msg_out_len += sizeof(uint32_t); /* engine_type */
    msg_out_len += sizeof(uint16_t); /* for overlay_input_rect rectangle.x */
    msg_out_len += sizeof(uint16_t); /* for overlay_input_rect rectangle.y */
    msg_out_len += sizeof(uint16_t); /* for overlay_input_rect rectangle.height */
    msg_out_len += sizeof(uint16_t); /* for overlay_input_rect rectangle.weidth */
    msg_out_len += sizeof(uint16_t); /* for overlay_output_rect rectangle.x */
    msg_out_len += sizeof(uint16_t); /* for overlay_output_rect rectangle.y */
    msg_out_len += sizeof(uint16_t); /* for overlay_output_rect rectangle.height */
    msg_out_len += sizeof(uint16_t); /* for overlay_output_rect rectangle.weidth */

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO;

    IPCUtil_SerializeUint32(&msg,application_handle);
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRGetApplicationInfo application_handle [%d]\n IPCClient_SendSyncMsg return status [%d]\n",application_handle, status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);


        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_rect.x));
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_rect.y));
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_rect.height));
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_rect.width));
        args = IPCUtil_DeserializeUint32(args,&(application_info->application_id));
        args = IPCUtil_DeserializeUint32(args,&(application_info->provider_id));
        args = IPCUtil_DeserializeUint16(args,&url_len);

        application_info->url = malloc(url_len + 1);

        if(application_info->url != NULL)
        {
            args = IPCUtil_DeSerializeString(args,application_info->url);
        }
        APPMGR_DBG(("APPMGRGetApplicationInfo Deserialising application_info->overlay_rect.x [%d]\n application_info->overlay_rect.y [%d]\n application_info->overlay_rect.height [%d]\n application_info->overlay_rect.width [%d]\n",  application_info->overlay_rect.x, \
                                                                                                                                                                                                                                        application_info->overlay_rect.y, \
                                                                                                                                                                                                                                        application_info->overlay_rect.height, \
                                                                                                                                                                                                                                        application_info->overlay_rect.width));
        APPMGR_DBG(("APPMGRGetApplicationInfo Deserialising application_info->application_id [%ld]\n application_info->provider_id [%d]\n application_info->url[%s]\n", application_info->application_id, application_info->provider_id, application_info->url));
        args = IPCUtil_DeserializeUint32(args,&(application_info->is_full_screen));
        args = IPCUtil_DeserializeUint32(args,&(application_info->default_application));
        args = IPCUtil_DeserializeUint32(args,&(application_info->application_handle));
        args = IPCUtil_DeserializeUint16(args,&(application_info->appTag));
        args = IPCUtil_DeserializeUint32(args,&application_info->current_state);
        args = IPCUtil_DeserializeUint32(args,&application_info->previous_state);
        args = IPCUtil_DeserializeUint32(args,&application_info->is_service_bound);
        args = IPCUtil_DeserializeUint32(args,&application_info->engine_type);
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_input_rect.x));
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_input_rect.y));
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_input_rect.height));
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_input_rect.width));
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_output_rect.x));
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_output_rect.y));
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_output_rect.height));
        args = IPCUtil_DeserializeUint16(args,&(application_info->overlay_output_rect.width));
        APPMGR_DBG(("APPMGRGetApplicationInfo application_info->is_full_screen [%ld]\n application_info->default_application [%ld]\n application_info->application_handle [%ld]\n application_info->appTag [%ld]\n ",   application_info->is_full_screen, \
                                                                                                                                                                                                                        application_info->default_application, \
                                                                                                                                                                                                                        application_info->application_handle, \
                                                                                                                                                                                                                        application_info->appTag ));
        APPMGR_DBG(("APPMGRGetApplicationInfo application_info->current_state [%ld]\n application_info->previous_state [%ld]\n application_info->is_service_bound [%ld]\n application_info->engine_type [%ld]\n ",  application_info->current_state, \
                                                                                                                                                                                                                    application_info->previous_state, \
                                                                                                                                                                                                                    application_info->is_service_bound, \
                                                                                                                                                                                                                    application_info->engine_type ));
        APPMGR_DBG(("APPMGRGetApplicationInfo application_info->overlay_input_rect.x [%ld]\n application_info->overlay_input_rect.y [%ld]\n application_info->overlay_input_rect.height [%ld]\n application_info->engine_type [%ld]\n ",    application_info->overlay_input_rect.x, \
                                                                                                                                                                                                                                            application_info->overlay_input_rect.y, \
                                                                                                                                                                                                                                            application_info->overlay_input_rect.height, \
                                                                                                                                                                                                                                            application_info->overlay_input_rect.width ));
        APPMGR_DBG(("APPMGRGetApplicationInfo application_info->overlay_output_rect.x [%ld]\n application_info->overlay_output_rect.y [%ld]\n application_info->overlay_output_rect.height [%ld]\n application_info->overlay_output_rect.width [%ld]\n ",   application_info->overlay_output_rect.x, \
                                                                                                                                                                                                                                                            application_info->overlay_output_rect.y, \
                                                                                                                                                                                                                                                            application_info->overlay_output_rect.height, \
                                                                                                                                                                                                                                                            application_info->overlay_output_rect.width ));

    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRGetApplicationInfo IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRGetApplicationInfo"));
    return status;
}



STATUS APPMGROverlayApplicationHandle(_out_ APPMGR_APPLICATION_HANDLE *application_handle)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APPMGROverlayApplicationHandle"));
    msg_out_len  += sizeof(uint32_t);

    IPCUtil_AllocateMessage(&msg, 0, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_OVERLAY_APPLICATION_HANDLE;

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGROverlayApplicationHandle IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);

        args = IPCUtil_DeserializeUint32(args, application_handle);
        APPMGR_DBG(("APPMGROverlayApplicationHandle application_handle [0x%x]", *application_handle));
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGROverlayApplicationHandle IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGROverlayApplicationHandle"));
    return status;
}

STATUS APPMGRApplicationSendMessage(_in_ APPMGR_APPLICATION_HANDLE reciever_app_handle,
                                    _in_ APPMGR_APPLICATION_HANDLE sender_app_handle,
                                    _in_ UBYTE *messge,
                                    _in_ ULONG message_size)
{

    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    int        fd;
    void *addr = NULL;
    APPMGR_ENTRY_DBG((" APPMGRApplicationSendMessage"));

    msg_in_len += sizeof(APPMGR_APPLICATION_HANDLE);
    msg_in_len += sizeof(APPMGR_APPLICATION_HANDLE);
    msg_in_len += sizeof(uint32_t);/*message size*/

#ifdef ENABLE_ANDROID_SUPPORT
    fd = android_shm_open((const char*)APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY, message_size, true);
#else
    fd = shm_open(APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY, O_RDWR | O_CREAT, 0777);
#endif
    if (fd == -1)
    {
        APPMGR_ERROR_DBG(("shm_open failed\n"));
    }
    else
    {
#ifndef ENABLE_ANDROID_SUPPORT
        if (ftruncate(fd, message_size) == -1)
        {
             APPMGR_ERROR_DBG(("ftruncate failed\n"));
        }
        else
#endif
        {
            /* Map memory object */
            addr = mmap(0, message_size, PROT_READ | PROT_WRITE,
                       MAP_SHARED, fd, 0);
            if (addr == (void *) -1)
            {
                APPMGR_ERROR_DBG(("mmap failed\n"));
                addr = NULL;
            }
        }
    }

    if (!addr)
    {
#ifdef ENABLE_ANDROID_SUPPORT
        android_shm_unlink((const char*)APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY, true);
#else
        shm_unlink(APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY);
#endif
    }
    else
    {
        memcpy(addr, messge, message_size);
    }


    if(addr != NULL)
    {
        IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_SEND_MESSAGE;

        IPCUtil_SerializeUint32(&msg, reciever_app_handle);
        IPCUtil_SerializeUint32(&msg, sender_app_handle);

        IPCUtil_SerializeUint32(&msg,message_size);

        APPMGR_DBG(("APPMGRApplicationSendMessage serializing reciever_app_handle[%ld]\n sender_app_handle[%ld]\n message_size[%ld]\n messge[%s]\n", reciever_app_handle, sender_app_handle, message_size, messge));

        status = IPCClient_SendSyncMsg(client_handle, &msg);
#ifdef ENABLE_ANDROID_SUPPORT
        android_shm_unlink((const char*)APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY, true);
#else
        shm_unlink(APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY);
#endif
    }
    else
    {
        APPMGR_ERROR_DBG(("Some problem with shared memory!!!!!"));
    }
    APPMGR_DBG(("APPMGRApplicationSendMessage IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGRApplicationSendMessage"));
    return status;
}


STATUS APPMGRApplicationSetFocus(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                 _in_ BOOLEAN focus)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRApplicationSetFocus"));
    msg_in_len += sizeof(uint32_t); /* for application_handle */

    msg_in_len += sizeof(uint32_t); /* for focus */

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_SET_FOCUS;


    IPCUtil_SerializeUint32(&msg, application_handle);
    IPCUtil_SerializeUint32(&msg, focus);
    APPMGR_DBG(("APPMGRApplicationSetFocus application_handle [%d]\n focus[%d]\n", application_handle, focus));
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRApplicationSetFocus IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRApplicationSetFocus"));
    return status;
}


STATUS APPMGRRestoreApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                _in_ BOOLEAN is_focussed)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRRestoreApplication"));
    msg_in_len += sizeof(uint32_t); /* for application_handle */

    msg_in_len += sizeof(uint32_t); /* for is_focussed */

    IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_RESTORE_APPLICATION;


    IPCUtil_SerializeUint32(&msg,application_handle);
    IPCUtil_SerializeUint32(&msg,is_focussed);
    APPMGR_DBG(("APPMGRRestoreApplication application_handle [%d]\n is_focussed[%d]\n", application_handle, is_focussed));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRRestoreApplication IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRRestoreApplication"));
     return status;

}


STATUS APPMGRMinimizeApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle)
{

    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG(("APPMGRMinimizeApplication"));
    msg_in_len += sizeof(uint32_t);

    IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_MINIMIZE_APPLICATION;

    IPCUtil_SerializeUint32(&msg,application_handle);
    APPMGR_DBG(("APPMGRMinimizeApplication application_handle [%d]\n ", application_handle));
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRMinimizeApplication IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRMinimizeApplication"));
    return status;
}


STATUS APPMGRApplicationDestroyMessage(_in_ APPMGR_APPLICATION_MESSAGE_ID message_id)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRApplicationDestroyMessage"));
    msg_in_len += sizeof(uint32_t);


    IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_DESTROY_MESSAGE;

    IPCUtil_SerializeUint32(&msg,message_id);
    APPMGR_DBG(("APPMGRApplicationDestroyMessage message_id [%d]\n ", message_id));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRApplicationDestroyMessage IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRApplicationDestroyMessage"));
    return status;
}
#endif

#ifdef FEATURE_HID_SUPPORT
STATUS APPMGRGetHIDDeviceInfo(_out_ APPMGR_HID_DEVICE_INFO *hid_dev_info,_in_out_ USHORT *num_of_device)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    uint32_t status = ERROR;
    uint32_t dev_index = 0;
    APPMGR_ENTRY_DBG(("APPMGRGetHIDDeviceInfo"));

    msg_in_len += sizeof(uint32_t); /* num_of_device */

    msg_out_len += sizeof(uint32_t); /* num_of_device -  output */

    for(dev_index = 0; dev_index < *num_of_device; dev_index++)
    {
        msg_out_len += sizeof(uint32_t); /* Device class */
        msg_out_len += sizeof(uint32_t); /* Protocol */
        msg_out_len += APPMGR_MAX_DEVICE_NAME_LEN; /* Device name */
    }

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_GET_HID_DEVICE_INFO;
    IPCUtil_SerializeUint32(&msg,*num_of_device);
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint32(args,(num_of_device));
        for(dev_index = 0; dev_index < *num_of_device; dev_index++)
        {
            args = IPCUtil_DeserializeUint32(args,&(hid_dev_info[dev_index].device_class));
            args = IPCUtil_DeserializeUint32(args,&(hid_dev_info[dev_index].protocol));
            args = IPCUtil_DeSerializeString(args,(hid_dev_info[dev_index].device_name));
        }
    }
    else
    {
        APPMGR_ERROR_DBG((" APPMGRGetDeviceInfoIPCClient_SendSyncMsg FAILED"));
    }
     IPCUtil_FreeMessage(&msg);
     APPMGR_EXIT_DBG((" APPMGRGetHIDDeviceInfo"));
     return status;
}
#endif /* FEATURE_HID_SUPPORT */

STATUS APPMGRShowLoadingIcon(void)
{
    IPCUtil_Message msg = {0};
    uint32_t status = ERROR;


    APPMGR_ENTRY_DBG(("APPMGRShowLoadingIcon"));
    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_SHOW_LOADING_ICON;

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRShowLoadingIcon IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRShowLoadingIcon"));
    return status;
}

STATUS APPMGRHideLoadingIcon(void)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_in_len = 0;
    uint32_t msg_out_len = 0;
    uint8_t *args = NULL;
    uint32_t status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRHideLoadingIcon"));
    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_HIDE_LOADING_ICON;

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRHideLoadingIcon IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRHideLoadingIcon"));
    return status;
}

#ifdef FEATURE_OVERLAY_APP
STATUS APPMGRSetApplicationBounds(_in_ APPMGR_APPLICATION_HANDLE application_handle, _in_ APPMGR_RECTANGLE *rect_bounds)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG(("APPMGRSetApplicationBounds"));
    msg_in_len += sizeof(uint32_t);
    msg_in_len += sizeof(APPMGR_RECTANGLE);

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_SET_APPLICATION_BOUNDS;


    IPCUtil_SerializeUint32(&msg, application_handle);
    IPCUtil_SerializeUint16(&msg, rect_bounds->x);
    IPCUtil_SerializeUint16(&msg, rect_bounds->y);
    IPCUtil_SerializeUint16(&msg, rect_bounds->height);
    IPCUtil_SerializeUint16(&msg, rect_bounds->width);
    APPMGR_DBG(("APPMGRSetApplicationBounds application_handle[%d]\n rect_bounds->x[%d]\n rect_bounds->y[%d]\n rect_bounds->height[%d]\n rect_bounds->width[%d]\n", application_handle, \
                                                                                                                                                                    rect_bounds->x, \
                                                                                                                                                                    rect_bounds->y, \
                                                                                                                                                                    rect_bounds->height, \
                                                                                                                                                                    rect_bounds->width));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRSetApplicationBounds IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRSetApplicationBounds"));
    return status;
}
#endif

STATUS APPMGRGetFontDetails(USHORT font_index, UBYTE *pointSize, UBYTE *charSet, UBYTE **fontFaceName)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_in_len = 0;
    uint32_t msg_out_len = 0;
    uint8_t *args = NULL;
    uint16_t buffer_len = 0;
    uint32_t status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRGetFontDetails"));
    msg_in_len += sizeof(uint16_t);

    msg_out_len +=sizeof(uint8_t);
    msg_out_len +=sizeof(uint8_t);
    msg_out_len +=sizeof(uint16_t);
    msg_out_len += APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE;

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_GET_FONT_DETAILS;

    IPCUtil_SerializeUint32(&msg, font_index);

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRGetFontDetails font_index[%ld]\n IPCClient_SendSyncMsg return status [%d]\n", font_index, status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint8(args, pointSize);
        args = IPCUtil_DeserializeUint8(args, charSet);
        args = IPCUtil_DeserializeUint16(args, &buffer_len);

        *fontFaceName = malloc(buffer_len);
        if(*fontFaceName != NULL)
        {
            args = IPCUtil_DeSerializeString(args,*fontFaceName);
        }
        else
        {
            *fontFaceName = NULL;
        }
        APPMGR_DBG(("APPMGRGetFontDetails pointSize[%ld]\n charSet [%d]\n buffer_len[%d]\n fontFaceName[%d]\n", *pointSize, *charSet, buffer_len, *fontFaceName));
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRGetFontDetails IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRGetFontDetails"));
    return status;
}

STATUS APPMGRGetCurrentXConnection(TAG *XConnection)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    TAG XCon;
    APPMGR_ENTRY_DBG(("APPMGRGetCurrentXConnection"));
    msg_out_len +=sizeof(uint32_t);

    IPCUtil_AllocateMessage(&msg, 0, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_GET_CURRENT_XCONNECTION;


    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRGetCurrentXConnection IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint32(args, &XCon);
        APPMGR_DBG(("APPMGRGetCurrentXConnection XConnection [0x%x]", XCon));
        *XConnection = XCon;
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRGetCurrentXConnection"));
    return status;
}


STATUS APPMGREnquiryGetServiceType (SERVICE_REF *service_ref,
                                    UBYTE *service_type)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGREnquiryGetServiceType"));
    msg_in_len += sizeof(SERVICE_REF);

    msg_out_len +=sizeof(uint8_t);

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_TYPE;

    IPCUtil_SerializeUint16(&msg,service_ref->service_id);
    IPCUtil_SerializeUint16(&msg,service_ref->transport_stream_id);
    IPCUtil_SerializeUint16(&msg,service_ref->original_network_id);
    APPMGR_DBG(("APPMGREnquiryGetServiceType service_ref->service_id [%d]\n service_ref->transport_stream_id [%d]\n service_ref->original_network_id [%d]\n", service_ref->service_id, service_ref->transport_stream_id, service_ref->original_network_id));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGREnquiryGetServiceType IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint8(args, (uint8_t *) service_type);
         APPMGR_DBG(("APPMGREnquiryGetServiceType service_type [%d]\n", *service_type));
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGREnquiryGetServiceType IPCClient_SendSyncMsg FAILED"));
    }
     IPCUtil_FreeMessage(&msg);
     APPMGR_EXIT_DBG(("APPMGREnquiryGetServiceType"));
     return status;
}


STATUS APPMGREnquiryGetServiceProvider (SERVICE_REF *service_ref,
                                        UBYTE *provider,
                                        UBYTE max_size)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APPMGREnquiryGetServiceProvider"));
    msg_in_len += sizeof(SERVICE_REF);
    msg_in_len += sizeof(uint8_t);

    msg_out_len += max_size;


    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_PROVIDER;

    IPCUtil_SerializeUint16(&msg,service_ref->service_id);
    IPCUtil_SerializeUint16(&msg,service_ref->transport_stream_id);
    IPCUtil_SerializeUint16(&msg,service_ref->original_network_id);
    IPCUtil_SerializeUint8(&msg,max_size);
    APPMGR_DBG(("APPMGREnquiryGetServiceProvider service_ref->service_id [%d]\n service_ref->transport_stream_id [%d]\n service_ref->original_network_id [%d]\n max_size[%d]\n", service_ref->service_id, service_ref->transport_stream_id, service_ref->original_network_id, max_size));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGREnquiryGetServiceProvider IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        if(provider != NULL)
        {
            args = IPCUtil_DeSerializeString(args, provider);
            APPMGR_DBG(("APPMGREnquiryGetServiceProvider provider [%s]\n", provider));
        }

    }
    else
    {
        APPMGR_ERROR_DBG((" APPMGREnquiryGetServiceProviderIPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGREnquiryGetServiceProvider"));
    return status;
}

STATUS APPMGREnquiryGetServiceInfo (SERVICE_REF *service_ref,
                                    SERV_INFO *service_info)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGREnquiryGetServiceInfo"));

    msg_in_len += sizeof(SERVICE_REF);

    msg_out_len += sizeof(SERV_INFO);

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_INFO;

    IPCUtil_SerializeUint16(&msg,service_ref->service_id);
    IPCUtil_SerializeUint16(&msg,service_ref->transport_stream_id);
    IPCUtil_SerializeUint16(&msg,service_ref->original_network_id);
    APPMGR_DBG(("APPMGREnquiryGetServiceInfo service_ref->service_id [%d]\n service_ref->transport_stream_id [%d]\n service_ref->original_network_id [%d]\n", service_ref->service_id, service_ref->transport_stream_id, service_ref->original_network_id));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGREnquiryGetServiceInfo IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);

       args = IPCUtil_DeserializeUint8(args,(uint8_t *)&(service_info->eitsc_flag));
       args = IPCUtil_DeserializeUint8(args, (uint8_t *) &(service_info->eitpf_flag));
       args = IPCUtil_DeserializeUint8(args, (uint8_t *)&(service_info->free_ca_mode));
       args = IPCUtil_DeserializeUint8(args, (uint8_t *)&(service_info->running_status));
       APPMGR_DBG(("APPMGREnquiryGetServiceInfo service_info->eitsc_flag [%d]\n service_info->eitpf_flag [%d]\n service_info->free_ca_mode [%d]\n service_info->running_status [%d]\n", service_info->eitsc_flag, service_info->eitpf_flag, service_info->free_ca_mode, service_info->running_status));
    }
    else
    {
        APPMGR_ERROR_DBG((" APPMGREnquiryGetServiceInfo IPCClient_SendSyncMsg FAILED"));
    }
     IPCUtil_FreeMessage(&msg);
     APPMGR_EXIT_DBG((" APPMGREnquiryGetServiceInfo"));
     return status;
}


STATUS APPMGREnquiryServiceRefToPseudoCh(SERVICE_REF *service_ref,
                                         USHORT *ch_no,
                                         TABLE_TYPE table)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGREnquiryServiceRefToPseudoCh"));

    msg_in_len += sizeof(SERVICE_REF);
    msg_in_len += sizeof(TABLE_TYPE);

    msg_out_len += sizeof(SERV_INFO);//TODO : check if correct

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH;

    IPCUtil_SerializeUint16(&msg,service_ref->service_id);
    IPCUtil_SerializeUint16(&msg,service_ref->transport_stream_id);
    IPCUtil_SerializeUint16(&msg,service_ref->original_network_id);
    IPCUtil_SerializeUint32(&msg,table);
    APPMGR_DBG(("APPMGREnquiryServiceRefToPseudoCh service_ref->service_id [%d]\n service_ref->transport_stream_id [%d]\n service_ref->original_network_id [%d]\n table[%ld]\n", service_ref->service_id, service_ref->transport_stream_id, service_ref->original_network_id, table));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGREnquiryServiceRefToPseudoCh IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint16(args,(uint16_t *)ch_no);
        APPMGR_DBG(("APPMGREnquiryServiceRefToPseudoCh ch_no [%d]\n", *ch_no));
    }
    else
    {
        APPMGR_ERROR_DBG((" APPMGREnquiryServiceRefToPseudoCh IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGREnquiryServiceRefToPseudoCh"));
    return status;
}

STATUS APPMGRGenreSchEventEnq(SERVICE_REF *service_ref,
                              UBYTE present_following,
                              UBYTE max_size,
                              GENRE_SCH_GRID_EVENT *grid_event)

{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APPMGRGenreSchEventEnq"));

    msg_in_len += sizeof(SERVICE_REF);
    msg_in_len += sizeof(uint8_t);
    msg_in_len += sizeof(uint8_t);
    msg_in_len += sizeof(ULONG);
    msg_in_len += sizeof(ULONG);

    msg_out_len += sizeof(GENRE_SCH_GRID_EVENT);
    msg_out_len += max_size;

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_GENRE_SCH_EVENT_ENQ;

    IPCUtil_SerializeUint16(&msg,service_ref->service_id);
    IPCUtil_SerializeUint16(&msg,service_ref->transport_stream_id);
    IPCUtil_SerializeUint16(&msg,service_ref->original_network_id);
    IPCUtil_SerializeUint8(&msg,present_following);
    IPCUtil_SerializeUint8(&msg,max_size);
    IPCUtil_SerializeUint32(&msg, grid_event->event_start_day);
    IPCUtil_SerializeUint32(&msg, grid_event->event_start_time);

    APPMGR_DBG(("APPMGRGenreSchEventEnq service_ref->service_id [%d]\n service_ref->transport_stream_id [%d]\n service_ref->original_network_id [%d]\n present_following[%ld]\n max_size[%ld]\n", service_ref->service_id, service_ref->transport_stream_id, service_ref->original_network_id, present_following, max_size));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRGenreSchEventEnq IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {

        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint16(args, &(grid_event->event_start_day));
        args = IPCUtil_DeserializeUint32(args, &(grid_event->event_start_time));
        args = IPCUtil_DeserializeUint32(args, &(grid_event->event_duration));
        args = IPCUtil_DeserializeUint16(args, &(grid_event->event_id));
        args = IPCUtil_DeserializeUint8(args, &(grid_event->event_genre));
        args = IPCUtil_DeserializeUint8(args, &(grid_event->event_content));
        args = IPCUtil_DeserializeUint8(args, &(grid_event->event_rating));
        APPMGR_DBG(("APPMGRGenreSchEventEnq grid_event->event_start_day [%d]\n grid_event->event_start_time [%d]\n grid_event->event_duration [%d]\n grid_event->event_id [%d]\n ", grid_event->event_start_day, grid_event->event_start_time, grid_event->event_duration, grid_event->event_id));
        APPMGR_DBG(("APPMGRGenreSchEventEnq grid_event->event_genre [%d]\n grid_event->event_content [%d]\n grid_event->event_rating [%d]\n ", grid_event->event_genre, grid_event->event_content, grid_event->event_rating));
        if(grid_event->event_name != NULL)
        {
            args = IPCUtil_DeSerializeString(args, grid_event->event_name);
            APPMGR_DBG(("APPMGRGenreSchEventEnq grid_event->event_name[%s]\n", grid_event->event_name));
        }
    }
    else
    {
        APPMGR_ERROR_DBG((" APPMGRGenreSchEventEnq IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGRGenreSchEventEnq"));
    return status;
}


STATUS APPMGREnquiryGetServiceName (SERVICE_REF *service_ref,
                                    UBYTE *name,
                                    UBYTE max_size)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGREnquiryGetServiceName"));

    msg_in_len += sizeof(SERVICE_REF);
    msg_in_len += sizeof(uint8_t);

    msg_out_len += (max_size + 1);

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_NAME;

    IPCUtil_SerializeUint16(&msg,service_ref->service_id);
    IPCUtil_SerializeUint16(&msg,service_ref->transport_stream_id);
    IPCUtil_SerializeUint16(&msg,service_ref->original_network_id);
    IPCUtil_SerializeUint8(&msg,max_size);

    APPMGR_DBG(("APPMGREnquiryGetServiceName service_ref->service_id [%d]\n service_ref->transport_stream_id [%d]\n service_ref->original_network_id [%d]\n max_size[%ld]\n", service_ref->service_id, service_ref->transport_stream_id, service_ref->original_network_id, max_size));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGREnquiryGetServiceName IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        if(name != NULL)
        {
            args = IPCUtil_DeSerializeString(args,name);
            APPMGR_DBG(("APPMGREnquiryGetServiceName name[%s]\n", name));
        }
    }
    else
    {
        APPMGR_ERROR_DBG((" APPMGREnquiryGetServiceName IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGREnquiryGetServiceName"));
    return status;
}

STATUS APPMGRServiceCurrentComponentStatus(SERVICE_REF *service,
                                           COMPONENT_TYPE component_type,
                                           COMPONENT_STATUS *component_status,
                                           TAG xConnection)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    uint32_t status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRServiceCurrentComponentStatus"));
    msg_in_len += sizeof(SERVICE_REF);
    msg_in_len += sizeof(COMPONENT_TYPE);
    msg_in_len += sizeof(uint32_t);

    msg_out_len += sizeof(COMPONENT_STATUS);

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_SERVICE_CURRENT_COMPONENT_STATUS;

    IPCUtil_SerializeUint16(&msg, service->service_id);
    IPCUtil_SerializeUint16(&msg, service->transport_stream_id);
    IPCUtil_SerializeUint16(&msg, service->original_network_id);
    IPCUtil_SerializeUint32(&msg, component_type);
    IPCUtil_SerializeUint32(&msg, xConnection);
    APPMGR_DBG(("APPMGRServiceCurrentComponentStatus service->service_id [%d]\n service->transport_stream_id [%d]\n service->original_network_id [%d]\n ", service->service_id, service->transport_stream_id, service->original_network_id));
    APPMGR_DBG(("APPMGRServiceCurrentComponentStatus component_type[%d] xConnection[%x]\n", component_type, xConnection));

    status = IPCClient_SendSyncMsg(client_handle, &msg);

    APPMGR_DBG(("APPMGRServiceCurrentComponentStatus IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint32(args, (uint32_t *) component_status);
        APPMGR_DBG(("APPMGRServiceCurrentComponentStatus component_status [%d]\n", *component_status));
    }
    else
    {
        APPMGR_ERROR_DBG((" APPMGRServiceCurrentComponentStatusIPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGRServiceCurrentComponentStatus"));
    return status;
}


STATUS APPMGRServiceCurrentServiceStatus(SERVICE_REF *service,
                                         SERVICE_STATUS *service_status,
                                         TAG xConnection)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRServiceCurrentServiceStatus"));
    msg_in_len += sizeof(uint32_t);

    msg_out_len += sizeof(SERVICE_REF);
    msg_out_len += sizeof(SERVICE_STATUS);

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_SERVICE_CURRENT_SERVICE_STATUS;

    IPCUtil_SerializeUint32(&msg, xConnection);
    APPMGR_DBG(("APPMGRServiceCurrentServiceStatus service->service_id [%d] service->transport_stream_id [%d] service->original_network_id [%d] xConnection[%x]\n", service->service_id, service->transport_stream_id, service->original_network_id, xConnection));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRServiceCurrentServiceStatus IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args,  (uint8_t *)service, sizeof(SERVICE_REF));
        args = IPCUtil_DeserializeUint32(args, (uint32_t *) service_status);
        APPMGR_DBG(("APPMGRServiceCurrentServiceStatus service_status [%d]\n", *service_status));
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRServiceCurrentServiceStatus IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGRServiceCurrentServiceStatus"));
    return status;

}

STATUS APIReadOfflineMessagesWithNames(OFFLINE_MSG_SEARCH_FILTER search_filter,
    UBYTE *name, USHORT *msg_ids, USHORT *num_msgs)
{

    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t*args = NULL;
    STATUS status = ERROR;
    uint16_t name_len = 0, i = 0;;

    APPMGR_ENTRY_DBG((" APIReadOfflineMessagesWithNames"));

    name_len = strlen(name) + 1;

    msg_in_len += sizeof(uint32_t); /* for search_filter */
    msg_in_len += sizeof(uint16_t); /*for name length*/
    msg_in_len += name_len; /*for name */

    msg_out_len += sizeof(uint16_t);    /* for the num_msgs */
    msg_out_len += (sizeof(uint16_t) * MAX_NUMBER_OFFLINE_MESSAGES); /* for msg_ids */

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_API_READ_OFFLINE_MESSAGE_WITH_NAME;

    IPCUtil_SerializeUint32(&msg, search_filter);
    IPCUtil_SerializeUint16(&msg, name_len);
    IPCUtil_SerializeString(&msg, name);
    APPMGR_DBG(("APIReadOfflineMessagesWithNames search_filter[%ld]\n name_len[%d]\n name [%s]\n", search_filter, name_len, name));

    status = IPCClient_SendSyncMsg(client_handle, &msg) ;
    APPMGR_DBG(("APIReadOfflineMessagesWithNames IPCClient_SendSyncMsg return status [%d]\n", status));
    if (status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint16(args, num_msgs);
        APPMGR_DBG(("APIReadOfflineMessagesWithNames num_msgs [%s]\n", num_msgs));
        args = IPCUtil_DeSerializeData(args, msg_ids, sizeof(uint16_t) * MAX_NUMBER_OFFLINE_MESSAGES);
        for(i =0; i < MAX_NUMBER_OFFLINE_MESSAGES; i++)
        {
            APPMGR_DBG(("APIReadOfflineMessagesWithNames msg_ids [%x]", msg_ids[i]));
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APIReadOfflineMessagesWithNames IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APIReadOfflineMessagesWithNames"));
    return status;
}


STATUS APIResetHeader(USHORT msg_id,OFFLINE_MSG_HEADER* msg_header) // TODO :: need to understand actual functionality.
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APIResetHeader"));

    msg_in_len += sizeof(uint16_t);/*for msg_id */
    msg_in_len += sizeof(uint32_t); /* for msg_priority */
    msg_in_len += sizeof(uint32_t); /* for sender_id */
    msg_in_len += sizeof(uint32_t); /* for receiver_id */
    msg_in_len += sizeof(uint32_t); /* for msg_size */
    msg_in_len += MAX_NAME_STR_LEN; /* for sender_app_name */
    msg_in_len += MAX_NAME_STR_LEN; /* for receiver_app_name */
    msg_in_len += MAX_NAME_STR_LEN; /* for msg_name */
    msg_in_len += sizeof(uint32_t); /* for sender_data_size */
    msg_in_len += msg_header->sender_data_size; /*for sender_data*/


    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_API_RESET_HEADER;

    IPCUtil_SerializeUint16(&msg, msg_id);
    IPCUtil_SerializeUint32(&msg, msg_header->msg_priority);
    IPCUtil_SerializeUint32(&msg, msg_header->sender_id);
    IPCUtil_SerializeUint32(&msg, msg_header->receiver_id);
    IPCUtil_SerializeUint32(&msg, msg_header->msg_size);
    IPCUtil_SerializeData(&msg,msg_header->sender_app_name,MAX_NAME_STR_LEN);
    IPCUtil_SerializeData(&msg,msg_header->receiver_app_name,MAX_NAME_STR_LEN);
    IPCUtil_SerializeData(&msg,msg_header->msg_name,MAX_NAME_STR_LEN);
    IPCUtil_SerializeUint32(&msg, msg_header->sender_data_size);
    IPCUtil_SerializeString(&msg, msg_header->sender_data);

    APPMGR_DBG(("APIResetHeader---> msg_id [%d]\n msg_header->msg_priority[%ld]\n msg_header->sender_id[%ld]\n msg_header->receiver_id[%ld]\n", msg_id, msg_header->msg_priority, msg_header->sender_id, msg_header->receiver_id));
    APPMGR_DBG(("APIResetHeader --->msg_header->msg_size[%ld]\n msg_header->sender_app_name[%s]\n msg_header->receiver_app_name[%s]\n msg_header->msg_name[%s]\n", msg_header->msg_size,  msg_header->sender_app_name, msg_header->receiver_app_name, msg_header->msg_name));
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APIResetHeader IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APIResetHeader"));
    return status;
}

STATUS APIResetPayload(USHORT msg_id,UBYTE * payload, ULONG payload_size) // TODO :: need to understand actual functionality.
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APIResetPayload"));

    msg_in_len += sizeof(uint16_t);/*for msg_id */
    msg_in_len += sizeof(uint32_t);/*for payload_size*/
    msg_in_len += payload_size;/*for payload */

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_API_RESET_PAYLOAD;

    IPCUtil_SerializeUint16(&msg, msg_id);
    IPCUtil_SerializeUint32(&msg, payload_size);
    IPCUtil_SerializeString(&msg, payload);
    APPMGR_DBG(("APIResetPayload msg_id [%d]\n payload_size[%ld]\n payload[%s]\n ", msg_id, payload_size, payload));

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APIResetPayload IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APIResetPayload"));
    return status;
}

STATUS APISendOfflineMessage(OFFLINE_MSG_HEADER* msg_header,UBYTE* payload)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    uint32_t payload_len = 0;
    APPMGR_ENTRY_DBG((" APISendOfflineMessage"));
    payload_len = strlen(payload) + 1;

    msg_in_len += sizeof(uint32_t); /* for msg_priority */
    msg_in_len += sizeof(uint32_t); /* for sender_id */
    msg_in_len += sizeof(uint32_t); /* for receiver_id */
    msg_in_len += sizeof(uint32_t); /* for msg_size */
    msg_in_len += MAX_NAME_STR_LEN; /* for sender_app_name */
    msg_in_len += MAX_NAME_STR_LEN; /* for receiver_app_name */
    msg_in_len += MAX_NAME_STR_LEN; /* for msg_name */
    msg_in_len += sizeof(uint32_t); /* for sender_data_size */
    msg_in_len += msg_header->sender_data_size; /*for sender_data*/
    msg_in_len += sizeof(uint32_t); /* for payload_len */
    msg_in_len += payload_len;   /*for payload */


    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_API_SEND_OFFLINE_MESSAGE;

    IPCUtil_SerializeUint32(&msg, msg_header->msg_priority);
    IPCUtil_SerializeUint32(&msg, msg_header->sender_id);
    IPCUtil_SerializeUint32(&msg, msg_header->receiver_id);
    IPCUtil_SerializeUint32(&msg, msg_header->msg_size);
    IPCUtil_SerializeData(&msg,msg_header->sender_app_name,MAX_NAME_STR_LEN);
    IPCUtil_SerializeData(&msg,msg_header->receiver_app_name,MAX_NAME_STR_LEN);
    IPCUtil_SerializeData(&msg,msg_header->msg_name,MAX_NAME_STR_LEN);
    IPCUtil_SerializeUint32(&msg, msg_header->sender_data_size);
    IPCUtil_SerializeString(&msg, msg_header->sender_data);
    IPCUtil_SerializeUint32(&msg, payload_len);
    IPCUtil_SerializeString(&msg, payload);
    APPMGR_DBG(("APISendOfflineMessage--> msg_header->msg_priority[%ld]\n msg_header->sender_id[%ld]\n msg_header->receiver_id[%ld]\n", msg_header->msg_priority, msg_header->sender_id, msg_header->receiver_id));
    APPMGR_DBG((" APISendOfflineMessage--> msg_header->msg_size[%ld]\n msg_header->sender_app_name[%s]\n msg_header->receiver_app_name[%s]\n msg_header->msg_name[%s]\n", msg_header->msg_size,  msg_header->sender_app_name, msg_header->receiver_app_name, msg_header->msg_name));
    APPMGR_DBG(("APIResetPayload --> msg_header->sender_data_size[%ld]\n msg_header->sender_data[%d]\n payload_len[%ld]\n payload[%s]\n ", msg_header->sender_data_size, msg_header->sender_data, payload_len, payload));
    status = IPCClient_SendMsg(client_handle, &msg);
    APPMGR_DBG(("APIResetPayload IPCClient_SendSyncMsg return status [%d]\n", status));
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APISendOfflineMessage"));
    return status;
}

STATUS APIGetClientAdditionalHeaderData(USHORT msg_id, ULONG* sender_data_size)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APIGetClientAdditionalHeaderData"));
    msg_in_len += sizeof(uint16_t); /* for msg_id */

    msg_out_len += sizeof(uint32_t);  /* for sender_data_size */

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_API_GET_GET_CLIENT_ADDITIONAL_HEADER_DATA;

    IPCUtil_SerializeUint16(&msg, msg_id);
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APIGetClientAdditionalHeaderData msg_id[%d]\n IPCClient_SendSyncMsg return status [%d]\n", msg_id, status));
    if( status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint32(args, sender_data_size);
        APPMGR_DBG(("APIGetClientAdditionalHeaderData sender_data_size [%d]\n", sender_data_size));
    }
    else
    {
        APPMGR_ERROR_DBG(("APIGetClientAdditionalHeaderData IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APIGetClientAdditionalHeaderData"));
    return status;
}

STATUS APIGetMsgPayloadSize(USHORT msg_id,ULONG* msg_size)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APIGetMsgPayloadSize"));
    msg_in_len += sizeof(uint16_t); /* for msg_id */

    msg_out_len += sizeof(uint32_t);  /* for msg_size */

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_API_GET_MSG_PAYLOAD_SIZE;

    IPCUtil_SerializeUint16(&msg, msg_id);
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APIGetMsgPayloadSize IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint32(args,msg_size);
        APPMGR_DBG(("APIGetMsgPayloadSize msg_size [%d]\n", msg_size));
    }
    else
    {
        APPMGR_ERROR_DBG(("APIGetMsgPayloadSize IPCClient_SendSyncMsg FAILED"));
    }

    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APIGetMsgPayloadSize"));
    return status;
}
STATUS APIReadOfflineMessage(USHORT msg_id, UBYTE* payload, OFFLINE_MSG_HEADER* message_header) //TODO :: sync or async
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;
    uint32_t payLoadSize = 0, senderdataSize = 0;
    APPMGR_ENTRY_DBG((" APIReadOfflineMessage"));

    APIGetMsgPayloadSize(msg_id, &payLoadSize);
    APIGetClientAdditionalHeaderData(msg_id, &senderdataSize);

    msg_in_len += sizeof(uint16_t); /* for msg_id */

    msg_out_len += sizeof(uint32_t); /* for api_status */
    msg_out_len += payLoadSize ;   /* for payLoad */
    msg_out_len += sizeof(uint32_t); /* for msg_priority */
    msg_out_len += sizeof(uint32_t); /* for sender_id */
    msg_out_len += sizeof(uint32_t); /* for receiver_id */
    msg_out_len += sizeof(uint32_t); /* for msg_size */
    msg_out_len += MAX_NAME_STR_LEN; /* for sender_app_name */
    msg_out_len += MAX_NAME_STR_LEN; /* for receiver_app_name */
    msg_out_len += MAX_NAME_STR_LEN; /* for msg_name */
    msg_in_len += sizeof(uint32_t); /* for sender_data_size */
    msg_out_len += senderdataSize;/*for sender_data*/


    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_API_READ_OFFLINE_MESSAGE;

    IPCUtil_SerializeUint16(&msg,msg_id);

    status = IPCClient_SendSyncMsg(client_handle, &msg) ;
    APPMGR_DBG(("APIReadOfflineMessage msg_id[%d]\n IPCClient_SendSyncMsg return status [%d]\n", msg_id, status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        if((payload != NULL) && (message_header != NULL))
        {
            args = IPCUtil_DeSerializeString(args,payload);
            args = IPCUtil_DeserializeUint32(args, &message_header->msg_priority);
            args = IPCUtil_DeserializeUint32(args, &message_header->sender_id);
            args = IPCUtil_DeserializeUint32(args, &message_header->receiver_id);
            args = IPCUtil_DeserializeUint32(args, &message_header->msg_size);
            args = IPCUtil_DeSerializeData(args,message_header->sender_app_name,MAX_NAME_STR_LEN);
            args = IPCUtil_DeSerializeData(args,message_header->receiver_app_name,MAX_NAME_STR_LEN);
            args = IPCUtil_DeSerializeData(args,message_header->msg_name,MAX_NAME_STR_LEN);
            args = IPCUtil_DeserializeUint32(args, &message_header->sender_data_size);
            args = IPCUtil_DeSerializeString(args, message_header->sender_data);
            APPMGR_DBG(("APIReadOfflineMessage payload [%s]\n message_header->msg_priority[%ld]\n message_header->sender_id[%ld]\n message_header->receiver_id[%ld]\n", payload, message_header->msg_priority, message_header->sender_id, message_header->receiver_id));
            APPMGR_DBG((" APIReadOfflineMessage message_header->msg_size[%ld]\n message_header->sender_app_name[%s]\n message_header->receiver_app_name[%s]\n message_header->msg_name[%s]\n", message_header->msg_size,  message_header->sender_app_name, message_header->receiver_app_name, message_header->msg_name));
            APPMGR_DBG(("APIReadOfflineMessage message_header->sender_data_size[%ld]\n message_header->sender_data[%d]\n", message_header->sender_data_size, message_header->sender_data));
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APIReadOfflineMessage IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APIReadOfflineMessage"));
    return status;
}
STATUS APIDeleteOfflineMessage(USHORT msg_id)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APIDeleteOfflineMessage"));
    msg_in_len += sizeof(uint16_t);/*for msg_id*/

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_API_DELETE_OFFLINE_MESSAGE;

    IPCUtil_SerializeUint16(&msg, msg_id);

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APIDeleteOfflineMessage msg_id[%d]\n IPCClient_SendSyncMsg return status [%d]\n", msg_id, status));
    APPMGR_EXIT_DBG(("APIDeleteOfflineMessage"));
    return status;
}

STATUS APPAMS_SignalPrivateData(UBYTE *data, USHORT dataLen)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_in_len = 0;
    uint16_t msg_out_len = 0;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPAMS_SignalPrivateData"));
    msg_in_len += sizeof(uint16_t);/*for dataLen*/
    msg_in_len += dataLen; /*for data*/

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_ID_APPAMS_SIGNAL_PRIVATE_DATA;

    IPCUtil_SerializeUint16(&msg, dataLen);
    IPCUtil_SerializeString(&msg, data);
    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPAMS_SignalPrivateData dataLen[%d]\n data[%s]\n IPCClient_SendSyncMsg return status [%d]\n", dataLen, data, status));

    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPAMS_SignalPrivateData"));
    return status;
}

STATUS APPMGR_GetCurrentOSDHeight(USHORT *height)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    msg_out_len += sizeof(uint16_t);  /* for height */

    IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_API_GET_OSD_HEIGHT;

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint16(args, height);
    }

    IPCUtil_FreeMessage(&msg);
    return status;
}


STATUS APPMGR_GetCurrentOSDWidth(USHORT *width)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    msg_out_len += sizeof(uint16_t);  /* for width */

    IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_API_GET_OSD_WIDTH;

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint16(args, width);
    }

    IPCUtil_FreeMessage(&msg);
    return status;
}

STATUS APPMGR_GetInputResolution(USHORT* resolution)
{
    IPCUtil_Message msg = {0};
    uint16_t msg_out_len = 0;
    uint8_t *args = NULL;
    STATUS status = ERROR;

    msg_out_len += sizeof(uint16_t);  /* for resolution */

    IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_GET_INPUT_RESOLUTION;

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint16(args, resolution);
    }

    IPCUtil_FreeMessage(&msg);
    return status;
}


#ifdef FEATURE_OVERLAY_APP
STATUS APPMGRGetOverlayApplicationProperties(_out_ UBYTE** url, _out_ APPMGR_OVERLAY_PROPERTIES* overlay_prop)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_in_len = 0;
    uint32_t msg_out_len = 0;
    uint8_t *args = NULL;
    uint16_t buffer_len = 0;
    uint32_t status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRGetOverlayApplicationProperties"));

    msg_out_len +=sizeof(uint16_t);/*for url length*/
    msg_out_len += APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE;
    msg_out_len +=sizeof(uint32_t);
    msg_out_len +=sizeof(uint32_t);
    msg_out_len +=sizeof(uint32_t);
    msg_out_len +=sizeof(uint32_t);
    msg_out_len +=sizeof(sizeof(APPMGR_RECTANGLE));
    msg_out_len +=sizeof(sizeof(APPMGR_RECTANGLE));
    msg_out_len +=sizeof(sizeof(APPMGR_RECTANGLE));
    msg_out_len +=sizeof(uint32_t);

    IPCUtil_AllocateMessage(&msg,msg_in_len,msg_out_len);
    *(msg.msg_id) = APPMGR_RPC_MSG_GET_OVERLAY_APP_PROPERTIES;

    status = IPCClient_SendSyncMsg(client_handle, &msg);
    APPMGR_DBG(("APPMGRGetOverlayApplicationProperties : IPCClient_SendSyncMsg return status [%d]\n", status));
    if(status == OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint16(args, &buffer_len);

        *url = malloc(buffer_len + 1);
        if(*url != NULL)
        {
            args = IPCUtil_DeSerializeString(args, *url);
            args = IPCUtil_DeserializeUint32(args, &(overlay_prop->application_id));
            args = IPCUtil_DeserializeUint32(args, &(overlay_prop->provider_id));
            args = IPCUtil_DeserializeUint32(args, &(overlay_prop->is_full_screen));
            args = IPCUtil_DeserializeUint32(args, &(overlay_prop->is_service_bound));

            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_input_rect.x));
            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_input_rect.y));
            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_input_rect.width));
            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_input_rect.height));
            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_output_rect.x));
            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_output_rect.y));
            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_output_rect.width));
            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_output_rect.height));

            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_active_bounds.x));
            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_active_bounds.y));
            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_active_bounds.width));
            args = IPCUtil_DeserializeUint16(args, &(overlay_prop->overlay_active_bounds.height));
            args = IPCUtil_DeserializeUint32(args, &(overlay_prop->engine_type));
        }
        else
        {
            *url = NULL;
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRGetOverlayApplicationProperties IPCClient_SendSyncMsg FAILED"));
    }
    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG(("APPMGRGetOverlayApplicationProperties"));
    return status;
}
#endif
#ifdef FEATURE_CMAF
ULONG APPMGR_Internal_CLIENT_GetIPCClientHandle()
{
    return client_handle;
}
#endif /* FEATURE_CMAF */

#if defined(FEATURE_CMAF) && defined(FEATURE_APPSTORE)

STATUS APPMGR_RegisterConfigureKeysListener(APPMGR_ConfigureKeysRequestListener listener)
{
    f_configure_keys_listener = listener;
    return OK;
}
STATUS APPMGR_UnRegisterConfigureKeysListener(void)
{
    f_configure_keys_listener = NULL;
    return OK;
}

#endif
