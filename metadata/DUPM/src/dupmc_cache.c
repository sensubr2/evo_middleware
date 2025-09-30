/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DUPM(User Profile Manager)
*  File Name         : dupm_cache.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "systemlocator.h"
#include "http_api_async.h"
#include "memman.h"
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "netutils.h"
#include "dupm_api.h"
#include "dupm_task.h"
#include "dupm_int.h"
#include "dupmc_int.h"
#include "dupmc_cache.h"
/*for debugs*/
#include "coredbg.h"
#include "apixdbg.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/


/*These below four enum decalrations are used as index for reading from the following four cache structures.
  These should be maintained in the same order as how the info is stored in cache*/
typedef enum
{
    CACHE_PROP_PROV_INFO_INDEX,
    CACHE_PROP_INVALID_INDEX
}CACHE_PROP_INFO_INDEX;

typedef enum
{
    CACHE_UPM_SERVER_INFO_INDEX,
    CACHE_CMDC_SERVER_INFO_INDEX,
    CACHE_PPS_SERVER_INFO_INDEX,
    CACHE_TMS_SERVER_INFO_INDEX,
    CACHE_PRM_SERVER_INFO_INDEX,
    CACHE_CONNECTION_MANAGER_INFO_INDEX,
    CACHE_SERVER_INFO_MAX_INDEX
}CACHE_SERVER_INFO_INDEX;

typedef enum
{
    CACHE_CDVR_SUBSC_INFO_INDEX,
    CACHE_TBR_SUBSC_INFO_INDEX,
    CACHE_RESTART_SUBSC_INFO_INDEX,
    CACHE_SUBSC_INFO_MAX_INDEX
}CACHE_SUBSCRIPTION_INFO_INDEX;

typedef enum
{
    CACHE_SERVER_PROV_INFO_INDEX,
    CACHE_HH_ID_INFO_INDEX,
    CACHE_VOD_CATALOGUE_ID_INFO_INDEX,
    CACHE_CMDC_REGION_ID_INFO_INDEX,
    CACHE_ENABLED_SERVICES_PROV_INFO_INDEX,
    CACHE_DISK_QUOTA_PROV_INFO_INDEX,
    CACHE_TUNER_QUOTA_PROV_INFO_INDEX,
    CACHE_PROV_INFO_MAX_INDEX
}CACHE_PROV_INFO_INDEX;

static DUPM_API_SERVER_INFO cache_server_info[] =
{
    {DUPM_API_SERVER_TYPE_UPM,{{"",0,0}}},
    {DUPM_API_SERVER_TYPE_CMDC,{{"",0,0}}},
    {DUPM_API_SERVER_TYPE_PPS,{{"",0,0}}},
    {DUPM_API_SERVER_TYPE_TMS,{{"",0,0}}},
    {DUPM_API_SERVER_TYPE_PRM,{{"",0,0}}},
    {DUPM_API_SERVER_TYPE_CONNECTION_MANAGER,{{"",0,0}}}
};

static DUPM_API_ENABLED_SERVICE cache_enabled_services[] =
{
    {DUPM_API_SUBSCRIPTION_TYPE_CDVR,false,""},
    {DUPM_API_SUBSCRIPTION_TYPE_TBR,false,""},
    {DUPM_API_SUBSCRIPTION_TYPE_RESTART,false,""}
};

static DUPM_API_PROVISION_INFO cache_prov_info[] =
{
    {DUPM_API_PROVISION_INFO_TYPE_SERVER,{.server_info.no_of_prov_servers = (UBYTE)CACHE_SERVER_INFO_MAX_INDEX,.server_info.server_info = cache_server_info}},
    {DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID,{.household_id = ""}},
    {DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID,{.vod_catalogue_id = ""}},
    {DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID,{.cmdc_region_id = ""}},
    {DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES,{.enabled_services_info.num_of_enabled_services = (UBYTE)CACHE_SUBSC_INFO_MAX_INDEX, \
                                                    .enabled_services_info.enabled_services = cache_enabled_services}},
    {DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA,{.disk_quota = 0}},
    {DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA,{.tuner_quota = 0}},
};

static DUPM_API_PROVISION_INFO_LIST prov_info_list = {sizeof(cache_prov_info)/sizeof(DUPM_API_PROVISION_INFO),cache_prov_info};

static DUPM_API_PROPERTY_INFO cache_prop_info[] =
{
    {DUPM_API_PROPERTY_PROVISIONING_INFO,DUPM_API_PROPERTY_STATUS_AWAITING_RESPONSE,{.provisioning_info_list = &prov_info_list}},
};
static uint32_t num_cache_properties = sizeof(cache_prop_info)/sizeof(DUPM_API_PROPERTY_INFO);

static DUPM_API_HANDLE cache_request_handle;
static SYSTEMUTIL_THR_Mutex_t dupmc_cache_mutex;
static BOOLEAN cache_info_stale = TRUE;

/*The stale status defined below is for every individual property. It's used as bit mask as explained below
  Maintain the below bit mask pattern and add any new property which needs to be cached to this list*/
#define PROVISIONING_INFO_STALE_MASK      0x0001      /*bit 0*/

static ULONG prop_cache_info_stale_status = 0;

#define IS_VALID_PROPERTY_RESPONSE(status) (((status == DUPM_API_STATUS_OK) || (status == DUPM_API_STATUS_PARTIAL)) ? TRUE : FALSE)

/* Local Functions */
static BOOLEAN IsPropInfoStale(DUPM_API_PROPERTY prop);
static void ResetSyncPropertyCache(void);
static BOOLEAN IsSyncPropertyAvailable(DUPM_API_PROPERTY prop_type);

SYSTEM_STATUS DUPMCacheMutexInit(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMUTIL_THR_MutexInit(&dupmc_cache_mutex,NULL,NULL);

    return status;
}

