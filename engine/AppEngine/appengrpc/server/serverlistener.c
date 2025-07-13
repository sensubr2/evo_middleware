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
*  Task/Module Name    :  Register Listeners to AppEngine
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Register Listeners to AppEngine. When listener gets
*                         triggered will send message to Client.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "device.h"
#include "nds/xstd.h"
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicontext.h"
#include "apiipc.h"
#include "locator.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "locator.h"

/* AppEngine */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "streamstate.h"
#include "networksearch.h"
#include "epgads.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "networksearchserver.h"
#include "transportstreamserver.h"
#include "dvbsimserver.h"
#include "streamstateserver.h"
#include "serverlistener.h"
#include "epgadsserver.h"
#include "xtvsimserver.h"
#include "ipserver.h"
#include "videoguardserver.h"
#include "bmailserver.h"
#include "systemserver.h"
#include "ofsserver.h"

#include"playerserver.h"
#include "mediaplayerserver.h"
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#include "preintottappserver.h"
#endif

#ifdef FEATURE_SECTION_FILTER_SUPPORT
#include "sectionfilterserver.h"
#endif

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
#include "urcm.h"
#include "appurcm.h"
#include "appurcmserver.h"
#endif
#include "contextserver.h"

#ifdef DROID_DEBUG
#include "droidqtestserver.h"
#endif

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

typedef SYSTEM_STATUS (*SERVERLISTENER_STUB_CLBK)(BOOLEAN reg,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);
typedef struct _SERVERLISTENER_CLBK_MAP
{
    SERVERLISTENER_STUB_CLBK stub_fn;
    EPGE_EVENT_ID _id;
}SERVERLISTENER_CLBK_MAP;


/******************* Static Variable declarations *****************/

/* Array to hold the Event ID, Stub function and Callback func to register to AppEngine */
static SERVERLISTENER_CLBK_MAP f_appeng_server_clbk_map[] = {
{ENGAPINetworkSearchRegisterSearchHandler_Stub,EPGE_EVENT_ID_NW_SEARCH},
{ENGAPITransportStreamRegisterSignalQualityHandler_Stub,EPGE_EVENT_ID_SIG_QUALITY},
{ENGAPITransportStreamRegisterSignalQualityExHandler_Stub,EPGE_EVENT_ID_SIG_QUALITY_EX},
{ENGAPIDvbSimRegisterSIChangeHandler_Stub,EPGE_EVENT_ID_EPG_UPDATE},
{ENGAPIStreamStateRegisterStreamStateHandler_Stub,EPGE_EVENT_ID_STREAM_STATE},
{ENGAPITransportStreamRegisterSignalLockHandler_Stub, EPGE_EVENT_ID_CURRENT_LOCK_STATUS},
{ENGAPIDvbSimRegisterTOTUpdateHandler_Stub,EPGE_EVENT_ID_TOT_UPDATE},
{ENGAPIDvbSimRegisterPATNotifyCallback_Stub,EPGE_EVENT_ID_PAT_UPDATE },

#ifdef FEATURE_EPG_ADS
{ENGAPIEPGADSRegisterAdAcquistionHandler_Stub,EPGE_EVENT_ID_ADS_ACQUISITION_STATUS},
#endif /* FEATURE_EPG_ADS */

{ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler_Stub,EPGE_EVENT_ID_XTV_EVENT_REMINDER},

#ifdef FEATURE_IP_SUPPORT
{ENGAPIIPGetPingStatus_Dummy,EPGE_EVENT_ID_PINGSTAUTS_UPDATE},
#endif /* FEATURE_IP_SUPPORT */

{ENGAPIVideoguardRegisterCAStatusHandler_Stub,EPGE_EVENT_ID_CA_STATUS},
{ENGAPIVideoguardRegisterCASystemHandler_Stub,EPGE_EVENT_ID_CA_SYSTEM},
{ENGAPIVideoguardRegisterProximityEnforcementHandler_Stub,EPGE_EVENT_ID_PROXIMITY_ENFORCEMENT},

#ifdef FEATURE_BMAIL
{ENGAPIBmailRegisterBmailStatusHandler_Stub,EPGE_EVENT_ID_BMAIL_STATUS},
#endif /* FEATURE_BMAIL */

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
{ENGAPIMEDIAPLAYERRegisterClient_Stub,EPGE_EVENT_ID_MP_REGISTER_CLIENT_NOTIFY},
#endif

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
{ENGAPIPlayerServerRegistercallback_Stub,EPGE_EVENT_ID_IP_PLAYER_UPDATE},
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

#ifdef FEATURE_SECTION_FILTER_SUPPORT
{ENGAPISectionFilterRegisterHandler_Stub,EPGE_EVENT_ID_SECTION_FILTER_STATUS},
#endif

{ENGAPIDvbSimRegisterServiceListUpdateHandler_Stub,EPGE_EVENT_ID_SERVICE_LIST_UPDATE},
{ENGAPISystemRegisterStandbyHandler_Stub,EPGE_EVENT_ID_SYSTEM_STANDBY_MODE},
{ENGAPIOfsRegisterClient_Stub,EPGE_EVENT_ID_OBJECT_ACQUIRED_STATUS},

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
{ENGAPIURCMRegisterLiveTunerConflictHandler_Stub,EPGE_EVENT_ID_URCM_LIVE_TUNE_CONFLICT_ITEMS},
#endif

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
{ENGAPIPREINTOTTAPPRegisterResetHandler_Stub,EPGE_EVENT_ID_PREINTOTTAPP_RESET},
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

{ENGAPIContextRegisterClient_Stub,EPGE_EVENT_ID_CONTEXT_REGISTER_CLIENT_NOTIFY},
#ifdef DROID_DEBUG
{ENGAPIDroidQTestRegisterTestHandler_Stub,EPGE_EVENT_ID_START_DROID_QTEST},
#endif

{NULL,EPGE_EVENT_ID_MAX}
};

