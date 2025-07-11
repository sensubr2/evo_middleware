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
*  Project Name        :  AppEngine
*  Task/Module Name    :  AppEngine listener
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Callback between the Client(EPG/ITV/BROWSER/NF)
*                         and server for Register/Deregister handlers.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#include "type.h"
#include <nds/xstd.h>
#include "hditype.h"
#include "device.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiipc.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

#ifdef _DEBUG
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

/*********************Global function declearation *************************/
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
extern void PREINTOTTAPPReset_HandlerStub(_in_ void *payload,_in_ void *clbk_fp);
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

extern void NETWORKSEARCHCLIENT_HandlerStub(void *payload, void *clbk_fp);
extern void TRANSPORTSTREAMCLIENT_SignalQualityExHandlerStub(void *payload, void *clbk_fp);
extern void TRANSPORTSTREAMCLIENT_LockStatusHandlerStub(void *payload, void *clbk_fp);
extern void DVBSIMCLIENT_TableAcquiredHandlerStub(void *payload, void *clbk_fp);
extern void DVBSIMCLIENT_TOTUpdateHandlerStub(void *payload, void *clbk_fp);
extern void STREAMSTATECLIENT_StatusChangeHandlerStub(void *payload, void *clbk_fp);
#ifdef FEATURE_EPG_ADS
extern void EPGADSCLIENT_AcquisitionStatusHandlerStub(_in_ void *payload, _in_ void *clbk_fp);
#endif /* FEATURE_EPG_ADS */
extern void IPCLIENT_PingStatusStub(void *payload, void *clbk_fp);
extern void XTVSIMCLIENT_NotifyReminderToEPGStub(void *payload, void *clbk_fp);
extern void VIDEOGUARDCLIENT_CAStatusHandlerStub(void *payload, void *clbk_fp);
extern void VIDEOGUARDCLIENT_CASystemHandlerStub(void *payload, void *clbk_fp);
extern void VIDEOGUARDCLIENT_ProximityEnforcementHandlerStub(void *payload, void *clbk_fp);
extern void BMAILCLIENT_BmailStatusHandlerStub(void *payload, void *clbk_fp);
extern void MEDIAPLAYERCLIENT_CallbackHandlerStub(void *payload, void *clbk_fp);
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
extern void PLAYERCLIENT_HandlePlayerUpdateStub(_in_ void *payload, _in_ void *clbk_fp);
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
#ifdef FEATURE_SECTION_FILTER_SUPPORT
extern void SECTIONFILTERCLIENT_HandlerStub(void *payload, void *clbk_fp);
#endif  /* FEATURE_SECTION_FILTER_SUPPORT */
extern void DVBSIMCLIENT_ServiceListUpdateHandlerStub(void *payload, void* clbk);
extern void SYSTEMCLIENT_StandByModeHandlerStub(void *payload, void *clbk_fp);

#ifdef ENABLE_OFS
extern void OFSCLIENT_RegisterClientHandlerStub(_in_ void *payload, _in_ void *clbk_fp);
#endif
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
extern void APPURCMCLIENT_URCMConflictHandlerStub(_in_ void *payload, _in_ void *clbk_fp);
#endif
extern void CONTEXTCLIENT_CallbackHandlerStub(_in_ void *payload, _in_ void *clbk_fp);
extern void DroidQTestStart_HandlerStub(_in_ void *payload,_in_ void *clbk_fp);

/*********************Static variables declearation ************************/

typedef void* APPLISTENER_CLBK;

typedef void (*APPLISTENER_STUB_CLBK)(void *payload, void *clbk_fp);

typedef struct _APPLISTENER_CLBK_MAP
{
    APPLISTENER_STUB_CLBK stub_fn;  /* Functions registered to deserialize events */
    APPLISTENER_CLBK callback;      /* Client registered Callback to notify events */
    EPGE_EVENT_ID _id;
}APPLISTENER_CLBK_MAP;

