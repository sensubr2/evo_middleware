/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :
*  File Name           :  oipfpeer_oipfinstance.c
*  Author              :  Ravi Sarda
*
*  Description         :
*
******************************************************************************/


#include "type.h"

#include <ebl.h>

#ifdef SLIM_CONFIG_USE_HBBTV

#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apicagen.h"
#include "device.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"
#include "appbase.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apidld.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "transportstream.h"
#include "storage.h"
#include "dvbsim.h"
#include "stream.h"
#include "parental.h"
#include "videoguard.h"
#include "appevent.h"
#include "onsim.h"
#include "blocked.h"
#include "favourites.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "system.h"


#include <slim/slim.h>
#include <slim/hbbtv/oipfpeer.h>
#include <slim/hbbtv/oipf_externalevents.h>

#include "nfpeerhandler.h"
#include "netfrontdebug.h"

/*  ***************  */

slim_int Oipf_CreateOipfInstancePeer(TOIPFContext in_ctx, TOIPFInstanceID *inout_oipfInstanceId)
{
    slim_int err = SLIM_E_INVAL;
    STATUS status = ERROR;

    if (inout_oipfInstanceId != slim_nil)
    {
        switch(inout_oipfInstanceId->fType)
        {
        case OipfInstanceVideoBroadcast:
            status = VIDEOBROADCAST_CreateInstance(in_ctx, inout_oipfInstanceId);
            if (status == OK)
            {
                err = SLIM_E_OK;
            }
            break;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
            case OipfInstanceAVControl:
                status = AVCONTROL_CreateInstance(in_ctx, inout_oipfInstanceId);
                if (status == OK)
                {
                    err = SLIM_E_OK;
                }
                break;
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

        default:
            break;
        }
    }

    return err;
}

void Oipf_DiscardOipfInstancePeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance)
{
    if (in_instance != slim_nil)
    {
        switch(in_instance->fType)
        {
        case OipfInstanceVideoBroadcast:
            VIDEOBROADCAST_DiscardInstance(in_ctx, in_instance);
            break;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
            case OipfInstanceAVControl:
                AVCONTROL_DiscardInstance(in_ctx, in_instance);
                break;
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

        default:
            break;
        }
    }
}

#ifdef WIN32
TOIPFInstanceID *Oipf_GetOipfInstancePeer(TOIPFContext in_ctx, OipfInstanceType in_type)
{
    TOIPFInstanceID *result = slim_nil;

    switch(in_type)
    {
    case OipfInstanceVideoBroadcast:
        result = VIDEOBROADCAST_GetInstance(in_ctx);
        break;

    default:
        break;
    }

    return result;
}
#endif


void Oipf_DiscardOipfObjectByIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_objID)
{
    SLIM_DP(("Oipf_DiscardOipfObjectByIDPeer(0x%x, 0x%x, %s)", in_ctx, in_instance, in_objID));
}

#endif /*SLIM_CONFIG_USE_HBBTV*/