SYSTEM_STATUS DUPMCacheMutexDestroy(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMUTIL_THR_MutexDestroy(&dupmc_cache_mutex);

    return status;
}

SYSTEM_STATUS DUPMCCacheLock(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMUTIL_THR_MutexLock(&dupmc_cache_mutex);

    return status;
}

SYSTEM_STATUS DUPMCCacheUnLock(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMUTIL_THR_MutexUnlock(&dupmc_cache_mutex);

    return status;
}


static void ResetSyncPropertyCache(void)
{
    UBYTE loop_idx;
    UBYTE prov_info_loop;
    UBYTE idx;
    UBYTE no_of_sync_properties;

    no_of_sync_properties = (sizeof(cache_prop_info)/sizeof(DUPM_API_PROPERTY_INFO));

    for(loop_idx = 0; loop_idx < no_of_sync_properties; loop_idx++)
    {
        cache_prop_info[loop_idx].prop_status = DUPM_API_PROPERTY_STATUS_AWAITING_RESPONSE;

        switch(cache_prop_info[loop_idx].type)
        {
            case DUPM_API_PROPERTY_PROVISIONING_INFO:
            {
                for (prov_info_loop = 0; prov_info_loop < cache_prop_info[loop_idx].property_data.provisioning_info_list->num_of_prov_info; prov_info_loop++)
                {
                    switch(cache_prop_info[loop_idx].property_data.provisioning_info_list->prov_info[prov_info_loop].provision_info_type)
                    {
                        case DUPM_API_PROVISION_INFO_TYPE_SERVER:
                            for(idx = 0;idx < CACHE_SERVER_INFO_MAX_INDEX; idx++)
                            {
                                strcpy((char *)cache_server_info[idx].info.server_config.server_uri, "");
                                cache_server_info[idx].info.server_config.retries = 0;
                                cache_server_info[idx].info.server_config.timeout = 0;
                            }
                            break;
                        case DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES:
                            for(idx = 0;idx < CACHE_SUBSC_INFO_MAX_INDEX; idx++)
                            {
                                cache_enabled_services[idx].subscription_status = false;
                                strcpy((char *)cache_enabled_services[idx].reserved, "");
                            }
                            break;
                        case DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID:
                            strcpy((char *)cache_prov_info[CACHE_HH_ID_INFO_INDEX].info.household_id, "");
                            break;
                        case DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID:
                            strcpy((char *)cache_prov_info[CACHE_VOD_CATALOGUE_ID_INFO_INDEX].info.household_id, "");
                            break;
                        case DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID:
                            strcpy((char *)cache_prov_info[CACHE_CMDC_REGION_ID_INFO_INDEX].info.cmdc_region_id, "");
                            break;
                        case DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA:
                            cache_prov_info[CACHE_DISK_QUOTA_PROV_INFO_INDEX].info.disk_quota = 0;
                            break;
                        case DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA:
                            cache_prov_info[CACHE_TUNER_QUOTA_PROV_INFO_INDEX].info.tuner_quota = 0;
                            break;
                        default:
                            break;
                    }
                }
                break;
            }
            default:
                break;
        }
    }
}


