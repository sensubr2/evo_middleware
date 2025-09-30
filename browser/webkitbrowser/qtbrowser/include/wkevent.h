/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webkit Browser Event Registering
*  File Name           :  wkevent.h
*  Author              :  prashanth
*
*  Description         :
*
******************************************************************************/

#ifndef _WKEVENT_H_
#define _WKEVENT_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef STATUS (*GlobalEventHandlerCallback)(void* userData, ULONG event, void* payload);
#ifdef ENABLE_MULTI_PROCESS
typedef STATUS (*GlobalEventSyncHandlerCallback)(ULONG event, void* payload);
#endif

typedef struct _GlobalEventHandlerData {
    void* userData;
    GlobalEventHandlerCallback handler;
#ifdef ENABLE_MULTI_PROCESS
    GlobalEventSyncHandlerCallback syncHandler;
#endif
} GlobalEventHandlerData;

typedef STATUS (*CaStatusCallback)(void* user_data, ULONG event, void* payload);

typedef struct _CA_HANDLER_DATA
{
   void* user_data;
   CaStatusCallback handler;

} CA_HANDLER_DATA;

typedef STATUS (*CardStatusCallback)(void* user_data, ULONG event, void* payload);

typedef struct _CARD_SATUS_HANDLER_DATA
{
   void* user_data;
   CardStatusCallback handler;

} CARD_STATUS_HANDLER_DATA;

typedef STATUS (*ServiceSelectionStatusCallback)(void* user_data, ULONG event, void *payload);
typedef STATUS (*StartUrlTriggerCallback)(void* user_data, ULONG event, void *payload);
typedef STATUS (*SecondTickerCallback)(void* user_data, ULONG event, void *payload);

typedef struct _SERVICESELECTIONSTATUS_HANDLER_DATA
{
   void* user_data;
   ServiceSelectionStatusCallback handler;
   StartUrlTriggerCallback        urlTriggerHandler;
   SecondTickerCallback           secondTickerHandler;
} SERVICESELECTIONSTATUS_HANDLER_DATA;

typedef STATUS (*MediaPlayerServiceStatusCallback)(void* user_data, ULONG event, void *payload);

typedef STATUS (*NWStatusCallback)(void* user_data, ULONG event, void* payload);

typedef struct _NW_SATUS_HANDLER_DATA
{
   void* user_data;
   NWStatusCallback handler;

} NW_SATUS_HANDLER_DATA;

typedef void (*PingStatusCallback)(void* user_data, ULONG event, void* payload);

typedef struct _PING_SATUS_HANDLER_DATA
{
   void* user_data;
   PingStatusCallback handler;

} PING_SATUS_HANDLER_DATA;

typedef void (*DNSStatusCallback)(void* user_data, ULONG event, void* payload);

typedef struct _DNS_STATUS_HANDLER_DATA
{
   void* user_data;
   DNSStatusCallback handler;

} DNS_STATUS_HANDLER_DATA;

void WKEVENT_Init(void);

void WKEVENT_Finalize(void);

#ifdef ENABLE_MULTI_PROCESS
void WKEVENT_RegisterGlobalEventHandler(void* userData, GlobalEventHandlerCallback handler, GlobalEventSyncHandlerCallback syncHandler);
#else
void WKEVENT_RegisterGlobalEventHandler(void* userData, GlobalEventHandlerCallback handler);
#endif

void WKEVENT_RegisterCaStatusHandler(void* user_data, CaStatusCallback handler);

void WKEVENT_RegisterCardStatusHandler(void* user_data, CardStatusCallback handler);

void WKEVENT_RegisterServiceSelectionStatusHandler(void* user_data,
                                ServiceSelectionStatusCallback handler,
                                StartUrlTriggerCallback urlTriggerHandler,
                                SecondTickerCallback    secondsTickerHandler);

void WKEVENT_RegisterNWStatusHandler(void* user_data, NWStatusCallback handler);

void WKEVENT_RegisterAppStateChangeCallback(StateChangeCallback handler);


#ifdef FEATURE_OVERLAY_APP

typedef STATUS (*AppMgrStateChangeCallback)(void* user_data,
    APPMGR_APPLICATION_HANDLE app_handle, APPMGR_APP_STATE app_state);


typedef struct _APPMGR_STATE_CLBK
{
   void* user_data;
   AppMgrStateChangeCallback handler;
} APPMGR_STATE_CLBK;

typedef STATUS (*AppMgrMessageNotifyCallback)(void* user_data, APPMGR_APP_MESSAGE_DATA *message_data);

typedef struct _APPMGR_MSG_CLBK
{
   void* user_data;
   AppMgrMessageNotifyCallback handler;
} APPMGR_MSG_CLBK;

void WKEVENT_SetAppMgrStateChangeCallback(void* user_data, AppMgrStateChangeCallback handler);

void WKEVENT_SetAppMgrMessageNotify(void* user_data, AppMgrMessageNotifyCallback handler);

/* WebKit Application Engine call back for any state change notifications from App Mgr */
STATUS WKEVENT_AppMgrStateChangeHandler(APPMGR_APPLICATION_HANDLE app_handle,
    APPMGR_OVERLAY_APP_STATE prev_state, APPMGR_OVERLAY_APP_STATE curr_state);

/* WebKit Application Engine call back for any message notifications from App Mgr */
STATUS WKEVENT_AppMgrMsgHandler(APPMGR_APP_MESSAGE_DATA *message_data);

#endif /* FEATURE_OVERLAY_APP */

#ifdef __cplusplus
};
#endif

#endif /* _WKEVENT_H_ */

