/******************************************************************************
*
*   Copyright (c) 2006       : NDS - News Digital Systems
*
*   P R O P R I E T A R Y       C O N F I D E N T I A L
*
*   The copyright of this document is vested in News Digital Systems Ltd.without
*   whose prior written permission its contents must not be published,adapted
*   or reproduced in any form or disclosed or issued to any third party.
*
********************************************************************************
*
*   Project Name        : AppEngine
*   Task/Module Name    : sdbmadapter
*   File Name           : sdbmadapter.c
*   Author              : Ravichandranr
*   Originated          :
*   Description         : This module is resposible for configuring the sdbm
*                         module and processing the SI table event notification
*                         from sdbm task
*
*************************************************************************************
*   Modification History
*   ---------------------
*   $Revision:               $$Author:                       $$Date:                 $
*************************************************************************************/
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "deviceman.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaci.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apidbm.h"
#include "apidld.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#include "dvbsim.h"
#include "parental.h"
#include "videoguard.h"
#include "istorage.h"
#include "streamstate.h"
#include "system.h"
#include "remotebook.h"
#include "onsim.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "sdbm.h"
#include "sdbmadapter.h"
#include "clientdef.h"
#include "caservicemapping.h"
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "recommendations.h"
#endif

#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
#include "tpsvcaquisition.h"
#endif


/* For Logging */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_SDBMADAPTER_DBG(params)
#else
    #define EPGE_SDBMADAPTER_DBG(params)
#endif

/** CLIENT NAME is used to register the appengine with SDBM to get the SI table
notification and also servicedb updates */
#define SDBM_CLIENT_NAME "APPENGINE"


static SDBM_CLIENT_HANDLE f_sdbm_client_handle;

/************* Internal function prototype ***************************/
/* It is used to register the callbacks with sdbm module*/
static STATUS RegisterCallback(void);
/* It is used to get the SI table notification and servicedb updates */
static STATUS ProcessSITableCallback(SDBM_CLIENT_HANDLE handle, ULONG event,
    void *payload);
static BOOLEAN IsClientHandleEqual(SDBM_CLIENT_HANDLE handle);

/************* Exposed Functions from this module ***************************/

STATUS SDBMAdapter_init(void)
{
    STATUS status = ERROR;
    status |= RegisterCallback();

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
    SDBM_API_RegisterServiceCAStatusCallback(CASERVICEMAPPING_GetServiceCAStatusMask);
#endif
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
    SDBM_API_RegisterOWRRCValidationcallback(OWR_IsRecommendationChannel);
#endif
    EPGE_SDBMADAPTER_DBG(("SDBMAdapter_init:status[%d]",status));
    return status;
}

STATUS SDBMAdapter_SetStorageConfigParams(void)
{
    STATUS status = ERROR;
    USHORT bouquet_id = 0;

    if (OK == VIDEOGUARD_GetBouquetID(&bouquet_id))
    {
        status = SDBM_API_SetConfigParams(SDBM_COMMIT_PARAMS_BOUQUET_ID,(void*)&bouquet_id);
    }
    EPGE_SDBMADAPTER_DBG(("SDBMAdapter_SetStorageConfigParams::status[%d] ", status));
    return status;
}

SDBM_CLIENT_HANDLE SDBMAdapter_GetHandle(void)
{
    return f_sdbm_client_handle;
}

/*************************** Internal static functions ************************/

/*Registering the Callback function with SDBM to get the event notifications*/
static STATUS RegisterCallback(void)
{
    STATUS status = ERROR;
    SDBM_CLIENT_PARAMS client_params = {{0}};

    client_params.callback = (SDBM_CALLBACKFUNC)ProcessSITableCallback ;
    APIStrCpy(client_params.name, (const UBYTE*) SDBM_CLIENT_NAME) ;

    status = SDBM_API_RegisterClient(&client_params, &f_sdbm_client_handle);
    EPGE_SDBMADAPTER_DBG(("RegisterCallback::status[%d] ", status));

    return status;
}