void NotifyProvPropResponseFromCache(DUPM_API_PropertyListenerCb specific_listener)
{
    UBYTE loop_idx;
    UBYTE update_server_info_idx = 0;
    DUPM_API_PROVISION_INFO_TYPE prov_info_type;
    DUPM_API_PROVISION_INFO      prov_info[CACHE_PROV_INFO_MAX_INDEX];
    DUPM_API_SERVER_INFO         server_info[CACHE_SERVER_INFO_MAX_INDEX];
    DUPM_API_PROVISION_INFO_LIST provision_info_list = {0};
    DUPM_API_PROPERTY_INFO       res_prop_info;
    BOOLEAN prop_info_stale = FALSE;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifyProvPropResponseFromCache","Entry"));

    provision_info_list.num_of_prov_info = 0;
    provision_info_list.prov_info        = prov_info;

    res_prop_info.type = cache_prop_info[CACHE_PROP_PROV_INFO_INDEX].type;
    res_prop_info.prop_status = cache_prop_info[CACHE_PROP_PROV_INFO_INDEX].prop_status;
    res_prop_info.property_data.provisioning_info_list = NULL;

    /*Proceed to fetch property details only if prop info is not stale in cache*/
    prop_info_stale = IsPropInfoStale(DUPM_API_PROPERTY_PROVISIONING_INFO);
    if(prop_info_stale == FALSE)
    {
        res_prop_info.property_data.provisioning_info_list = &provision_info_list;
        for(prov_info_type = DUPM_API_PROVISION_INFO_TYPE_SERVER; prov_info_type < DUPM_API_PROVISION_INFO_TYPE_LAST_VALUE; prov_info_type++)
        {
            switch(prov_info_type)
            {
                case DUPM_API_PROVISION_INFO_TYPE_SERVER:
                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.server_info.server_info = server_info;
                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.server_info.no_of_prov_servers = 0;
                    for(loop_idx = 0;loop_idx < CACHE_SERVER_INFO_MAX_INDEX; loop_idx++)
                    {
                        /*Validate the cache whether it has default server address */
                        if(strcmp((char*)cache_server_info[loop_idx].info.server_config.server_uri, ""))
                        {
                            /*Consider the server info for update*/
                            memcpy(&(provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.server_info.server_info[update_server_info_idx]),
                                   &(cache_server_info[loop_idx]),sizeof(DUPM_API_SERVER_INFO));
                            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifySyncPropertyResponseFromCache","server_idx [%d] server_uri [%s]",loop_idx,
                                                                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.server_info. \
                                                                    server_info[update_server_info_idx].info.server_config.server_uri));
                            provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.server_info.no_of_prov_servers++;
                            update_server_info_idx++;
                        }
                    }

                    if(update_server_info_idx > 0)
                    {
                        provision_info_list.prov_info[provision_info_list.num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_SERVER;
                        provision_info_list.num_of_prov_info++;
                    }
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES:
                    /*Pass the cache pointer directly to the clients as they are supposed to just copy this info to their local structure
                      and return. Also as they is no way to check if the info for the prov info type is valid or not, notify whatever is
                      there in cache*/
                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.enabled_services_info =
                                                               cache_prov_info[CACHE_ENABLED_SERVICES_PROV_INFO_INDEX].info.enabled_services_info;
                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES;
                    provision_info_list.num_of_prov_info++;
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID:
                    /*Validate the cache whether it has default house hold ID */
                    if(strcmp((char *)cache_prov_info[CACHE_HH_ID_INFO_INDEX].info.household_id, ""))
                    {
                        /*Consider the household id for update*/
                        strcpy((char *)provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.household_id,
                               (char *)cache_prov_info[CACHE_HH_ID_INFO_INDEX].info.household_id);
                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifySyncPropertyResponseFromCache","House Hold Id [%s]",
                                                            provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.household_id));
                        provision_info_list.prov_info[provision_info_list.num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID;
                        provision_info_list.num_of_prov_info++;
                    }
                    break;

                case DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID:
                    /*Validate the cache whether it has default Vod Catalogue ID */
                    if(strcmp((char *)cache_prov_info[CACHE_VOD_CATALOGUE_ID_INFO_INDEX].info.vod_catalogue_id, ""))
                    {
                        /*Consider the vod catalogue id for update*/
                        strcpy((char *)provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.vod_catalogue_id,
                               (char *)cache_prov_info[CACHE_VOD_CATALOGUE_ID_INFO_INDEX].info.vod_catalogue_id);
                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifySyncPropertyResponseFromCache","VOD Catalogue Id [%s]",
                                                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.vod_catalogue_id));
                        provision_info_list.prov_info[provision_info_list.num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID;
                        provision_info_list.num_of_prov_info++;
                    }
                    break;

                case DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID:
                    if (strcmp((char *)cache_prov_info[CACHE_CMDC_REGION_ID_INFO_INDEX].info.cmdc_region_id, ""))
                    {
                        /*Consider the CMDC Region ID for update*/
                        strcpy((char *)provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.cmdc_region_id,
                               (char *)cache_prov_info[CACHE_CMDC_REGION_ID_INFO_INDEX].info.cmdc_region_id);
                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifySyncPropertyResponseFromCache","CMDC Region Id [%s]",
                                                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.cmdc_region_id));
                        provision_info_list.prov_info[provision_info_list.num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID;
                        provision_info_list.num_of_prov_info++;
                    }
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA:
                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.disk_quota =
                                                               cache_prov_info[CACHE_DISK_QUOTA_PROV_INFO_INDEX].info.disk_quota;
                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA;
                    provision_info_list.num_of_prov_info++;
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA:
                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].info.tuner_quota =
                                                               cache_prov_info[CACHE_TUNER_QUOTA_PROV_INFO_INDEX].info.tuner_quota;
                    provision_info_list.prov_info[provision_info_list.num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA;
                    provision_info_list.num_of_prov_info++;
                    break;
                default:
                    break;
            }
        }
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifyProvPropResponseFromCache","Cache info is stale. Returning service is unavailable"));
    }

    NotifyPropertyInfoChange(&res_prop_info,specific_listener);
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifyProvPropResponseFromCache","Exit"));
}

void NotifySyncPropertyResponseFromCache(void)
{
    UBYTE loop_idx;
    UBYTE no_of_sync_properties;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifySyncPropertyResponseFromCache","Entry"));

    no_of_sync_properties = (sizeof(cache_prop_info)/sizeof(DUPM_API_PROPERTY_INFO));

    for(loop_idx = 0; loop_idx < no_of_sync_properties; loop_idx++)
    {
        switch(cache_prop_info[loop_idx].type)
        {
            case DUPM_API_PROPERTY_PROVISIONING_INFO:
                /*Passing NULL as listener would notify all the registered listeners*/
                NotifyProvPropResponseFromCache(NULL);
                break;
            default:
                break;
        }
    }
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifySyncPropertyResponseFromCache","Exit"));
}

static BOOLEAN IsSyncPropertyAvailable(DUPM_API_PROPERTY prop_type)
{
    BOOLEAN  prop_status     = TRUE;

    /* Validate cache and specified Property status  */
    if( (cache_info_stale == TRUE) || (IsPropInfoStale(prop_type)) )
    {
        prop_status = FALSE;
    }
    return (prop_status);
}

static BOOLEAN SubscStatusInfoChanged(DUPM_API_ENABLED_SERVICES_INFO *enabled_services_info,DUPM_API_ENABLED_SERVICES_INFO *updated_prop_resp,BOOLEAN *prop_info_changed)
{
    UBYTE subsc_info_idx = 0;
    UBYTE update_subsc_info_idx = 0;

    for(subsc_info_idx = 0;subsc_info_idx < enabled_services_info->num_of_enabled_services;subsc_info_idx++)
    {
        /*Compare the respone and the cache and update the cache only if the cache data is stale*/
        if(memcmp(&cache_enabled_services[subsc_info_idx],&(enabled_services_info->enabled_services[subsc_info_idx]),
                        sizeof(DUPM_API_ENABLED_SERVICE)))
        {
            *prop_info_changed = TRUE;
            memcpy(&cache_enabled_services[subsc_info_idx],&(enabled_services_info->enabled_services[subsc_info_idx]),
                        sizeof(DUPM_API_ENABLED_SERVICE));

            /*Consider the subscription status info for update*/
            update_subsc_info_idx = updated_prop_resp->num_of_enabled_services;
            memcpy(&(updated_prop_resp->enabled_services[update_subsc_info_idx]),&(cache_enabled_services[subsc_info_idx]),sizeof(DUPM_API_ENABLED_SERVICE));

            updated_prop_resp->num_of_enabled_services++;
        }
    }
}