static APPLISTENER_CLBK_MAP f_applistener_map_table[] = {
{NETWORKSEARCHCLIENT_HandlerStub, NULL, EPGE_EVENT_ID_NW_SEARCH},
{NULL, NULL,  EPGE_EVENT_ID_SIG_QUALITY},
{TRANSPORTSTREAMCLIENT_SignalQualityExHandlerStub, NULL, EPGE_EVENT_ID_SIG_QUALITY_EX},
{DVBSIMCLIENT_TableAcquiredHandlerStub, NULL, EPGE_EVENT_ID_EPG_UPDATE},
{STREAMSTATECLIENT_StatusChangeHandlerStub, NULL, EPGE_EVENT_ID_STREAM_STATE},
{TRANSPORTSTREAMCLIENT_LockStatusHandlerStub, NULL, EPGE_EVENT_ID_CURRENT_LOCK_STATUS},
{DVBSIMCLIENT_TOTUpdateHandlerStub, NULL, EPGE_EVENT_ID_TOT_UPDATE},
{DVBSIMCLIENT_PATUpdateHandlerStub, NULL, EPGE_EVENT_ID_PAT_UPDATE},

#ifdef FEATURE_EPG_ADS
{EPGADSCLIENT_AcquisitionStatusHandlerStub, NULL, EPGE_EVENT_ID_ADS_ACQUISITION_STATUS},
#endif /* FEATURE_EPG_ADS */

{XTVSIMCLIENT_NotifyReminderToEPGStub, NULL, EPGE_EVENT_ID_XTV_EVENT_REMINDER},

#ifdef FEATURE_IP_SUPPORT
{IPCLIENT_PingStatusStub, NULL, EPGE_EVENT_ID_PINGSTAUTS_UPDATE},
#endif /* FEATURE_IP_SUPPORT */

{VIDEOGUARDCLIENT_CAStatusHandlerStub,NULL, EPGE_EVENT_ID_CA_STATUS},
{VIDEOGUARDCLIENT_CASystemHandlerStub,NULL, EPGE_EVENT_ID_CA_SYSTEM},
{VIDEOGUARDCLIENT_ProximityEnforcementHandlerStub, NULL, EPGE_EVENT_ID_PROXIMITY_ENFORCEMENT},

#ifdef FEATURE_BMAIL
{BMAILCLIENT_BmailStatusHandlerStub,  NULL,EPGE_EVENT_ID_BMAIL_STATUS},
#endif /* FEATURE_BMAIL */

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
{MEDIAPLAYERCLIENT_CallbackHandlerStub, NULL, EPGE_EVENT_ID_MP_REGISTER_CLIENT_NOTIFY},
#endif

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
{PLAYERCLIENT_HandlePlayerUpdateStub,NULL, EPGE_EVENT_ID_IP_PLAYER_UPDATE},
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

#ifdef FEATURE_SECTION_FILTER_SUPPORT
{SECTIONFILTERCLIENT_HandlerStub, NULL, EPGE_EVENT_ID_SECTION_FILTER_STATUS},
#endif

{DVBSIMCLIENT_ServiceListUpdateHandlerStub, NULL, EPGE_EVENT_ID_SERVICE_LIST_UPDATE},
{SYSTEMCLIENT_StandByModeHandlerStub,NULL, EPGE_EVENT_ID_SYSTEM_STANDBY_MODE},
{OFSCLIENT_RegisterClientHandlerStub,NULL, EPGE_EVENT_ID_OBJECT_ACQUIRED_STATUS},

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
{APPURCMCLIENT_URCMConflictHandlerStub, NULL, EPGE_EVENT_ID_URCM_LIVE_TUNE_CONFLICT_ITEMS},
#endif

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
{PREINTOTTAPPReset_HandlerStub, NULL, EPGE_EVENT_ID_PREINTOTTAPP_RESET},
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

{CONTEXTCLIENT_CallbackHandlerStub, NULL, EPGE_EVENT_ID_CONTEXT_REGISTER_CLIENT_NOTIFY},
#ifdef DROID_DEBUG
{DroidQTestStart_HandlerStub, NULL, EPGE_EVENT_ID_START_DROID_QTEST},
#endif

{NULL, NULL, EPGE_EVENT_ID_MAX}
};