static SERVERLISTENER_CLBK_MAP* GetServerListenerClbkMap(EPGE_EVENT_ID id);

/********************** Functions definition *********************/

SYSTEM_STATUS SERVERLISTENER_RegisterCallback(uint32_t msg_id,
                                              uint8_t *pl,
                                              uint32_t pl_sz,
                                              IPCUtil_Message *msg)
{
    STATUS status           = ERROR;
    EPGE_EVENT_ID event     = EPGE_EVENT_ID_MAX;
    uint8_t reg             = FALSE;
    const uint8_t *arg      = pl;
    BOOLEAN is_valid_api    = FALSE;
    SERVERLISTENER_CLBK_MAP* server_listener_map = NULL;

    arg = IPCUtil_DeserializeUint32(arg, &event);
    arg = IPCUtil_DeserializeUint8(arg, &reg);

    EPGE_DBG(("Register_callback: event[%d] register[%d]",  event, reg));

    if (event < EPGE_EVENT_ID_MAX)
    {
        server_listener_map = GetServerListenerClbkMap(event);
        if(server_listener_map != NULL)
        {
            pl_sz = pl_sz - (IPCUtil_SizeofUint32() + IPCUtil_SizeofUint8());
            status = server_listener_map->stub_fn(reg, (uint8_t *)arg, pl_sz, msg);
            is_valid_api = TRUE;
        }
    }

    if (is_valid_api == FALSE)
    {
        APPENGRPC_FillReturnStatus(msg, status);
        EPGE_DBG(("Register_callback: callback fn exist not found for event"));
    }

    EPGE_DBG(("Register_callback: ret status[%d]", status));

    return SYSTEM_STATUS_OK;
}

static SERVERLISTENER_CLBK_MAP* GetServerListenerClbkMap(EPGE_EVENT_ID id)
{
    uint32_t i = 0;
    uint32_t arr_size = sizeof(f_appeng_server_clbk_map)/sizeof(SERVERLISTENER_CLBK_MAP);
    SERVERLISTENER_CLBK_MAP *ret = NULL;

    EPGE_DBG((" %s - %d", __func__, __LINE__));
    for(i=0; i < arr_size; i++)
    {
        if(f_appeng_server_clbk_map[i]._id == id)
        {
            ret = &(f_appeng_server_clbk_map[i]);
            EPGE_DBG((" %s - %d: Found the maping listner for id = %d at f_appeng_server_clbk_map[%d]", __func__, __LINE__, id, i));
            break;
        }
    }
    return ret;
}