static BOOLEAN ProvInfoChanged(DUPM_API_PROPERTY_INFO *property_response,DUPM_API_PROPERTY_INFO *updated_prop_resp)
{
    BOOLEAN prop_info_changed = FALSE;
    UBYTE prov_info_idx = 0;
    UBYTE server_info_idx = 0;
    DUPM_API_PROVISION_INFO_LIST *provision_info_list = NULL;
    DUPM_API_PROVISION_INFO_LIST *update_prov_info_list = updated_prop_resp->property_data.provisioning_info_list;
    UBYTE update_server_info_idx = 0;

    if(cache_prop_info[CACHE_PROP_PROV_INFO_INDEX].prop_status != property_response->prop_status)
    {
        prop_info_changed = TRUE;
        cache_prop_info[CACHE_PROP_PROV_INFO_INDEX].prop_status = property_response->prop_status;
    }

    if(property_response->prop_status == DUPM_API_PROPERTY_STATUS_OK)
    {
        provision_info_list = property_response->property_data.provisioning_info_list;
        for(prov_info_idx = 0;prov_info_idx < provision_info_list->num_of_prov_info;prov_info_idx++)
        {
            switch(provision_info_list->prov_info[prov_info_idx].provision_info_type)
            {
                case DUPM_API_PROVISION_INFO_TYPE_SERVER:
                    for(server_info_idx = 0;server_info_idx < provision_info_list->prov_info[prov_info_idx].info.server_info.no_of_prov_servers;server_info_idx++)
                    {
                        /*Compare the respone and the cache and update the cache only if the cache data is stale*/
                        if(memcmp(&(cache_server_info[server_info_idx]),&(provision_info_list->prov_info[prov_info_idx].info.server_info.server_info[server_info_idx]),
                                                                                        sizeof(DUPM_API_SERVER_INFO)))
                        {
                            prop_info_changed = TRUE;
                            memcpy(&(cache_server_info[server_info_idx]),&(provision_info_list->prov_info[prov_info_idx].info.server_info.server_info[server_info_idx]),
                                                                                         sizeof(DUPM_API_SERVER_INFO));
                            /*Consider the server info for update*/
                            update_server_info_idx = update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.server_info.no_of_prov_servers;
                            memcpy(&(update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.server_info.server_info[update_server_info_idx]),
                                   &(cache_server_info[server_info_idx]),sizeof(DUPM_API_SERVER_INFO));
                            update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.server_info.no_of_prov_servers++;
                        }
                    }

                    if(update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.server_info.no_of_prov_servers > 0)
                    {
                        update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_SERVER;
                        update_prov_info_list->num_of_prov_info++;
                    }
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES:
                    {
                         SubscStatusInfoChanged(&(provision_info_list->prov_info[prov_info_idx].info.enabled_services_info),
                                                                   &(update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.enabled_services_info),&prop_info_changed);

                        if(update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.enabled_services_info.num_of_enabled_services > 0)
                        {
                            update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES;
                            update_prov_info_list->num_of_prov_info++;
                        }
                    }
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID:
                    if(strcmp((char *)cache_prov_info[CACHE_HH_ID_INFO_INDEX].info.household_id,(char *)provision_info_list->prov_info[prov_info_idx].info.household_id))
                    {
                        prop_info_changed = TRUE;
                        strcpy((char *)cache_prov_info[CACHE_HH_ID_INFO_INDEX].info.household_id,(char *)provision_info_list->prov_info[prov_info_idx].info.household_id);

                        /*Consider the household id for update*/
                        strcpy((char *)update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.household_id,
                               (char *)cache_prov_info[CACHE_HH_ID_INFO_INDEX].info.household_id);

                        update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID;
                        update_prov_info_list->num_of_prov_info++;
                    }
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID:
                    if(strcmp((char *)cache_prov_info[CACHE_VOD_CATALOGUE_ID_INFO_INDEX].info.vod_catalogue_id,(char *)provision_info_list->prov_info[prov_info_idx].info.vod_catalogue_id))
                    {
                        prop_info_changed = TRUE;
                        strcpy((char *)cache_prov_info[CACHE_VOD_CATALOGUE_ID_INFO_INDEX].info.vod_catalogue_id,(char *)provision_info_list->prov_info[prov_info_idx].info.vod_catalogue_id);
                        /*Consider the vod catalogue id for update*/
                        strcpy((char *)update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.vod_catalogue_id,
                               (char *)cache_prov_info[CACHE_VOD_CATALOGUE_ID_INFO_INDEX].info.vod_catalogue_id);
                        update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID;
                        update_prov_info_list->num_of_prov_info++;
                    }
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID:
                    if (strcmp((char *)cache_prov_info[CACHE_CMDC_REGION_ID_INFO_INDEX].info.cmdc_region_id,(char *)provision_info_list->prov_info[prov_info_idx].info.cmdc_region_id))
                    {
                        prop_info_changed = TRUE;
                        strcpy((char *)cache_prov_info[CACHE_CMDC_REGION_ID_INFO_INDEX].info.cmdc_region_id,(char *)provision_info_list->prov_info[prov_info_idx].info.cmdc_region_id);
                        /*Consider the CMDC Region ID for update*/
                        strcpy((char *)update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.cmdc_region_id,
                               (char *)cache_prov_info[CACHE_CMDC_REGION_ID_INFO_INDEX].info.cmdc_region_id);
                        update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID;
                        update_prov_info_list->num_of_prov_info++;
                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProvInfoChanged",
                                  "New CMDC Region ID is [%s]", cache_prov_info[CACHE_CMDC_REGION_ID_INFO_INDEX].info.cmdc_region_id ));
                    }
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA:
                    if(cache_prov_info[CACHE_DISK_QUOTA_PROV_INFO_INDEX].info.disk_quota != provision_info_list->prov_info[prov_info_idx].info.disk_quota)
                    {
                        prop_info_changed = TRUE;
                        cache_prov_info[CACHE_DISK_QUOTA_PROV_INFO_INDEX].info.disk_quota = provision_info_list->prov_info[prov_info_idx].info.disk_quota;

                        /*Consider the disk quota change for update*/
                        update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.disk_quota =
                                                                        cache_prov_info[CACHE_DISK_QUOTA_PROV_INFO_INDEX].info.disk_quota;

                        update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA;
                        update_prov_info_list->num_of_prov_info++;
                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProvInfoChanged",
                                  "New Disk Quota limit is [%u]", cache_prov_info[CACHE_DISK_QUOTA_PROV_INFO_INDEX].info.disk_quota));
                    }
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA:
                    if(cache_prov_info[CACHE_TUNER_QUOTA_PROV_INFO_INDEX].info.tuner_quota != provision_info_list->prov_info[prov_info_idx].info.tuner_quota)
                    {
                        prop_info_changed = TRUE;
                        cache_prov_info[CACHE_TUNER_QUOTA_PROV_INFO_INDEX].info.tuner_quota = provision_info_list->prov_info[prov_info_idx].info.tuner_quota;

                        /*Consider the disk quota change for update*/
                        update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].info.tuner_quota =
                                                                        cache_prov_info[CACHE_TUNER_QUOTA_PROV_INFO_INDEX].info.tuner_quota;

                        update_prov_info_list->prov_info[update_prov_info_list->num_of_prov_info].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA;
                        update_prov_info_list->num_of_prov_info++;
                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProvInfoChanged",
                                  "New Tuner Quota limit is [%u]", cache_prov_info[CACHE_TUNER_QUOTA_PROV_INFO_INDEX].info.tuner_quota));
                    }
                    break;
                default:
                    break;
            }
        }
        prop_cache_info_stale_status &= ~PROVISIONING_INFO_STALE_MASK;
    }
    else
    {
        prop_cache_info_stale_status |= PROVISIONING_INFO_STALE_MASK;
    }

    return prop_info_changed;
}