/*********************Static function declearation *************************/

static void RegisterCallback(EPGE_EVENT_ID event, void *handler);
static APPLISTENER_CLBK_MAP* GetAppListenerClbkMap(EPGE_EVENT_ID id);

/***************************************************************************/

void APPLISTENER_RegisterCallback(EPGE_EVENT_ID event, void *handler)
{
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;
    IPCUtil_Message msg     = {0};
    uint32_t        msg_len = 0u;
    BOOLEAN         reg     = FALSE;

    /* store the actual application callback func in Client RPC */
    RegisterCallback(event, handler);

    if (handler)
        reg = TRUE;

    EPGE_DBG(("APPLISTENER_RegisterCallback: event[%d] register[%d]", event, reg));
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, event);
    stat |= IPCUtil_SerializeUint8(&msg, reg);

    if (SERIALIZE_OK == stat)
    {
        *msg.msg_id = EPGE_RPC_FUNC_ID_REG_CLBK;

        /* Send message to server to reg/de-reg callback */
        APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("APPLISTENER_RegisterCallback: Exit"));
}

void APPLISTENER_HandleNotifyEvent(uint32_t req_id,
                                   uint8_t *pl,
                                   uint32_t pl_sz)
{
    EPGE_EVENT_ID event = EPGE_EVENT_ID_MAX;
    APPLISTENER_CLBK_MAP *app_listener_map = NULL;
    EPGE_DBG(("APPLISTENER_HandleNotifyEvent: event[%d]", event));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &event);
    if (event < EPGE_EVENT_ID_MAX)
    {
        app_listener_map = GetAppListenerClbkMap(event);
        if((app_listener_map != NULL) &&
           (app_listener_map->stub_fn != NULL) &&
           (app_listener_map->callback != NULL) &&
           (app_listener_map->_id < EPGE_EVENT_ID_MAX))
        {
             app_listener_map->stub_fn((void*)pl, app_listener_map->callback);
        }
    }
    else
    {
        EPGE_DBG(("Register_callback: callback fn exist not found for event"));
    }
}

STATUS APPLISTENER_RegisterCallbackWithInfo(EPGE_EVENT_ID event, void *handler, IPCUtil_Message *msg)
{
    /* store the actual application callback func in Client RPC */
    RegisterCallback(event, handler);

    EPGE_DBG(("APPLISTENER_RegisterCallback: event[%d]", event));

    /* Send message to server to reg/de-reg callback */
    return APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, msg);
}

static void RegisterCallback(EPGE_EVENT_ID event, void *handler)
{
    APPLISTENER_CLBK_MAP *app_clbk_map = GetAppListenerClbkMap(event);
    if(app_clbk_map != NULL)
    {
        app_clbk_map->callback = handler;
    }
    else
    {
        EPGE_DBG(("RegisterCallback: event[%d] is failed", event));
    }
}

static APPLISTENER_CLBK_MAP* GetAppListenerClbkMap(EPGE_EVENT_ID id)
{
    uint32_t i = 0;
    uint32_t arr_size = sizeof(f_applistener_map_table)/sizeof(APPLISTENER_CLBK_MAP);
    APPLISTENER_CLBK_MAP *ret = NULL;

    EPGE_DBG((" %s - %d", __func__, __LINE__));
    for(i=0; i < arr_size; i++)
    {
        if(f_applistener_map_table[i]._id == id)
        {
            ret = &(f_applistener_map_table[i]);
            EPGE_DBG((" %s - %d: Found the maping listner for id = %d at f_applistener_map_table[%d]", __func__, __LINE__, id, i));
            break;
        }
    }
    return ret;
}