/** Processing the SI Table event and do selfposting to appengine**/
static STATUS ProcessSITableCallback(SDBM_CLIENT_HANDLE handle, ULONG event,
    void *payload)
{
    STATUS status = ERROR;
    PL_APP_NEW_BAT_SUB_TABLE bat_subtable_payload = {0};
    PL_APP_NEW_NIT_SUB_TABLE nit_subtable_payload = {0};
    PL_APP_NEW_SDT_SUB_TABLE sdt_subtable_payload = {{0}};
    PL_APP_NEW_EIT_SCH_SUB_TABLE eitsch_subtable_payload = {{0}, };
    PL_APP_NEW_EIT_REF_SUB_TABLE eitref_subtable_payload = {{0}};
    PL_APP_FAV_DB_UPDATE fav_db_payload = {0};
    PL_APP_ONS_DB_UPDATE ons_db_payload = {0};
    PL_APP_NEW_SVC_LIST_SUB_TABLE svc_list_payload = {{0}, };
    PL_ALL_SDT_COLLECTION_STATUS all_sdt_payload = {0};

    EPGE_SDBMADAPTER_DBG(("ProcessSITableCallback:event[%ld]",event));
    switch (event)
    {
        case EVENT_SDBM_NIT_UPDATED:
        {
            EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_NIT_UPDATED"));
            memcpy((UBYTE*)&nit_subtable_payload, payload,
                sizeof(PL_APP_NEW_NIT_SUB_TABLE));
            status = APISendSelfEvent(AP_EV_SDBM_NIT_UPDATED,
                &nit_subtable_payload, sizeof(PL_APP_NEW_NIT_SUB_TABLE));
            break;
        }

        case EVENT_SDBM_NIT_SUB_TABLE_SIGN_FAILED:
        {
            EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_NIT_SUB_TABLE_SIGN_FAILED"));
            memcpy((UBYTE*)&nit_subtable_payload, payload,
                sizeof(PL_APP_NEW_NIT_SUB_TABLE));
            status = APISendSelfEvent(AP_EV_SDBM_NIT_SUB_TABLE_SIGN_FAILED,
                &nit_subtable_payload, sizeof(PL_APP_NEW_NIT_SUB_TABLE));
            break;
        }

        case EVENT_SDBM_EITREF_UPDATED:
        {
            EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_EITREF_UPDATED"));
            memcpy((UBYTE*)&eitref_subtable_payload, payload,
                sizeof(PL_APP_NEW_EIT_REF_SUB_TABLE));
            status = APISendSelfEvent(AP_EV_SDBM_EITREF_UPDATED,
                &eitref_subtable_payload, sizeof(PL_APP_NEW_EIT_REF_SUB_TABLE));
            break;
        }

        case EVENT_SDBM_EITSCH_UPDATED:
        {
            EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_EITSCH_UPDATED"));
            memcpy((UBYTE*)&eitsch_subtable_payload,
                payload, sizeof(PL_APP_NEW_EIT_SCH_SUB_TABLE));
            status = APISendSelfEvent(AP_EV_SDBM_EITSCH_UPDATED,
                &eitsch_subtable_payload, sizeof(PL_APP_NEW_EIT_SCH_SUB_TABLE));
            break;
        }

        case EVENT_SDBM_BAT_UPDATE_AVAILABLE:
        {
            EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_BAT_UPDATE_AVAILABLE"));

            memcpy((UBYTE*)&bat_subtable_payload, payload,
                sizeof(PL_APP_NEW_BAT_SUB_TABLE));

            status = APISendSelfEvent(AP_EV_SDBM_BAT_UPDATE_AVAILABLE,
                &bat_subtable_payload, sizeof(PL_APP_NEW_BAT_SUB_TABLE));
            break;
        }

        case EVENT_SDBM_BAT_UPDATED:
        {
            EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_BAT_UPDATED"));
            memcpy((UBYTE*)&bat_subtable_payload, payload,
                sizeof(PL_APP_NEW_BAT_SUB_TABLE));
            status = APISendSelfEvent(AP_EV_SDBM_BAT_UPDATED,
                &bat_subtable_payload, sizeof(PL_APP_NEW_BAT_SUB_TABLE));
            break;
        }

        case EVENT_SDBM_SVC_LIST_STATUS:
        {
            EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_SVC_LIST_STATUS"));
            memcpy((UBYTE*)&svc_list_payload, payload,
                sizeof(PL_APP_NEW_SVC_LIST_SUB_TABLE));
            status = APISendSelfEvent(AP_EV_SDBM_SVC_LIST_STATUS,
                &svc_list_payload, sizeof(PL_APP_NEW_SVC_LIST_SUB_TABLE));
            break;
        }

        case EVENT_SDBM_SDT_UPDATE_AVAILABLE:
        {
            EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_SDT_UPDATE_AVAILABLE"));
            memcpy((UBYTE*)&sdt_subtable_payload, payload,
                sizeof(PL_APP_NEW_SDT_SUB_TABLE));
            status = APISendSelfEvent(AP_EV_SDBM_SDT_UPDATE_AVAILABLE,
                &sdt_subtable_payload, sizeof(PL_APP_NEW_SDT_SUB_TABLE));
            break;
        }

        case EVENT_SDBM_SDT_UPDATED:
        {
            EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_SDT_UPDATED"));
            memcpy((UBYTE*)&sdt_subtable_payload, payload,
                sizeof(PL_APP_NEW_SDT_SUB_TABLE));
            status = APISendSelfEvent(AP_EV_SDBM_SDT_UPDATED,
                &sdt_subtable_payload, sizeof(PL_APP_NEW_SDT_SUB_TABLE));
            break;
        }

        case EVENT_SDBM_FAV_UPDATED:
        {
            if (FALSE == IsClientHandleEqual(handle))
            {
                EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_FAV_UPDATED"));
                status = APISendSelfEvent(AP_EV_SDBM_FAV_UPDATED,
                    &fav_db_payload, sizeof(PL_APP_FAV_DB_UPDATE));
            }
            break;
        }

        case EVENT_SDBM_SKIP_CHANNEL_UPDATED:
        {
            if (FALSE == IsClientHandleEqual(handle))
            {
                EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_SKIP_CHANNEL_UPDATED"));
                status = APISendSelfEvent(AP_EV_SDBM_SKIP_CH_UPDATED,
                    &fav_db_payload, sizeof(PL_APP_SKIP_CH_UPDATE));
            }
            break;
        }

        case EVENT_SDBM_ONS_UPDATED:
        {
            if (FALSE == IsClientHandleEqual(handle))
            {
                EPGE_SDBMADAPTER_DBG(("AP_EV_SDBM_ONS_UPDATED posted"));
                status = APISendSelfEvent(AP_EV_SDBM_ONS_UPDATED,
                    &ons_db_payload, sizeof(PL_APP_ONS_DB_UPDATE));
            }
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
            else
            {
                 if (TPSVCACQ_IsAcqInProgress())
                {
                    EPGE_SDBMADAPTER_DBG(("AP_EV_SDBM_ONS_UPDATED "));
                    status = APISendSelfEvent(AP_EV_SDBM_ONS_UPDATED,
                        &ons_db_payload, sizeof(PL_APP_ONS_DB_UPDATE));
                }
            }
#endif
            break;
        }

        case EVENT_SDBM_ALL_SDT_COLLECTION_STATUS:
        {
            EPGE_SDBMADAPTER_DBG(("EVENT_SDBM_ALL_SDT_COLLECTION_STATUS"));
            memcpy((UBYTE*)&all_sdt_payload, payload,
                sizeof(PL_ALL_SDT_COLLECTION_STATUS));
            status = APISendSelfEvent(AP_EV_SDBM_ALL_SDT_COLLECTION_STATUS,
                &all_sdt_payload, sizeof(PL_ALL_SDT_COLLECTION_STATUS));
            break;
        }

        default:
        {
            EPGE_SDBMADAPTER_DBG(("Default::event[%ld]",event));
            break;
        }
    }
    EPGE_SDBMADAPTER_DBG(("ProcessSITableCallback::status[%d]",status));
    return status;
}

static BOOLEAN IsClientHandleEqual(SDBM_CLIENT_HANDLE handle)
{
    BOOLEAN is_equal = FALSE;

    if (f_sdbm_client_handle == handle)
    {
        is_equal = TRUE;
    }

    return is_equal;
}