void UpdateCachePropertyInfo(DUPM_API_RESPONSE_EVENT *response)
{
    SYSTEM_STATUS status;
    uint32_t prop_idx = 0;
    BOOLEAN notify_prop_info_change = FALSE;
    static DUPM_API_SERVER_INFO server_info[CACHE_SERVER_INFO_MAX_INDEX];
    static DUPM_API_PROVISION_INFO prov_info[CACHE_PROV_INFO_MAX_INDEX];
    DUPM_API_ENABLED_SERVICE enabled_services[CACHE_SUBSC_INFO_MAX_INDEX];
    DUPM_API_PROVISION_INFO_LIST provision_info_list = {0};
    DUPM_API_PROPERTY_INFO updated_prop_info;

    status = DUPMCCacheLock();
    if(SYSTEM_STATUS_IS_OK(status))
    {
        if(response != NULL)
        {
            for(;prop_idx < response->num_property;prop_idx++,notify_prop_info_change = FALSE)
            {
                switch(response->property_response[prop_idx].type)
                {
                    case DUPM_API_PROPERTY_PROVISIONING_INFO:
                        /*Assign storage for server info*/
                        prov_info[CACHE_SERVER_PROV_INFO_INDEX].info.server_info.server_info = server_info;
                        prov_info[CACHE_SERVER_PROV_INFO_INDEX].info.server_info.no_of_prov_servers = 0;

                        /*Assign storage for enabled services*/
                        prov_info[CACHE_ENABLED_SERVICES_PROV_INFO_INDEX].info.enabled_services_info.enabled_services = enabled_services;
                        prov_info[CACHE_ENABLED_SERVICES_PROV_INFO_INDEX].info.enabled_services_info.num_of_enabled_services = 0;

                        provision_info_list.num_of_prov_info = 0;
                        provision_info_list.prov_info = prov_info;

                        updated_prop_info.type = DUPM_API_PROPERTY_PROVISIONING_INFO;
                        updated_prop_info.prop_status = response->property_response[prop_idx].prop_status;
                        updated_prop_info.property_data.provisioning_info_list = &provision_info_list;

                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UpdateCachePropertyInfo",
                                  "Response received for DUPM_API_PROPERTY_PROVISIONING_INFO status [%d]", response->status ));
                        if(IS_VALID_PROPERTY_RESPONSE(response->status))
                        {
                            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UpdateCachePropertyInfo",
                                      "Update Prov Info into Cache"));
                            notify_prop_info_change = ProvInfoChanged(&(response->property_response[prop_idx]),&updated_prop_info);
                        }
                        else
                        {
                            /* Error from the server, notify client */
                            notify_prop_info_change = TRUE;
                        }
                        break;
                    default:
                        break;
                }

                if(notify_prop_info_change == TRUE)
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UpdateCachePropertyInfo","Data is changed in the server. Notify clients"));
                    NotifyPropertyInfoChange(&updated_prop_info,NULL);
                }
            }

            if(IS_VALID_PROPERTY_RESPONSE(response->status))
            {
                cache_info_stale = FALSE;
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UpdateCachePropertyInfo", "Cache is valid"));
            }
            else
            {
                if(FALSE == cache_info_stale)
                {
                    ResetSyncPropertyCache();
                    cache_info_stale = TRUE;
                }
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UpdateCachePropertyInfo", "Cache is invalid"));
            }
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UpdateCachePropertyInfo","Cache is stale now"));
            if(FALSE == cache_info_stale)
            {
                ResetSyncPropertyCache();
                cache_info_stale = TRUE;
                NotifySyncPropertyResponseFromCache();
            }
        }
        DUPMCCacheUnLock();
    }
}

static void CopyServerProvInfoFromCache(DUPM_API_SERVER_PROV_INFO *server_info)
{
    UBYTE prov_server_idx = 0;
    CACHE_SERVER_INFO_INDEX server_info_idx = CACHE_SERVER_INFO_MAX_INDEX;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Number of servers info required from cache:%d",
                                                            server_info->no_of_prov_servers));
    for(;prov_server_idx < server_info->no_of_prov_servers ;prov_server_idx++)
    {
        switch(server_info->server_info[prov_server_idx].server_type)
        {
            case DUPM_API_SERVER_TYPE_UPM:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching UPM server info"));
                server_info_idx = CACHE_UPM_SERVER_INFO_INDEX;
                break;
            case DUPM_API_SERVER_TYPE_CMDC:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching CMDC server info"));
                server_info_idx = CACHE_CMDC_SERVER_INFO_INDEX;
                break;
            case DUPM_API_SERVER_TYPE_PPS:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching PPS server info"));
                server_info_idx = CACHE_PPS_SERVER_INFO_INDEX;
                break;
            case DUPM_API_SERVER_TYPE_PRM:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching PRM server info"));
                server_info_idx = CACHE_PRM_SERVER_INFO_INDEX;
                break;
            case DUPM_API_SERVER_TYPE_TMS:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching TMS server info"));
                server_info_idx = CACHE_TMS_SERVER_INFO_INDEX;
                break;
            case DUPM_API_SERVER_TYPE_CONNECTION_MANAGER:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching CONNECTION MANAGER server info"));
                server_info_idx = CACHE_CONNECTION_MANAGER_INFO_INDEX;
                break;
            default:
                server_info_idx = CACHE_SERVER_INFO_MAX_INDEX;
                break;
        }

        if(server_info_idx != CACHE_SERVER_INFO_MAX_INDEX)
        {
            memcpy(&(server_info->server_info[prov_server_idx].info.server_config),
                   &(cache_server_info[server_info_idx].info.server_config),
                   sizeof(DUPM_API_SERVER_CONFIG));
        }
    }
}

static void CopySubscriptionInfoFromCache(DUPM_API_ENABLED_SERVICES_INFO *enabled_services_info)
{
    UBYTE enabled_svc_idx = 0;
    CACHE_SUBSCRIPTION_INFO_INDEX subsc_info_idx;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Number of enabled services status required from cache: %d",
                                                            enabled_services_info->num_of_enabled_services));

    for(;enabled_svc_idx < enabled_services_info->num_of_enabled_services;enabled_svc_idx++)
    {
        switch(enabled_services_info->enabled_services[enabled_svc_idx].subscription_type)
        {
            case DUPM_API_SUBSCRIPTION_TYPE_CDVR:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching NPVR status from cache"));
                subsc_info_idx = CACHE_CDVR_SUBSC_INFO_INDEX;
                break;
            case DUPM_API_SUBSCRIPTION_TYPE_TBR:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching TBR status from cache"));
                subsc_info_idx = CACHE_TBR_SUBSC_INFO_INDEX;
                break;
            case DUPM_API_SUBSCRIPTION_TYPE_RESTART:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching RESTART status from cache"));
                subsc_info_idx = CACHE_RESTART_SUBSC_INFO_INDEX;
                break;
            default:
                subsc_info_idx = CACHE_SUBSC_INFO_MAX_INDEX;
                break;
        }

        if(subsc_info_idx != CACHE_SUBSC_INFO_MAX_INDEX)
        {
            memcpy(&(enabled_services_info->enabled_services[enabled_svc_idx]),&cache_enabled_services[subsc_info_idx],sizeof(DUPM_API_ENABLED_SERVICE));
        }
    }
}

static void CopyProvisionInfoFromCache(DUPM_API_PROPERTY_INFO *property_info)
{
    UBYTE prov_info_idx = 0;

    property_info->prop_status = cache_prop_info[CACHE_PROP_PROV_INFO_INDEX].prop_status;
    if(property_info->prop_status == DUPM_API_PROPERTY_STATUS_OK)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Number of provision info required from cache: %d",
                                                                property_info->property_data.provisioning_info_list->num_of_prov_info));
        for(;prov_info_idx < property_info->property_data.provisioning_info_list->num_of_prov_info;prov_info_idx++)
        {
            switch(property_info->property_data.provisioning_info_list->prov_info[prov_info_idx].provision_info_type)
            {
                case DUPM_API_PROVISION_INFO_TYPE_SERVER:
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching server provisioning info from cache"));
                    CopyServerProvInfoFromCache(&(property_info->property_data.provisioning_info_list->prov_info[prov_info_idx].info.server_info));
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID:
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching household ID from cache"));
                    /*Copy the Household Id from the cache*/
                    strcpy((char *)property_info->property_data.provisioning_info_list->prov_info[prov_info_idx].info.household_id,
                           (char *)cache_prov_info[CACHE_HH_ID_INFO_INDEX].info.household_id);
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID:
                     DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching vod catalogue ID from cache"));
                     /*Copy vod catalogue Id from the cache*/
                     strcpy((char *)property_info->property_data.provisioning_info_list->prov_info[prov_info_idx].info.vod_catalogue_id,
                            (char *)cache_prov_info[CACHE_VOD_CATALOGUE_ID_INFO_INDEX].info.vod_catalogue_id);
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID:
                     DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching CMDC Region ID from cache"));
                     /*Copy CMDC Region Id from the cache*/
                     strcpy((char *)property_info->property_data.provisioning_info_list->prov_info[prov_info_idx].info.cmdc_region_id,
                            (char *)cache_prov_info[CACHE_CMDC_REGION_ID_INFO_INDEX].info.cmdc_region_id);
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES:
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching enabled services info from cache"));
                    CopySubscriptionInfoFromCache(&(property_info->property_data.provisioning_info_list->prov_info[prov_info_idx].info.enabled_services_info));
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA:
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching disk quota from cache"));
                    property_info->property_data.provisioning_info_list->prov_info[prov_info_idx].info.disk_quota =
                        cache_prov_info[CACHE_DISK_QUOTA_PROV_INFO_INDEX].info.disk_quota;
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA:
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching tuner quota from cache"));
                    property_info->property_data.provisioning_info_list->prov_info[prov_info_idx].info.tuner_quota =
                        cache_prov_info[CACHE_TUNER_QUOTA_PROV_INFO_INDEX].info.tuner_quota;
                    break;
                default:
                    break;
            }
        }
    }
}

static void CacheResponseListenerCb(DUPM_API_RESPONSE_EVENT *response)
{
    DUPMC_TIMER_TYPE timer_type = DUPMC_TIMER_TYPE_NONE;
    if( (response->request_handle == cache_request_handle) && (response->num_property == num_cache_properties) )
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CacheResponseListenerCb","Valid Response received in cache"));
        UpdateCachePropertyInfo(response);
        /* Sync Property Request has been processed */
        cache_request_handle = 0;

        timer_type = GetRetryTimerType();
        if(timer_type != DUPMC_TIMER_TYPE_NONE)
        {
            TriggerPropertyPollInfoTimer(timer_type);
        }
    }
}

SYSTEM_STATUS InitiateDefaultPropertyRequest()
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    STATUS status = NOT_OK;

    DUPM_API_PROPERTY_REQUEST cache_prop_request = {DUPM_API_OPERATION_TYPE_GET,DUPM_API_OPERATION_FLAG_UNDEF,cache_prop_info,num_cache_properties};

    /*Check the network status. If the network status is 'Not connected' then the request should not
      be done*/
    status = IsNetworkConnected();
    if(status != OK)
    {
        /*Network connection problem. Returning here*/
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InitiateDefaultPropertyRequest","Network not connected"));
    }

#ifdef ENABLE_DUPMC
    if((DUPM_GetSecurityMode() != HTTP_API_SECURITY_MODE_CLEAR_SCHEME) && (FALSE == IsSACEstablished()))
    {
        status = NOT_OK;
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InitiateDefaultPropertyRequest","SAC not established"));
    }
#endif /* ENABLE_DUPMC */
    if((status == OK) && (cache_request_handle == 0))
    {
        sys_status = DUPM_AddPropertyRequest(&cache_prop_request,CacheResponseListenerCb,&cache_request_handle,DUPM_SYNC_MODE_REQUEST);
    }
    else if(cache_request_handle != 0)
    {
        /*Request is already in progress */
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InitiateDefaultPropertyRequest","Sync property request in-Progres"));
    }
    return sys_status;
}

static BOOLEAN IsPropInfoStale(DUPM_API_PROPERTY prop)
{
    BOOLEAN stale_info_status = TRUE;
    ULONG prop_info_stale_status = prop_cache_info_stale_status;
    switch(prop)
    {
        case DUPM_API_PROPERTY_PROVISIONING_INFO:
            stale_info_status = (prop_info_stale_status & PROVISIONING_INFO_STALE_MASK)?TRUE:FALSE;
            break;
        default:
            break;
    }
    return stale_info_status;
}

DUPMC_TIMER_TYPE GetRetryTimerType()
{
    DUPMC_TIMER_TYPE timer_type = DUPMC_TIMER_TYPE_NONE;
    //TODO: We check only provisioning info now, check other properties also
    BOOLEAN is_retry_required = !IsSyncPropertyAvailable(DUPM_API_PROPERTY_PROVISIONING_INFO);
    if (is_retry_required)
    {
      timer_type = DUPMC_TIMER_TYPE_RETRY;
    }
    else
    {
      if (DUPM_GetPollingEnabled())
      {
        timer_type = DUPMC_TIMER_TYPE_POLLING;
      }
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetRetryTimerType",
              "Retry timer type [%d]", timer_type));

    return timer_type;
}

/******************************************************************************
 *  Function Name :DUPMC_HandleOnDemandRequestForSyncProp
 *****************************************************************************/
 /*!
 *  \brief            : This function handles the on-demand request for sync property.
 *
 *  \param[in]    : message
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS DUPMC_HandleOnDemandRequestForSyncProp(PL_DUPM_TASK_MSG *msg_payload)
{
    uint32_t loop_idx = 0;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    STATUS  status = SYSTEM_STATUS_NOT_OK;
    BOOLEAN sync_property_status = TRUE;
    PL_DUPM_SYNC_PROPERTY_INFO *sync_property_info;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HandleOnDemandRequestForSyncProp","Entry"));

    sync_property_info = (PL_DUPM_SYNC_PROPERTY_INFO *)msg_payload->payload;
    if(sync_property_info->prop_type_list != NULL)
    {
        /*Acquire the cache before checking the cache status*/
        DUPMCCacheLock();

        for(;((loop_idx < sync_property_info->number_of_prop) && (sync_property_status == TRUE)); loop_idx++)
        {
           sync_property_status = IsSyncPropertyAvailable(sync_property_info->prop_type_list[loop_idx]);
           DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HandleOnDemandRequestForSyncProp",
                     "sync_property_status [%d] for property = [%d]", sync_property_status,
                      sync_property_info->prop_type_list[loop_idx]));
        }

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HandleOnDemandRequestForSyncProp","sync_property_status [%d]",sync_property_status));

        if(sync_property_status == TRUE)
        {
            /* Upm cache is valid, notify the cached data */
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HandleOnDemandRequestForSyncProp","Cache is valid, notify sync request response from cache"));
            NotifySyncPropertyResponseFromCache();
        }

        /*Unlock the cache lock*/
        DUPMCCacheUnLock();

        /* Cache doesn't have all the property responses. So initiate the default property requests to fill up the property responses in cache*/
        if(sync_property_status == FALSE)
        {
            sys_status = InitiateDefaultPropertyRequest();
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HandleOnDemandRequestForSyncProp","InitiateDefaultPropertyRequest status = [%d]", sys_status));
            status = (sys_status == SYSTEM_STATUS_NOT_OK) ? NOT_OK : OK;
        }
        DUPMC_FREE(sync_property_info->prop_type_list);
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HandleOnDemandRequestForSyncProp","Property list is NULL"));
    }

    DUPMC_FREE(sync_property_info);

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_HandleOnDemandRequestForSyncProp","Exit"));
    return (status);
}


DUPM_API_STATUS FetchPropertyInfoFromDUPMCache(uint32_t num_of_property,DUPM_API_PROPERTY_INFO *property_info)
{
    DUPM_API_STATUS status = DUPM_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status;
    uint32_t prop_idx = 0;
    BOOLEAN prop_info_stale = FALSE;

    sys_status = DUPMCCacheLock();
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        if(cache_info_stale == FALSE)
        {
            for(;prop_idx < num_of_property;prop_idx++,property_info++)
            {
                prop_info_stale = IsPropInfoStale(property_info->type);
                if(prop_info_stale == TRUE)
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property type: %d is stale",property_info->type));
                    property_info->prop_status = DUPM_API_PROPERTY_STATUS_AWAITING_RESPONSE;
                    if(status == DUPM_API_STATUS_OK)
                    {
                        status = DUPM_API_STATUS_PARTIAL;
                    }
                    if(status == DUPM_API_STATUS_NOT_OK)
                    {
                        status = DUPM_API_STATUS_AWAITING_RESPONSE;
                    }
                    continue;
                }

                switch(property_info->type)
                {
                    case DUPM_API_PROPERTY_PROVISIONING_INFO:
                        CopyProvisionInfoFromCache(property_info);
                        break;
                    default:
                        break;
                }

                if(status == DUPM_API_STATUS_AWAITING_RESPONSE)
                {
                    status = DUPM_API_STATUS_PARTIAL;
                }
                else if(status == DUPM_API_STATUS_NOT_OK)
                {
                    status = DUPM_API_STATUS_OK;
                }
            }
        }
        else
        {
            /*DUPM cache is stale*/
            status = DUPM_API_STATUS_AWAITING_RESPONSE;
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"DUPM Cache is stale"));
        }
        DUPMCCacheUnLock();
    }
    return status;
}

static void ConvertServerURLToCOREProvInfo(DUPM_API_SERVER_INFO *server_info,PROVISION_INFORMATION *priv_prov_info)
{
    UBYTE num_of_semicolon_present = 0;
    char *semi_colon_present = (char *)server_info->info.server_config.server_uri;

    while(semi_colon_present)
    {
        semi_colon_present = strchr(semi_colon_present,':');
        if(semi_colon_present != NULL)
        {
            num_of_semicolon_present++;
            semi_colon_present++;
        }
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ConvertServerURLToCOREProvInfo","Server URI to convert: %s",server_info->info.server_config.server_uri));

    if(num_of_semicolon_present == 2u)
    {
        sscanf((char *)server_info->info.server_config.server_uri,"%[^:]://%[^:]:%[^/]/%[^/]",priv_prov_info->server_name_list_ex.oct_server_info_ex->protocol,
                                                                           priv_prov_info->server_name_list_ex.oct_server_info_ex->server,
                                                                           priv_prov_info->server_name_list_ex.oct_server_info_ex->port,
                                                                           priv_prov_info->server_name_list_ex.oct_server_info_ex->parameter);
    }
    else if(num_of_semicolon_present == 1u)
    {
        sscanf((char *)server_info->info.server_config.server_uri,"%[^:]://%[^/]/%[^/]",priv_prov_info->server_name_list_ex.oct_server_info_ex->protocol,
                                                                     priv_prov_info->server_name_list_ex.oct_server_info_ex->server,
                                                                     priv_prov_info->server_name_list_ex.oct_server_info_ex->parameter);
    }

    priv_prov_info->server_name_list_ex.oct_server_info_ex->timeout = server_info->info.server_config.timeout;
    priv_prov_info->server_name_list_ex.oct_server_info_ex->retries = server_info->info.server_config.retries;
}

static STATUS CopyCOREProvisionInfoFromCache(DUPM_API_SERVER_TYPE prov_info_type,PROVISION_INFORMATION *priv_prov_info)
{
    STATUS status = NOT_OK;
    UBYTE prov_server_idx = 0;
    DUPM_API_SERVER_INFO *server_info = cache_server_info;
    UBYTE max_server_info = (sizeof(cache_server_info)/sizeof(DUPM_API_SERVER_INFO));

    if(cache_prop_info[CACHE_PROP_PROV_INFO_INDEX].prop_status == DUPM_API_PROPERTY_STATUS_OK)
    {
        for(;prov_server_idx < max_server_info;prov_server_idx++)
        {
            if(server_info[prov_server_idx].server_type == prov_info_type)
            {
                if (server_info[prov_server_idx].info.server_config.server_uri[0] != '\0')
                {
                    ConvertServerURLToCOREProvInfo(&(server_info[prov_server_idx]),priv_prov_info);
                    status = OK;
                    break;
                }
            }
        }
    }
    return status;
}

STATUS DUPMCCacheGetProvisionInfo(DUPM_API_SERVER_TYPE prov_info_type,PROVISION_INFORMATION *priv_prov_info)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status;

    sys_status = DUPMCCacheLock();
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        if((cache_info_stale == FALSE)&&(IsPropInfoStale(DUPM_API_PROPERTY_PROVISIONING_INFO) == FALSE))
        {
            status = CopyCOREProvisionInfoFromCache(prov_info_type,priv_prov_info);
        }
        DUPMCCacheUnLock();
    }

    return status;
}
