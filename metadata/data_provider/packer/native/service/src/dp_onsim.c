/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  SI Service Module                                   *
*  File Name           :  ONSIM_new.c                                         *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.28  $$Author:   raghug  $$Date:   Jul 18 2007 18:49:02  $   *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "stdint.h"
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_eve.h"
#include "api_ffs.h"
#include "apimodem.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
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
#include "transportstream.h"
#include "istorage.h"
#include "favourites.h"
#include "blocked.h"
#include "onsim.h"
#include "networksearch.h"
#include "cablescan.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "stream.h"
#include "onstore.h"
#include "system.h"
#include "remotebook.h"
#include "eitschscanstore.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "biss.h"
#include "switchback.h"
#include "system_common.h"
#include "dp_common.h"

#include "clientdef.h"
#include "service_internal.h"
#include "service_onsdb.h"
#include "sqlite3.h"
#include "db_client_api.h"
#include "service_api.h"
#include "dbutil.h"
#include "db_onsim.h"

/*For Logger*/
#include "applog.h"

/*Macros*/
/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_ONSIM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

//#define EPGE_DBG(params) printf("dp_onsim.c %d> ", __LINE__); printf params; printf("\n");

#ifdef ONS_ENABLE_DEBUG_ASSERT
#define EPGE_ASSERT (((STORED_SERVICE_INFO*)0)->checksum++)
#else
#define EPGE_ASSERT
#endif /* ONS_ENABLE_DEBUG_ASSERT */

#define PRINT_SCANNED_LIST()
#define CONTENT_DBG(x)

static SATELLITE_NETWORK_INFO f_current_network_info = {{{{0}}}} ;
static CLIENT_NETWORK_INFO f_client_net_info;
static NETWORK_CONFIG f_net_config;
/* This desc list is used if no of delivery descriptor is greater than
   EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS */
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static DELIVERY_DESC* f_searched_delivery_desc_list   = NULL;
#endif

static void GetNetworkConfigInfo(_in_ CLIENT_NETWORK_INFO *data,
        _out_ NETWORK_CONFIG *net_config);

static STATUS GetClientNetworkInfoByCountry(_in_ COUNTRY_CODE country,
        _in_ USHORT client_index, _out_ CLIENT_NETWORK_INFO *info);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static void RefreshServiceListDatabase(void);
#endif

static void UpdateFTANITTable(void);

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT

static BOOLEAN IsTerrestrial(_in_ DELIVERY_TYPE delivery_type);

static void MFNDoPostProcess(_in_ SCAN_INFO *scan);

static USHORT CreateUniqueDeliveryDescriptorList(
    _in_out_ DELIVERY_DESC* delivery_desc_list, _in_ USHORT num_of_delivery_desc);

static STATUS SortDeliveryDescriptorList(_in_out_ DELIVERY_DESC* delivery_desc_list,
    _in_ USHORT num_of_delivery_desc);

static USHORT RemoveDuplicateDeliveryDescriptors(
    _in_out_ DELIVERY_DESC* delivery_desc_list, _in_ USHORT num_of_delivery_desc);

static STATUS PopulateNITDeliveryList(
    _in_ NETWORK_SEARCH_PARAM  *network_search_param,
    _in_ NETWORK_INFO *network_info, _in_ BOOLEAN flush,
    _in_ DELIVERY_DESC *delivery_desc_list, _in_ UBYTE tag_to_scan);

static void InitialiseDeliveryDescriptorList(
    _in_out_ DELIVERY_DESC* delivery_desc_list, _in_ USHORT num_of_delivery_desc);

static ULONG GetTerrestrialFrequencyFromPayload(
    _in_ PL_MFN_ALTERNATE_FREQUENCY_LOCKED_EX *mfn_payload_ex);

static void TerRemoveMfnDeliverySignalValue(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index);

static USHORT AddEPGDelivery(_in_ DELIVERY_DESC_INFO* desc_info, _in_ ULONG mask);

static void UpdateDeliveryInformation(_in_ SCAN_INFO *scan);

static STATUS SwapBestMFNFreq(_in_ USHORT ts_id, _in_ USHORT nw_id,
    _in_ ULONG frequency, _in_ DELIVERY_TYPE delivery_type);

static USHORT GetMfnNextIndexFromDelivery(_in_ ONS_DELIVERY* delivery_info);

static ONS_DELIVERY_BUCKET* GetEPGDeliveryBucket(_in_ DELIVERY_TYPE delivery_type);

static USHORT GetUsageCount(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index);

static BOOLEAN IsFoundInMFNScan(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index);

static STATUS GetDeliveryInfo(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _out_ ONS_DELIVERY* delivery_info);

static BOOLEAN IsAdditionalDelivery(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index);

static BOOLEAN IsTsNwIdMatching(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ USHORT ts_id, _in_ USHORT network_id);

static BOOLEAN IsFreqMatchOrLastInMFN(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ ULONG frequency);

static void SwapBestMFNFreqInONSDB(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ ULONG frequency);

static ONS_DELIVERY_BUCKET* FindDeliveryBucketForSlot(_in_ USHORT slot,
    _in_ DELIVERY_TYPE type, _out_ USHORT* slot_in_bucket_ptr);

static BOOLEAN CheckIfAdditionalDeliveryFoundInScan( _in_ SCAN_INFO *scan,
    _in_ USHORT scan_index, _in_ ONS_DELIVERY *delivery_info);

static BOOLEAN IsDeliveryMatching(_in_ DELIVERY_DESC_INFO* desc_info,
    _in_ ONS_DELIVERY next_delviery);

static void CheckAdditionalDelivery(_in_ LOCATOR *loc,
    _in_ ONS_SERVICE_INFO *epg_svc_info);
#endif

STATUS ENGAPIOnSimGetServiceAtIndex (_in_ USHORT index_stored,
        _in_ USHORT list_type, _in_ DVB_SERVICE_FILTER *svc_filter,
        _in_ USHORT user_list_type, _out_ LOCATOR *locator)
{
    EPGE_DBG(("ENGAPIOnSimGetServiceAtIndex: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimCreateServiceListCache(_in_ USHORT list_type,
        _in_ DVB_SERVICE_FILTER *srv_filter, _in_ USHORT user_list_type,
        _out_ ULONG *list_size)
{
    EPGE_DBG(("ENGAPIOnSimCreateServiceListCache: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimDestroyServiceListCache(_in_ USHORT list_type,
        _in_ DVB_SERVICE_FILTER *srv_filter, _in_ USHORT user_list_type)
{
    EPGE_DBG(("ENGAPIOnSimDestroyServiceListCache: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimGetServiceType(_in_ LOCATOR *serv_loc,
        _out_ SERVICE_TYPE *service_type)
{
    EPGE_DBG(("ENGAPIOnSimGetServiceType: Temporarily called DVBSIM API's"));
    return ENGAPIDvbSimGetServiceType(serv_loc, service_type);
}

STATUS ENGAPIOnSimGetOtherNetworkServiceInfo(_in_ LOCATOR *serv_loc,
        _out_ ONS_SERVICE_INFO *ons_info)
{
    EPGE_DBG(("ENGAPIOnSimGetOtherNetworkServiceInfo: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimGetServiceInfo(_in_ LOCATOR *serv_loc,
        _out_ DVB_SERVICE_INFO *service_info)
{
    EPGE_DBG(("ENGAPIOnSimGetServiceInfo:"));

    return DVBSIM_getDVBServiceInfo(serv_loc, service_info);
}

STATUS ENGAPIOnSimGetExtendedServiceInfo(_in_ LOCATOR *serv_loc,
        _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info)
{
    EPGE_DBG(("ENGAPIOnSimGetExtendedServiceInfo:"));

    return ENGAPIDvbSimGetExtendedServiceInfo(serv_loc, ext_service_info);
}

STATUS ENGAPIOnSimGetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name,
        _in_out_ USHORT *size)
{
    EPGE_DBG(("ENGAPIOnSimGetServiceName:"));

    return ENGAPIDvbSimGetServiceName(serv_loc, serv_name, size);
}

STATUS ENGAPIOnSimGetClientNetworkInfo(_in_ USHORT netowrk_id,
        _out_ CLIENT_NETWORK_INFO *data)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimGetClientNetworkInfo "));

    if ((data != NULL) && (TRANSPORTSTREAM_GetEntryPointType() != IP_DELIVERY_TAG))
    {
        status = CLIENT_GetClientNetworkInfo(netowrk_id, data);
    }

    EPGE_DBG(("ENGAPIOnSimGetClientNetworkInfo: CLIENT_GetClientNetworkInfo: "
        "netowrk_id = [%d] status[%d]", netowrk_id, status));

    EPGE_EXIT_DBG(("ENGAPIOnSimGetClientNetworkInfo "));
    return status;
}

STATUS ENGAPIOnSimGetClientNetworkConfigByIndex(_in_ USHORT onsim_index,
        _out_ NETWORK_CONFIG *net_config)
{
    STATUS status = ERROR;
    CLIENT_NETWORK_INFO data = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIOnSimGetClientNetworkConfigByIndex"));

    if (net_config != NULL)
    {
        status = CLIENT_GetClientNetworkInfoByIndex(onsim_index, &data);
        if (status == OK)
        {
            GetNetworkConfigInfo(&data, net_config);
        }
    }
    EPGE_DBG(("ENGAPIOnSimGetClientNetworkConfigByIndex onsim_index = [%d] "
        "status = [%d]", onsim_index, status));
    EPGE_EXIT_DBG(("ENGAPIOnSimGetClientNetworkConfigByIndex "));
    return status;
}

STATUS ENGAPIOnSimGetClientNetworkConfigByCountry(_in_ COUNTRY_CODE country,
        _in_ USHORT onsim_index, _out_ NETWORK_CONFIG *net_config)
{
    STATUS status = ERROR;
    CLIENT_NETWORK_INFO data = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIOnSimGetClientNetworkConfigByCountry"));
    EPGE_DBG(("ENGAPIOnSimGetClientNetworkConfigByCountry country[%s] onsim_index[%d]",
        country.country, onsim_index));

    if (net_config != NULL)
    {
        status = GetClientNetworkInfoByCountry(country, onsim_index, &data);
        if (status == OK)
        {
            GetNetworkConfigInfo(&data, net_config);
        }
    }

    EPGE_DBG(("ENGAPIOnSimGetClientNetworkConfigByCountry status = [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIOnSimGetClientNetworkConfigByCountry "));
    return status;
}

STATUS ENGAPIOnSimChangeNetworkDomain(_in_ PRESENT_NETWORK_DOMAIN domain_type)
{
    STATUS status = ERROR;
    BOOLEAN acquire_si_for_other_network =
        CLIENT_IsSIAcquisitionSupportedForOtherNetwork();

    EPGE_ENTRY_DBG(("ENGAPIOnSimChangeNetworkDomain"));
    EPGE_DBG(("ENGAPIOnSimChangeNetworkDomain: Parameter: domain_type[%d]",
        domain_type));

    switch (domain_type)
    {
        case PRESENT_NETWORK_DOMAIN_HOME:
            EPGE_DBG(("ENGAPIOnSimChangeNetworkDomain: APISetCoreConfigParam: "
                "NO_SI_ACQUIRE_FOR_OTHER_NETWORK is configured as TRUE"));
            status = APISetCoreConfigParam(NO_SI_ACQUIRE_FOR_OTHER_NETWORK,
                (TAG)TRUE);
            break;

        case PRESENT_NETWORK_DOMAIN_FTA:
            if (acquire_si_for_other_network == FALSE)
            {
                status = APISetCoreConfigParam(NO_SI_ACQUIRE_FOR_OTHER_NETWORK,
                    (TAG)FALSE);
            }

            UpdateFTANITTable();

            if (acquire_si_for_other_network == FALSE)
            {
                status |= APISetCoreConfigParam(NO_SI_ACQUIRE_FOR_OTHER_NETWORK,
                    (TAG)TRUE);
            }
            else
            {
                status = ENGAPIOnSimEnableAllEITSchedule();
#ifdef FEATURE_EIT_CACHE_IN_FLASH
                if (status == OK)
                {
                   EITSCHSCANSTORE_LoadFromFlash(FALSE);
                }
#endif
            }
            break;

        case PRESENT_NETWORK_DOMAIN_NONE:
            EPGE_DBG(("ENGAPIOnSimChangeNetworkDomain: APISetCoreConfigParam: "
                "NO_SI_ACQUIRE_FOR_OTHER_NETWORK is configured as FALSE"));
            status = APISetCoreConfigParam(NO_SI_ACQUIRE_FOR_OTHER_NETWORK,
                (TAG)FALSE);
            break;

        default:
            EPGE_ERROR_DBG(("Unknown Type domain_type = %ul", domain_type));
            break;
    }

    EPGE_DBG(("ENGAPIOnSimChangeNetworkDomain Status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIOnSimChangeNetworkDomain"));
    return status;
}

STATUS ENGAPIONSIMUpdateNITRegisterFromNetworkId(_in_ USHORT network_id)
{
    STATUS status = ERROR;
    USHORT broadcaster_network_id = 0;

    EPGE_ENTRY_DBG(("ENGAPIONSIMUpdateNITRegisterFromNetworkId:"));
    EPGE_DBG(("ENGAPIONSIMUpdateNITRegisterFromNetworkId:"));

    ENGAPIStorageGetNetworkId(&broadcaster_network_id);
    EPGE_DBG(("ENGAPIONSIMUpdateNITRegisterFromNetworkId: Parameter: "
        "network_id[0x%x] broadcaster_network_id[0x%x]", network_id,
        broadcaster_network_id));

    /* For CQ 267056
     * When the broadcaster_network_id is 0 Engine should not registered for
     * supplementary sections with Core.
     */
    if((broadcaster_network_id != 0) && (network_id != CLIENT_NIT_OTHER_NETWORK_ID))
    {
        status = ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_FTA);
    }
    EPGE_DBG(("ENGAPIONSIMUpdateNITRegisterFromNetworkId Status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIONSIMUpdateNITRegisterFromNetworkId"));
    return status;
}

STATUS ENGAPIOnSimCommitOtherNetworkServiceListAll(
        _in_ DVB_SERVICE_FILTER *dvb_service_filter,
        _in_ OTHER_NETWORK_SERVICES_LIST_TYPE list_type,
        _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_service_list_type,
        _in_ USHORT list_size)
{
    EPGE_DBG(("ENGAPIOnSimCommitOtherNetworkServiceListAll: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimSetOtherNetworkServiceAtIndex(_in_ LOCATOR* loc,
        _in_ USHORT svc_index,
        _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
        _in_ DVB_SERVICE_FILTER* svc_filter)
{
    EPGE_DBG(("ENGAPIOnSimSetOtherNetworkServiceAtIndex: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimCommitOtherNetworkServiceList(void)
{
    STATUS status = ERROR;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    BOOLEAN is_profile_serv_list_refreshed = FALSE;
    BOOLEAN is_profile_serv_list_rebuilt   = FALSE;
    NVRAM_PROFILE_SERVICE_LIST profile_serv_list[
        SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST)] = {{0}};
    OTHER_NETWORK_SERVICES_STORAGE_TYPE storage_type;
#endif  /* FEATURE_OPTIMIZED_SERVICE_LIST */

    EPGE_ENTRY_DBG(("ENGAPIOnSimCommitOtherNetworkServiceList"));

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    storage_type = CLIENT_GetOtherNetworkServicesStorage();
    /* status of PROFILE_RefreshProfileServiceListOnFTAUpdate is deliberately not
     * checked here because the status should not affect the ONSIM functionality */
    PROFILE_RefreshProfileServiceListOnFTAUpdate(&profile_serv_list[0],
        &is_profile_serv_list_refreshed);

    if (storage_type == OTHER_NETWORK_SERVICES_STORAGE_TYPE_NVRAM)
    {
        PROFILE_RebuildONSProfileServiceListForNVRAM(&profile_serv_list[0],
            &is_profile_serv_list_rebuilt);
        EPGE_DBG(("ENGAPIOnSimCommitOtherNetworkServiceList: Storage type "
            "is NVRAM - Blocked and Favourite list are rebuild"));
    }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

    status = ONSDB_CommitDB();
    EPGE_DBG(("ENGAPIOnSimCommitOtherNetworkServiceList: ONSDB_CommitDB: "
        "status[%d]", status));
    if (status == OK)
    {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

        PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);

        FAVOURITES_Rollback();
        BLOCKED_Rollback();

        if (is_profile_serv_list_refreshed || is_profile_serv_list_rebuilt)
        {
            /* status of PROFILE_PutAllServiceLists is deliberately not checked
             * here because the status should not affect the ONSIM functionality */
            status = PROFILE_PutAllServiceLists(&profile_serv_list[0]);
            EPGE_DBG(("ENGAPIOnSimCommitOtherNetworkServiceList: Profile Service "
                "List is written to NVRAM. Status: [%d]", status));
            PROFILE_Rollback();
        }
#endif
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
        SWITCHBACK_RefreshService();
#endif
        /* Register NIT-O with Core and Enable EIT-Sc for All services */
        status = ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_FTA);
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimCommitOtherNetworkServiceList exited with "
        "Status: [%d]",status));
    return status;
}

STATUS ENGAPIOnSimRemoveServiceAtIndex(_in_ USHORT svc_index,
        _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
        _in_ DVB_SERVICE_FILTER* svc_filter)
{
    EPGE_DBG(("ENGAPIOnSimRemoveServiceAtIndex: Not Implemented"));
    return ERROR;
}

BOOLEAN ENGAPIOnSimIsOtherNetworkServiceStored(_in_ LOCATOR *locator,
        _in_ SERVICE_TYPE service_type, _out_ USHORT *slot)
{
    STATUS status = ERROR;
    BOOLEAN is_found = {0};

    status = DBUTIL_IsServicePresentInONSStored(locator, &is_found);
    EPGE_DBG(("ENGAPIOnSimIsOtherNetworkServiceStored: "
        "DBUTIL_IsServicePresentInONSStored: status[%d] is_found[%d]", status, is_found));

    return is_found;
}

BOOLEAN ENGAPIOnSimFindServiceInList(_in_ LOCATOR* locator,
        _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
        _in_ DVB_SERVICE_FILTER* svc_filter, _out_ USHORT* list_index)
{
    EPGE_DBG(("ENGAPIOnSimFindServiceInList: Not Implemented"));
    return FALSE;
}

STATUS ENGAPIOnSimRemoveAllServices(
        _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
        _in_ DVB_SERVICE_FILTER* svc_filter)
{
    EPGE_DBG(("ENGAPIOnSimRemoveAllServices: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimResetOtherNetworkServices(void)
{
    EPGE_ENTRY_DBG(("ENGAPIOnSimResetOtherNetworkServices"));

    DBS_API_ResetDb(DBS_DB_SERVICE_TYPE_ONS_STORED
            | DBS_DB_SERVICE_TYPE_ONS_SEARCH);

    ONSDB_InitialiseCache();

    EPGE_EXIT_DBG(("ENGAPIOnSimResetOtherNetworkServices"));

    return OK;
}

STATUS ENGAPIOnSimMoveServiceAtIndex(_in_ USHORT svc_index,
        _in_ USHORT to_index,
        _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
        _in_ DVB_SERVICE_FILTER* svc_filter)
{
    EPGE_DBG(("ENGAPIOnSimMoveServiceAtIndex: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimSwapServicesAt(_in_ USHORT index1, _in_ USHORT index2,
        _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
        _in_ DVB_SERVICE_FILTER* svc_filter)
{
    EPGE_DBG(("ENGAPIOnSimSwapServicesAt: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimEnableAllEITSchedule(void)
{
    EPGE_DBG(("ENGAPIOnSimEnableAllEITSchedule: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimDisableAllEITSchedule(void)
{
    EPGE_DBG(("ENGAPIOnSimDisableAllEITSchedule: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimRollback(void)
{
    EPGE_DBG(("ENGAPIOnSimRollback: Not Implemented"));
    return ERROR;
}

STATUS ENGAPIOnSimGetLastServiceScanTime(_out_ ULONG *scan_time)
{
    return ONSDB_GetONSLastStorageTime(scan_time);
}

STATUS ENGAPIOnSimRegisterOtherNetworkNIT(
		_in_ DELIVERY_INFO_PARAM *del_info_param)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIOnSimRegisterOtherNetworkNIT "));
    EPGE_DBG(("ENGAPIOnSimRegisterOtherNetworkNIT"));

    /* Flush previously registered section */
    ONSDB_RegisterNITOthersInfo(TRUE, NULL);
    ONSDB_RegisterNITOthersInfo(FALSE, del_info_param);

    EPGE_DBG(("ENGAPIOnSimRegisterOtherNetworkNIT: return status[%u]",status));
    EPGE_EXIT_DBG((" ENGAPIOnSimRegisterOtherNetworkNIT "));

    return status;
}

/**************************** INTERNAL FUNCTIONS ****************************/

STATUS ONSIM_Init(void)
{
    STATUS status = ERROR;
    USHORT entry_point = SATELLITE_DELIVERY_TAG;
    BOOLEAN boot_up_autoscan = FALSE;
    NETWORK_INFO nw_info = {0, {{{{{0}}}}}};;

    EPGE_ENTRY_DBG(("ONSIM_Init"));

#ifdef FEATURE_THIRD_PARTY_SERVICES
    /* Register Client Other Network ID with CORE which has to be used while
       comparing for PAT TS ID mismatch. As satellite added channels will always
       result in mismatch, this PAT TS ID comparision will be avoided if the
       newtwork id of the currently tuned service is registered client other
       network id */
    APISetCoreConfigParam(THIRD_PARTY_NETWORK_ID, (TAG)CLIENT_NIT_OTHER_NETWORK_ID);
#endif /* FEATURE_THIRD_PARTY_SERVICES */

    /* Third Party Services Enabled - Initialise the service cache &storage */
    status = ONSDB_Init();

    if (status != OK)
    {
        EPGE_ERROR_DBG(("ONSIM_Init: Failed to Initialize the storage !!!!!!!"));
        EPGE_ASSERT;
    }

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

    EPGE_DBG(("ONSIM_Init: Onsim module is initialized successfully"));
    boot_up_autoscan = CLIENT_IsAutoScanOnStartupEnabled();
    entry_point = TRANSPORTSTREAM_GetEntryPointType();

    if (!boot_up_autoscan && (entry_point == SATELLITE_DELIVERY_TAG))
    {
        nw_info.network_info_type = NETWORK_TYPE_SATELLITE;
        ENGAPIStorageGetNetworkInfo(0, &nw_info);
        memcpy(&f_current_network_info, &(nw_info.network.satellite_network_info),
            sizeof(SATELLITE_NETWORK_INFO));
    }

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    RefreshServiceListDatabase();
#endif
    status = OK;

    EPGE_EXIT_DBG(("ONSIM_Init"));
    return status;
}

void ONSIM_InitGlobals(void)
{
    memset(&f_current_network_info, 0, sizeof(SATELLITE_NETWORK_INFO));
    memset(&f_client_net_info, 0, sizeof(CLIENT_NETWORK_INFO));
    memset(&f_net_config, 0, sizeof(NETWORK_CONFIG));

    /* Temporarily initializing here */
    ONSDB_InitGlobals();
}

BOOLEAN ONSIM_IsOtherNetworkServicesSupported(void)
{
    BOOLEAN is_supported = FALSE;
    UBYTE purchase_mode = 0;
    STATUS status = ERROR;

    if(OTHER_NETWORK_SERVICES_STORAGE_TYPE_NONE ==
        CLIENT_GetOtherNetworkServicesStorage())
    {
        is_supported = FALSE;
    }
    else
    {
        status = ENGAPIStorageGetBoxPurchaseMode(&purchase_mode);
        /* 1)If there is Valid Storage Type defined and box purchase mode is not defined. OR,
           2)If box purchase mode is defined, then box mode should be Third party mode,
                then only we arrive at a decision that project supports Other Network Service.*/
        if ((status == ERROR) || ((status == OK) && (purchase_mode == THIRD_PARTY_PURCHASE_MODE)))
        {
            is_supported = TRUE;
        }
    }

    return is_supported;
}

STATUS ONSIM_PostManualTuneHandler(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;

    /* ULive00686772 NIT O registration is not required for the project
        Which does not support Other Network services  */
    if (TRUE == ONSIM_IsOtherNetworkServicesSupported())
    {
        status = ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_FTA);
    }
    return status;
}

STATUS ONSIM_SearchInit(_in_ NETWORK_SEARCH_PARAM *network_search_param,
        _in_ NETWORK_INFO *network_info,
        _in_ BOOLEAN flush, _in_ UBYTE tag_to_scan)
{
    STATUS  status = ERROR;

    if (!network_info || !network_search_param)
    {
        EPGE_ERROR_DBG(("ONSIM_SearchInit: Invalid Parameter."));
        return status;
    }

    if (flush == TRUE)
    {
        /* Reset the counter to flush already scanned services */
        DB_ONS_FlushScanList();
    }

    switch (network_info->network_info_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case NETWORK_TYPE_SATELLITE:
            if (network_search_param->search_source == NETWORK_SEARCH_SOURCE_APP)
            {
                f_current_network_info = network_info->network.satellite_network_info;
                f_net_config = f_current_network_info.network_config;
                ENGAPIOnSimGetClientNetworkInfo(f_net_config.network_id,
                    &f_client_net_info);
                ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_NONE);
                status = OK;
            }
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case NETWORK_TYPE_TERRESTRIAL:
            ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_NONE);
            EPGE_DBG(("ONSIM_SearchInit: network_search_param->search_source = %d ",
                network_search_param->search_source));
            if (network_search_param->search_source == NETWORK_SEARCH_SOURCE_APP)
            {
                status = ONSIM_BuildTerrestrialDeliveryList(
                    &network_info->network.terrestrial_network_info,
                    network_search_param, tag_to_scan);
            }
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            else if (network_search_param->search_source == NETWORK_SEARCH_SOURCE_NIT)
            {
                status = PopulateNITDeliveryList(network_search_param, network_info,
                    flush, network_search_param->delivery_descriptor_list,
                    tag_to_scan);
            }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
            break;

        case NETWORK_TYPE_ISDB_TERRESTRIAL:
            ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_NONE);
            if (network_search_param->search_source == NETWORK_SEARCH_SOURCE_APP)
            {
                status = ONSIM_BuildIsdbTerrestrialDeliveryList(
                    &network_info->network.isdb_terrestrial_network_info,
                    network_search_param);
            }
            break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case NETWORK_TYPE_ATSC_TERRESTRIAL:
            ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_NONE);
            if (network_search_param->search_source == NETWORK_SEARCH_SOURCE_APP)
            {
                status = ONSIM_BuildATSCTerrestrialDeliveryList(&(network_info->network.atsc_terrestrial_network_info),
                                        network_search_param);
            }
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
#ifdef FEATURE_CABLESCAN
        case NETWORK_TYPE_CABLE:
            if (network_search_param->search_source == NETWORK_SEARCH_SOURCE_APP)
            {
                ENGAPIDvbSimSetSITableLoadStatus(NIT_TABLE_ID, FALSE);
                ENGAPIDvbSimSetSITableLoadStatus(BAT_TABLE_ID, FALSE);
                CABLESCAN_SearchInit((CABLE_NETWORK_INFO*)&(network_info->network.cable_network_info),
                    network_search_param, flush);
                status = OK;
            }
#ifdef FEATURE_SARFT_SUPPORT
            else if (network_search_param->search_source == NETWORK_SEARCH_SOURCE_NIT)
            {
                status = OK;
            }
#endif
            break;
#endif /* FEATURE_CABLESCAN */

        case NETWORK_TYPE_PRESET_CABLE:
            if (network_search_param->search_source == NETWORK_SEARCH_SOURCE_APP)
            {
                status = OK;
            }
            break;
#endif /* FEATURE_CABLE_SUPPORT */

        default:
            break;
    }
    EPGE_DBG(("ONSIM_SearchInit: status[%d] source[%d] network_info_type[%d]",
        status, network_search_param->search_source, network_info->network_info_type));
    return status;
}

STATUS ONSIM_HandleNewSearchTSFoundEx(
        _in_ PL_SEARCH_MODE_TS_FOUND_EX *new_ts_info,
        _in_ NETWORK_SEARCH_PARAM *search_param)
{
    return ERROR;
}

STATUS ONSIM_HandleNewSearchTSFound(_in_ PL_SEARCH_MODE_TS_FOUND *new_ts_info,
        _in_ NETWORK_SEARCH_PARAM *search_param)
{
    return OK;
}

STATUS ONSIM_HandleNewChannelFound(_in_ CHANNEL_INFO_EX *payload,
        _in_ NETWORK_SEARCH_PARAM *search_param,
        _out_ SCAN_RESULT *result)
{
    return OK;
}

STATUS ONSIM_HandleSearchStop(_in_ NETWORK_SEARCH_PARAM *search_param,
        _in_ BOOLEAN is_user_stopped)
{
    UBYTE bat_verion = 0;

    PRINT_SCANNED_LIST();

    switch (search_param->network_info_type)
    {
        case NETWORK_TYPE_CABLE:
        case NETWORK_TYPE_PRESET_CABLE:
        {
#ifdef FEATURE_CABLE_SUPPORT
#ifdef FEATURE_CABLESCAN
            if ((is_user_stopped == FALSE) &&
                (CLIENT_IsPostProcessingRequiredForCableScan() == TRUE))
            {
                CABLESCAN_DoPostProcess();
            }
#endif /* FEATURE_CABLESCAN */
            ENGAPIDvbSimSetSITableLoadStatus(NIT_TABLE_ID, FALSE);
            ENGAPIDvbSimSetSITableLoadStatus(BAT_TABLE_ID, FALSE);
#endif /* FEATURE_CABLE_SUPPORT */
            break;
        }

        case NETWORK_TYPE_TERRESTRIAL:
        case NETWORK_TYPE_ISDB_TERRESTRIAL:
        {
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
            if (search_param->search_source == NETWORK_SEARCH_SOURCE_NIT)
            {
                /* Free the allocated memory for storing the NIT Actual
                   delivery list once the scan is stopped - STOP notification
                   will be received in abort scenarios also */
                if (f_searched_delivery_desc_list != NULL)
                {
                    DP_Free(f_searched_delivery_desc_list);
                    f_searched_delivery_desc_list = NULL;
                    search_param->delivery_descriptor_list = NULL;
                    search_param->delivery_desc_num = 0;
                }
                if (is_user_stopped == FALSE)
                {
                    /* Commit the searched delivery list if no of delivery count
                     * is greater than 0 */
                    MFNDoPostProcess(&f_scan);
                }
            }
            else
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
            {
                /* Once the terrestrial service scan is stopped, update
                          the BAT table version in the header */
                DVBSIM_GetCurrentTableVersion(BAT, &bat_verion);
                ONSDB_UpdateTableVersion(BAT, bat_verion);
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
                if (is_user_stopped == FALSE)
                {
                    UpdateDeliveryInformation(&f_scan);

                    /* Register the new delivery information with CORE */
                    ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_FTA);
                }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
            }
            break;
        }

        default:
            break;
    }
    return OK;
}

USHORT ONSIM_GetPseudoChannelNumberAtSlotIndex(_in_ USHORT slot_num)
{
    return 0;
}

void ONSIM_ResetUserInfo(_in_ USHORT reset_bit_mask)
{
}

void ONSIM_UpdateUserInfo(_in_ USHORT ons_slot_index, _in_ USHORT user_mask)
{
}

BOOLEAN ONSIM_IsHomeSatelliteNetwork(_in_ USHORT network_id)
{
    STATUS status = ERROR;
    BOOLEAN is_homw_nw = FALSE;
    USHORT *home_nw_index = NULL;
    USHORT num_of_home_nw = 0;
    CLIENT_NETWORK_INFO client_nw_info = {{0}};
    USHORT idx = 0;

    if(OK == CLIENT_GetHomeNetworkInfoIndex(&home_nw_index, &num_of_home_nw))
    {
        EPGE_DBG(("ONSIM_IsHomeSatelliteNetwork: network_id = %u",network_id));

        for(idx = 0; idx < num_of_home_nw; idx++)
        {
            status = CLIENT_GetClientNetworkInfoByIndex(home_nw_index[idx], &client_nw_info);
            if (status == OK)
            {
                if (network_id == client_nw_info.network_id)
                {
                    is_homw_nw = TRUE;
                    break;
                }
            }
        }
    }
    return is_homw_nw;
}

USHORT ONSIM_GetMaxStoredONSByDeliveryType(_in_ ULONG del_type)
{
    USHORT max_stored_ons = 0;

    EPGE_ENTRY_DBG(("ONSIM_GetMaxStoredONSByDeliveryType"));

    max_stored_ons = ONSDB_GetMaxStoredONSByDeliveryType(del_type);
    EPGE_DBG(("ONSIM_GetMaxStoredONSByDeliveryType: count[%d]", max_stored_ons));
    EPGE_EXIT_DBG(("ONSIM_GetMaxStoredONSByDeliveryType"));
    return max_stored_ons;
}

STATUS ONSIM_CheckIfServiceLocatorIsInTable(_in_ LOCATOR* locator,
        _out_ BOOLEAN *serv_found,_out_ USHORT *serv_index)
{
    STATUS status = ERROR;

    status = DBUTIL_IsServicePresentInONS(locator, serv_found);
    EPGE_DBG(("ONSIM_CheckIfServiceLocatorIsInTable: "
        "DBUTIL_IsServicePresentInONS: status[%d] serv_found[%d]", status, *serv_found));
    return status;
}

STATUS ONSIM_ReOrderOtherNetworkServicesAccordingToBAT(void)
{
    return ERROR;
}

STATUS ONSIM_NewBatReceived(void)
{
    return ERROR;
}

void ONSTORE_RunFlashMapper(void)
{
    ONSDB_RunFlashMapper();
}


STATUS ONSIM_GetOtherNetworkServiceLastStorageTime(_out_ ULONG *time_in_sec)
{
    STATUS status = ERROR;

    if (NULL != time_in_sec)
    {
        status = ONSDB_GetONSLastStorageTime(time_in_sec);
    }
    
    return status;
}

/*Function fills NETWORK_CONFIG information from input param DATA.*/
static void GetNetworkConfigInfo(_in_ CLIENT_NETWORK_INFO *data,
    _out_ NETWORK_CONFIG *net_config)
{
    net_config->network_id = data->network_id;
    net_config->num_network_ts = data->num_transponder;
    net_config->transport_stream.ts_delivery_descriptor = data->tuning_data;
    net_config->is_home_nw = ONSIM_IsHomeSatelliteNetwork(net_config->network_id);
    APIStrnCpy(net_config->network_name, data->network_name,
        EPGE_NV_MAX_SATELLITE_NAME);
}

/*Method compares the input param country with client define value
(CLIENT_SATELLITE_IDS_BY_COUNTRY) And if the match finds then it fills the
network information data based on input param client_index and returns to caller.*/
static STATUS GetClientNetworkInfoByCountry(_in_ COUNTRY_CODE country,
    _in_ USHORT client_index, _out_ CLIENT_NETWORK_INFO *info)
{
    STATUS status = ERROR;
    CLIENT_SATELLITE_IDS sat_ids = {{{0}}, };
    USHORT max_index_value = EPGE_NV_MAX_LNB_CONFIG;

    if ((client_index < max_index_value) && (info != NULL))
    {
        sat_ids.country = country;
        status = CLIENT_GetSatelliteIDsByCountry(&sat_ids);
        if (status == OK)
        {
            status = CLIENT_GetClientNetworkInfo(sat_ids.satellite_ids[client_index],
                info);
        }
    }
    return status;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/*
    RefreshServiceListDatabase - ULive00988856
    If STB is powered off while deleting FTA services.
*/
static void RefreshServiceListDatabase(void)
{
    BOOLEAN is_profile_serv_list_refreshed = FALSE;
    NVRAM_PROFILE_SERVICE_LIST profile_serv_list[
        SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST)] = {{0}};

    FAVOURITES_Rollback();
    BLOCKED_Rollback();

    PROFILE_RefreshProfileServiceListOnFTAUpdate(&profile_serv_list[0],
        &is_profile_serv_list_refreshed);

    if (is_profile_serv_list_refreshed)
    {
        PROFILE_PutAllServiceLists(&profile_serv_list[0]);
        PROFILE_Rollback();
    }
}
#endif

static void UpdateFTANITTable(void)
{
    EPGE_ENTRY_DBG(("UpdateFTANITTable"));

    ONSDB_RegisterNITOthersInfo(TRUE, NULL);
    ONSDB_RegisterNITOthersInfo(FALSE, NULL);

    EPGE_EXIT_DBG(("UpdateFTANITTable"));
}

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static void MFNDoPostProcess(_in_ SCAN_INFO *scan)
{
    STATUS status = ERROR;
    USHORT delivery_index = 0;
    DELIVERY_DESC_INFO *desc_info;
    TABLE_PARAMS table_params = {0};
    UBYTE version_number = 0;
    XCONNECTION xconn = XCONNECTION_INVALID;
    ULONG mask = 0;

    EPGE_DBG(("MFNDoPostProcess: MFN Post processing is started \n"));

    if (scan->desc_count == 0)
    {
        /* MFN scan didnot find any delivery, do not change the existing
           list */
        EPGE_DBG(("MFNDoPostProcess: No Results found on MFN Scan "));
        scan->ch_count = 0;
    }
    else
    {
        /* Remove the MFN only deliveries from the stored list */
        mask = MASK_REMOVE_DELIVERY_FOUND_IN_MFN_TS_SCAN;

        SDBM_API_RemoveDeliveryListInONSDB(SDBMAdapter_GetHandle(),
            DELIVERY_TYPE_TERRESTRIAL, mask);
        SDBM_API_RemoveDeliveryListInONSDB(SDBMAdapter_GetHandle(),
            DELIVERY_TYPE_TERRESTRIAL2, mask);

        /* Add the MFN found deliveries to the stored cache */
        while (delivery_index < scan->desc_count)
        {
            desc_info = &scan->desc_list[delivery_index].desc_info;
            AddEPGDelivery(desc_info, MASK_DELIVERY_ADDED_BY_MFN_TS_SCAN);
            scan->desc_list[delivery_index].is_added = TRUE;
            delivery_index++;
        }

        status = APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);
        if (status == OK)
        {
            table_params.network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
            ONSDB_UpdateNITActualID(NIT, table_params.network_id);

            status = APIGetTableVersion(NIT, &table_params, &version_number, xconn);
            EPGE_DBG(("MFNDoPostProcess: New NIT Vesrion for nw id [%d] "
                "xconn [%d] is [%d]", table_params.network_id, xconn,
                version_number));
            if (status == OK)
            {
                ONSDB_UpdateTableVersion(NIT, version_number);
            }
            else
            {
                EPGE_ERROR_DBG(("MFNDoPostProcess: APIGetTableVersion: "
                    "ERROR: status = [%d]", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("MFNDoPostProcess: Unable to get NULL consumer Xconn"));
        }

        /* After all the changes commit the list - As there is no changes in
           the service list, directly calling write API */
        SDBM_API_WriteCache(SDBMAdapter_GetHandle(), 0, NULL);

        /* Register the new delivery information with CORE */
        ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_FTA);

        EPGE_DBG(("MFNDoPostProcess: MFN Post processing completed"));
    }

    /* Reset Scan Cache data after MFN scan */
    scan->ch_count = 0;
    scan->desc_count = 0;
}

static ULONG GetTerrestrialFrequencyFromPayload(
    _in_ PL_MFN_ALTERNATE_FREQUENCY_LOCKED_EX *mfn_payload_ex)
{
    ULONG frequency = 0;

    switch(mfn_payload_ex->delivery.tag)
    {
        case TERRESTRIAL_DELIVERY_TAG:
            frequency = mfn_payload_ex->delivery.network.terrestrial.frequency;
            break;

        case T2_TERRESTRIAL_DELIVERY_TAG:
            frequency = mfn_payload_ex->delivery.network.t2_terrestrial.frequency;
            break;

        case ISDBTb_DELIVERY_TAG:
            frequency = mfn_payload_ex->delivery.network.isdb_tb_delivery.frequency;
            break;

        default:
            EPGE_ERROR_DBG(("GetTerrestrialFrequencyFromPayload: "
                "Invalid Delivery Tag"));
            break;
    }
    return frequency;
}

static void InitialiseDeliveryDescriptorList(
    _in_out_ DELIVERY_DESC* delivery_desc_list, _in_ USHORT num_of_delivery_desc)
{
    USHORT des_index = 0;
    TERRESTRIAL_DELIVERY      *terrestrial    = NULL;
    T2_TERRESTRIAL_DELIVERY   *terrestrial2   = NULL;

    if(delivery_desc_list[0].tag == TERRESTRIAL_DELIVERY_TAG)
    {
        for(des_index = 0 ; des_index < num_of_delivery_desc ; des_index++)
        {
            terrestrial = &delivery_desc_list[des_index].network.terrestrial;

            terrestrial->constellation = DVB_CONST_AUTO;
            terrestrial->guard_interval = DVB_GUARD_AUTO;
            terrestrial->transmission_mode = DVB_TRANSMISSION_MODE_AUTO;
            terrestrial->code_rate_hi = DVB_FEC_INNER_AUTO;
            terrestrial->code_rate_lo = DVB_FEC_INNER_AUTO;

            /* To be  done */
            /*
            delivery_desc_list[des_index].network.terrestrial.hierarchy_info    =
            delivery_desc_list[des_index].network.terrestrial.other_frequency_flag =
            */
        }
    }
    else if(delivery_desc_list[0].tag == T2_TERRESTRIAL_DELIVERY_TAG)
    {
        for(des_index = 0 ; des_index < num_of_delivery_desc ; des_index++)
        {
            terrestrial2 = &delivery_desc_list[des_index].network.t2_terrestrial;

            terrestrial2->guard_interval = DVB_GUARD_AUTO;
            terrestrial2->transmission_mode = DVB_TRANSMISSION_MODE_AUTO;
        }
    }
}

static USHORT CreateUniqueDeliveryDescriptorList(
    _in_out_ DELIVERY_DESC* delivery_desc_list, _in_ USHORT num_of_delivery_desc)
{
   USHORT no_of_sorted_element = 0;

   if(OK == SortDeliveryDescriptorList(delivery_desc_list,num_of_delivery_desc))
   {
        no_of_sorted_element = RemoveDuplicateDeliveryDescriptors(
            delivery_desc_list, num_of_delivery_desc);
        InitialiseDeliveryDescriptorList(delivery_desc_list, no_of_sorted_element);
        memset( &delivery_desc_list[no_of_sorted_element], 0,
            (sizeof(DELIVERY_DESC)*(num_of_delivery_desc-no_of_sorted_element)));
   }
   return no_of_sorted_element;
}

static STATUS SortDeliveryDescriptorList(
    _in_out_ DELIVERY_DESC* delivery_desc_list, _in_ USHORT num_of_delivery_desc)
{
    STATUS          status              = ERROR;
    USHORT          last_desc_index     = num_of_delivery_desc - 1;
    USHORT          desc_first_index    = 0;
    USHORT          desc_next_index     = 0;
    DELIVERY_DESC   delivery_desc       = {0};

    if(delivery_desc_list != NULL && num_of_delivery_desc > 0 )
    {
        if(delivery_desc_list[0].tag == TERRESTRIAL_DELIVERY_TAG)
        {
            for(desc_first_index = 0; desc_first_index < num_of_delivery_desc;
                ++desc_first_index)
            {
                for(desc_next_index = 0; desc_next_index < last_desc_index;
                    ++desc_next_index)
                {
                    if(delivery_desc_list[desc_next_index].network.terrestrial.frequency >
                        delivery_desc_list[desc_next_index+1].network.terrestrial.frequency)
                    {
                        memcpy(&delivery_desc, &delivery_desc_list[desc_next_index],
                            sizeof(DELIVERY_DESC));
                        memcpy(&delivery_desc_list[desc_next_index],
                            &delivery_desc_list[desc_next_index+1],
                            sizeof(DELIVERY_DESC));
                        memcpy(&delivery_desc_list[desc_next_index+1],
                            &delivery_desc, sizeof(DELIVERY_DESC));
                    }
                }
                --last_desc_index;
            }
        }
        else if(delivery_desc_list[0].tag == T2_TERRESTRIAL_DELIVERY_TAG)
        {
            for(desc_first_index = 0; desc_first_index < num_of_delivery_desc;
                ++desc_first_index)
            {
                for(desc_next_index = 0; desc_next_index < last_desc_index;
                    ++desc_next_index)
                {
                    if((delivery_desc_list[desc_next_index].network.t2_terrestrial.frequency >
                        delivery_desc_list[desc_next_index+1].network.t2_terrestrial.frequency) ||
                        ((delivery_desc_list[desc_next_index].network.t2_terrestrial.frequency ==
                        delivery_desc_list[desc_next_index+1].network.t2_terrestrial.frequency) &&
                        delivery_desc_list[desc_next_index].network.t2_terrestrial.plp_id >
                        delivery_desc_list[desc_next_index+1].network.t2_terrestrial.plp_id))
                    {
                        memcpy(&delivery_desc, &delivery_desc_list[desc_next_index],
                            sizeof(DELIVERY_DESC));
                        memcpy(&delivery_desc_list[desc_next_index],
                            &delivery_desc_list[desc_next_index+1],
                            sizeof(DELIVERY_DESC));
                        memcpy(&delivery_desc_list[desc_next_index+1],
                            &delivery_desc, sizeof(DELIVERY_DESC));
                    }
                }
                --last_desc_index;
            }
        }
        status = OK;
    }

    return status;
}

static USHORT RemoveDuplicateDeliveryDescriptors(
    _in_out_ DELIVERY_DESC* delivery_desc_list, _in_ USHORT num_of_delivery_desc)
{
    USHORT desc_next_index = 0;
    USHORT desc_first_index = 0;

    if(delivery_desc_list != NULL && num_of_delivery_desc > 0 )
    {
        if(delivery_desc_list[0].tag == TERRESTRIAL_DELIVERY_TAG)
        {
            for(desc_first_index = 1; desc_first_index < num_of_delivery_desc;
                desc_first_index++)
            {
                if(delivery_desc_list[desc_next_index].network.terrestrial.frequency !=
                    delivery_desc_list[desc_first_index].network.terrestrial.frequency)
                {
                    memcpy(&delivery_desc_list[desc_next_index+1],
                        &delivery_desc_list[desc_first_index],
                        sizeof(DELIVERY_DESC));
                    desc_next_index++;
                }
            }
            desc_next_index++;
        }
        else if(delivery_desc_list[0].tag == T2_TERRESTRIAL_DELIVERY_TAG)
        {
            for(desc_first_index = 1; desc_first_index < num_of_delivery_desc;
                desc_first_index++)
            {
                if((delivery_desc_list[desc_next_index].network.t2_terrestrial.frequency !=
                    delivery_desc_list[desc_first_index].network.t2_terrestrial.frequency) ||
                    ((delivery_desc_list[desc_next_index].network.t2_terrestrial.frequency ==
                    delivery_desc_list[desc_first_index].network.t2_terrestrial.frequency) &&
                    (delivery_desc_list[desc_next_index].network.t2_terrestrial.plp_id !=
                    delivery_desc_list[desc_first_index].network.t2_terrestrial.plp_id)))
                {
                    memcpy(&delivery_desc_list[desc_next_index+1],
                        &delivery_desc_list[desc_first_index], sizeof(DELIVERY_DESC));
                    desc_next_index++;
                }
            }
            desc_next_index++;
        }
    }
    return (desc_next_index);
}

static STATUS PopulateNITDeliveryList(
    _in_ NETWORK_SEARCH_PARAM  *network_search_param,
    _in_ NETWORK_INFO  *network_info, _in_ BOOLEAN flush,
    _in_ DELIVERY_DESC *delivery_desc_list, _in_ UBYTE tag_to_scan)
{
    STATUS status = ERROR;
    ULONG num_of_del_in_long = 0;
    USHORT network_id = 0;
    USHORT del_index = 0;
    UBYTE num_of_delivery_desc = 0;
    USHORT num_of_uniq_del = 0;

    /* Reset Scan Cache data before starting MFN scan */
    if(flush == TRUE)
    {
        f_scan.ch_count = 0;
        f_scan.desc_count = 0;
    }

    status = ENGAPIStorageGetNetworkId(&network_id);
    if (OK == status)
    {
        status = APIGetNumberOfDeliveryDescriptors(network_id, tag_to_scan,
            &num_of_del_in_long);
        if ((status == OK) && (num_of_del_in_long > 0))
        {
            /* No of delivery descriptors parameter in API APIGetDeliveryDescriptors
               is UBYTE value, so max of 255 deliveries only can be obtained */
            EPGE_DBG(("PopulateNITDeliveryList: No of Terrestrial Delivery in NIT [%d]",
                num_of_del_in_long));
            if ((num_of_del_in_long <= EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS)
                && (num_of_del_in_long <=  ONS_MAX_DELIVERY_DESC_LIST))
            {
                for (del_index = 0; del_index < num_of_del_in_long; del_index++)
                {
                    delivery_desc_list[del_index].tag = tag_to_scan;
                }
                num_of_delivery_desc = (UBYTE)num_of_del_in_long;
                status = APIGetDeliveryDescriptors(network_id, delivery_desc_list,
                    &num_of_delivery_desc);
#ifdef ONS_ENABLE_CONTENT_DBG
                CONTENT_DBG(("PopulateNITDeliveryList: Printing the Delivery List"
                    " obtained from CORE of size [%d] ", num_of_delivery_desc));

                if(tag_to_scan == TERRESTRIAL_DELIVERY_TAG)
                {
                    for (del_index = 0; del_index < num_of_delivery_desc; del_index++)
                    {
                        CONTENT_DBG(("Freq [%d]", delivery_desc_list[del_index].
                            network.terrestrial.frequency));
                    }
                }
                else if(tag_to_scan == T2_TERRESTRIAL_DELIVERY_TAG)
                {
                    for (del_index = 0; del_index < num_of_delivery_desc; del_index++)
                    {
                        CONTENT_DBG(("Freq [%d]", delivery_desc_list[del_index].
                            network.t2_terrestrial.frequency));
                    }
                }
#endif /* ONS_ENABLE_CONTENT_DBG */
                if (status == OK)
                {
                    num_of_uniq_del = CreateUniqueDeliveryDescriptorList(
                        delivery_desc_list, num_of_delivery_desc);
                }
            }
            else
            {
                if (num_of_del_in_long > ONS_MAX_DELIVERY_DESC_LIST)
                    num_of_delivery_desc = ONS_MAX_DELIVERY_DESC_LIST;
                else
                    num_of_delivery_desc = (UBYTE)num_of_del_in_long;

                f_searched_delivery_desc_list = DP_Malloc(
                    sizeof(DELIVERY_DESC)* num_of_delivery_desc);
                if (f_searched_delivery_desc_list != NULL)
                {
                    memset(f_searched_delivery_desc_list, 0,(
                        sizeof(DELIVERY_DESC)* num_of_delivery_desc));
                    for (del_index = 0; del_index < num_of_delivery_desc; del_index++)
                    {
                        f_searched_delivery_desc_list[del_index].tag = tag_to_scan;
                    }
                    status = APIGetDeliveryDescriptors(network_id,
                        f_searched_delivery_desc_list, &num_of_delivery_desc);
#ifdef ONS_ENABLE_CONTENT_DBG
                    CONTENT_DBG(("PopulateNITDeliveryList: Printing the Delivery List"
                        " obtained from CORE of size [%d] ", num_of_delivery_desc));
                    if(tag_to_scan == TERRESTRIAL_DELIVERY_TAG)
                    {
                        for (del_index = 0; del_index < num_of_delivery_desc;
                            del_index++)
                        {
                            CONTENT_DBG(("Freq [%d]",
                                f_searched_delivery_desc_list[del_index].network.
                                terrestrial.frequency));
                        }
                    }
                    else if(tag_to_scan == T2_TERRESTRIAL_DELIVERY_TAG)
                    {
                        for (del_index = 0; del_index < num_of_delivery_desc;
                            del_index++)
                        {
                            CONTENT_DBG(("Freq [%d]",
                                f_searched_delivery_desc_list[del_index].network.
                                t2_terrestrial.frequency));
                        }
                    }
#endif /* ONS_ENABLE_CONTENT_DBG */
                    if(status == OK)
                    {
                        num_of_uniq_del = CreateUniqueDeliveryDescriptorList(
                            f_searched_delivery_desc_list, num_of_delivery_desc);
                        network_search_param->delivery_descriptor_list =
                            f_searched_delivery_desc_list;
                    }
                }
            }
            if ((status == OK) && (num_of_uniq_del > 0))
            {
                network_search_param->delivery_desc_num = num_of_uniq_del;
#ifdef ONS_ENABLE_CONTENT_DBG
                CONTENT_DBG(("PopulateNITDeliveryList: Printing Unique Delivery"
                    "List - Size [%d]", num_of_uniq_del));
                if(tag_to_scan == TERRESTRIAL_DELIVERY_TAG)
                {
                    for (del_index = 0; del_index < num_of_uniq_del; del_index++)
                    {
                        CONTENT_DBG(("Freq [%d]",
                            network_search_param->delivery_descriptor_list[del_index].
                            network.terrestrial.frequency));
                    }
                }
                else if(tag_to_scan == T2_TERRESTRIAL_DELIVERY_TAG)
                {
                    for (del_index = 0; del_index < num_of_uniq_del; del_index++)
                    {
                        CONTENT_DBG(("Freq [%d]",
                            network_search_param->delivery_descriptor_list[del_index].
                            network.t2_terrestrial.frequency));
                    }
                }
#endif /* ONS_ENABLE_CONTENT_DBG */
            }
            else
            {
                network_search_param->delivery_desc_num = 0;
                EPGE_ERROR_DBG(("PopulateNITDeliveryList: Error - status[%d] "
                    "num_of_uniq_del[%d]", status , num_of_uniq_del));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("PopulateNITDeliveryList: Failed to get delivery count"
                "- status[%d] delivery count[%d] ", status, num_of_del_in_long));
        }
    }
    return status;
}

static USHORT AddEPGDelivery(_in_ DELIVERY_DESC_INFO* desc_info, _in_ ULONG mask)
{
    STATUS status = ERROR;
    USHORT desc_index = ONS_INVALID_SLOT_ID;

    EPGE_DBG(("AddEPGDelivery mask = %d", mask));

    status = SDBM_API_AddEPGDelivery(SDBMAdapter_GetHandle(), desc_info, mask,
        &desc_index);

    EPGE_DBG(("AddEPGDelivery returns desc_index = %d, status = %d",
        desc_index, status));
    return desc_index;
}

static void UpdateDeliveryInformation(_in_ SCAN_INFO *scan)
{
    ONS_DELIVERY_BUCKET *bucket = NULL;
    USHORT bucket_index = 0;
    USHORT scan_index = 0;
    ONS_DELIVERY delivery_info = {0};
    STATUS status = OK;
    DELIVERY_DESC_INFO *desc_info = NULL;
    BOOLEAN is_del_matching = FALSE;
    BOOLEAN is_modified_once = FALSE;
    BOOLEAN is_mfn_list_reset = FALSE;
    BOOLEAN is_found_in_mfn = TRUE;
    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_INVALID;

    EPGE_DBG(("UpdateDeliveryInformation: Starting the MFN updation process "));

    /* Find whether the given delivery is present in the scanned list */
    for (scan_index = 0; scan_index < scan->desc_count; scan_index++)
    {
        delivery_type = GetStoredDeliveryType(scan->desc_list[scan_index].
            desc_info.desc.tag);
        bucket = GetEPGDeliveryBucket(delivery_type);

        while (bucket != NULL)
        {
            for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
                bucket_index++)
            {
                if ((GetUsageCount(bucket, bucket_index) > 0) &&
                    (IsAdditionalDelivery(bucket, bucket_index) == FALSE))
                {
                    status = GetDeliveryInfo(bucket, bucket_index, &delivery_info);
                    is_found_in_mfn = IsFoundInMFNScan(bucket, bucket_index);
                    if ((status == OK) && (is_found_in_mfn == FALSE))
                    {
                        is_mfn_list_reset = FALSE;
                        desc_info = &scan->desc_list[scan_index].desc_info;
                        if ((desc_info->srv_ref.transport_stream_id ==
                                delivery_info.ts_id) &&
                            (desc_info->srv_ref.original_network_id ==
                                delivery_info.network_id))
                        {
                            is_del_matching = CheckIfAdditionalDeliveryFoundInScan(
                                scan, scan_index, &delivery_info);
                            if (is_del_matching == FALSE)
                            {
                                /* Reset signal value of all the MFN delivery
                                for the TS and then add the new delivery
                                which make sure that latest found will be
                                at the starting and old delivery will also
                                be present if only one found in latest scan */
                                if (is_mfn_list_reset == FALSE)
                                {
                                    TerRemoveMfnDeliverySignalValue(bucket,
                                        bucket_index);
                                    is_mfn_list_reset = TRUE;
                                }
                                AddEPGDelivery(
                                    &scan->desc_list[scan_index].desc_info, 0x0);
                                scan->desc_list[scan_index].is_added = TRUE;
                                is_modified_once = TRUE;
                            }
                        }
                    }
                    /* After updating proper values reset the signal strength */
                    TerRemoveMfnDeliverySignalValue(bucket, bucket_index);
                }
            }
            bucket = bucket->next_bucket;
        }
    }

    if (is_modified_once == TRUE)
    {
        /* Once all the delivery details are updated commit the changes */
        SDBM_API_WriteCache(SDBMAdapter_GetHandle(), 0, NULL);
    }
    EPGE_DBG(("UpdateDeliveryInformation: MFN updation process completed"));
}

static STATUS SwapBestMFNFreq(_in_ USHORT ts_id, _in_ USHORT nw_id,
    _in_ ULONG frequency, _in_ DELIVERY_TYPE delivery_type)
{
    ONS_DELIVERY_BUCKET *bucket = NULL;
    USHORT bucket_index = 0;
    BOOLEAN is_found = FALSE;
    STATUS status = ERROR;

    EPGE_DBG(("SwapBestMFNFreq: ts_id = %d, nw_id = %d freq = %d, delivery_type = %d",
        ts_id, nw_id, frequency, delivery_type));

    bucket = GetEPGDeliveryBucket(delivery_type);
    while (bucket != NULL)
    {
        for (bucket_index = 0; bucket_index < bucket->delivery_bucket_size;
            bucket_index++)
        {
            if ((GetUsageCount(bucket, bucket_index) > 0 ) &&
                (IsAdditionalDelivery(bucket, bucket_index) == FALSE))
            {
                if (IsTsNwIdMatching(bucket, bucket_index, ts_id, nw_id) == TRUE)
                {
                    /* Found TS */
                    is_found = TRUE;
                    break;
                }
            }
        }

        if (is_found == TRUE)
        {
            break;
        }

        bucket = bucket->next_bucket;
    }

    if (is_found == TRUE)
    {
        /* Frequency Matching or No Next Index - Nothing to do */
        if (IsFreqMatchOrLastInMFN(bucket, bucket_index, frequency) == TRUE)
        {
            status = ERROR;
        }
        else
        {
            TerRemoveMfnDeliverySignalValue(bucket, bucket_index);
            /* Swap the received frequency as best frequency */
            SwapBestMFNFreqInONSDB(bucket, bucket_index, frequency);
            status = OK;
        }
    }
    EPGE_DBG(("SwapBestMFNFreq: returns = %d", status));
    return status;
}

static ONS_DELIVERY_BUCKET* GetEPGDeliveryBucket(_in_ DELIVERY_TYPE delivery_type)
{
    STATUS status = ERROR;
    ONS_DELIVERY_BUCKET *bucket = NULL;

    status = SDBM_API_GetEPGDeliveryBucket(SDBMAdapter_GetHandle(), delivery_type,
        &bucket);

    EPGE_DBG(("GetEPGDeliveryBucket: status [%d]", status));
    return bucket;
}

static USHORT GetMfnNextIndexFromDelivery(_in_ ONS_DELIVERY* delivery_info)
{
    STATUS status = ERROR;
    USHORT next_index = 0;

    status = SDBM_API_GetMfnNextIndexFromDelivery(SDBMAdapter_GetHandle(),
        delivery_info, &next_index);

    EPGE_DBG(("GetMfnNextIndexFromDelivery: status[%d] next_index[%d]",
        status, next_index));
    return next_index;
}

static USHORT GetUsageCount(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index)
{
    USHORT count = 0;

    SDBM_API_GetEPGDeliveryBucketUsageCount(SDBMAdapter_GetHandle(), bucket,
        bucket_index, &count);

    EPGE_DBG(("GetUsageCount: count[%d]", count));
    return count;
}

static BOOLEAN IsFoundInMFNScan(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index)
{
    BOOLEAN is_found = FALSE;

    SDBM_API_IsFoundInMFNScan(SDBMAdapter_GetHandle(), bucket, bucket_index,
        &is_found);

    EPGE_DBG(("IsFoundInMFNScan: is_found[%ld]", is_found));
    return is_found;
}

static STATUS GetDeliveryInfo(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _out_ ONS_DELIVERY* delivery_info)
{
    return SDBM_API_GetEPGDeliveryInfo(SDBMAdapter_GetHandle(), bucket,
        bucket_index, delivery_info);
}

static BOOLEAN IsAdditionalDelivery(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index)
{
    BOOLEAN is_add_delvery = FALSE;

    SDBM_API_IsAdditionalDeliveryInEPGDeliveryBucket(SDBMAdapter_GetHandle(),bucket,
                bucket_index, &is_add_delvery);

    EPGE_DBG(("IsAdditionalDelivery: is_additional_delivery[%ld]",
        is_add_delvery));
    return is_add_delvery;
}

static BOOLEAN IsTsNwIdMatching(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ USHORT ts_id, _in_ USHORT network_id)
{
    BOOLEAN is_matching = FALSE;

    SDBM_API_GetTsNwIdMatchingStatus(SDBMAdapter_GetHandle(), bucket,
        bucket_index, ts_id, network_id, &is_matching);

    EPGE_DBG(("IsTsNwIdMatching: is_matching[%ld]", is_matching));
    return is_matching;
}

static BOOLEAN IsFreqMatchOrLastInMFN(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ ULONG frequency)
{
    BOOLEAN is_matching = FALSE;

    SDBM_API_GetFreqMatchOrLastInMFN(SDBMAdapter_GetHandle(), bucket,
        bucket_index, frequency, &is_matching);

    EPGE_DBG(("IsFreqMatchOrLastInMFN: is_matching[%ld]", is_matching));
    return is_matching;
}

static void SwapBestMFNFreqInONSDB(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ ULONG frequency)
{
    SDBM_API_SwapBestMFNFreq(SDBMAdapter_GetHandle(), bucket, bucket_index,
        frequency);
}

static void TerRemoveMfnDeliverySignalValue(_in_ ONS_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index)
{
    SDBM_API_TerRemoveMfnDeliverySignalValue(SDBMAdapter_GetHandle(),
        bucket, bucket_index);
}

static ONS_DELIVERY_BUCKET* FindDeliveryBucketForSlot(_in_ USHORT slot,
    _in_ DELIVERY_TYPE type, _out_ USHORT* slot_in_bucket_ptr)
{
    STATUS status = ERROR;
    ONS_DELIVERY_BUCKET *bucket = NULL;

    status = SDBM_API_FindDeliveryBucketForSlot(SDBMAdapter_GetHandle(), slot,
        type, &bucket, slot_in_bucket_ptr);

    EPGE_DBG(("FindDeliveryBucketForSlot: status[%d] slot_in_bucket_ptr[%d]",
        status, *slot_in_bucket_ptr));
    return bucket;
}


/* Find if there is any change needed for the TS in the list based on the
   scan results */
static BOOLEAN CheckIfAdditionalDeliveryFoundInScan( _in_ SCAN_INFO *scan,
    _in_ USHORT scan_index, _in_ ONS_DELIVERY *delivery_info)
{
    DELIVERY_DESC_INFO *desc_info = NULL;
    ONS_DELIVERY_BUCKET *bucket = NULL;
    USHORT next_index = ONS_INVALID_SLOT_ID;
    USHORT bucket_index = ONS_INVALID_SLOT_ID;
    BOOLEAN is_all_matching = FALSE;
    USHORT num_of_mfn_del_per_ts = 1; /* Starts with 1 */
    USHORT matching_del_count = 0;
    ONS_DELIVERY next_delviery = {0};

    /*Get the next mfn index*/
    next_index = GetMfnNextIndexFromDelivery(delivery_info);
    while (next_index != ONS_INVALID_SLOT_ID)
    {
        num_of_mfn_del_per_ts++;
        bucket = FindDeliveryBucketForSlot(next_index, delivery_info->type,
            &bucket_index);
        if (bucket != NULL)
        {
            GetDeliveryInfo(bucket, bucket_index, &next_delviery);
            next_index = GetMfnNextIndexFromDelivery(&next_delviery);
        }
    }

    while (scan_index < scan->desc_count)
    {
        desc_info = &scan->desc_list[scan_index].desc_info;

        if ((desc_info->srv_ref.transport_stream_id == delivery_info->ts_id) &&
            (desc_info->srv_ref.original_network_id == delivery_info->network_id))
        {
            next_delviery = *delivery_info;
            /*Check whether the delivery is matching*/
            do {
                if (IsDeliveryMatching(desc_info, next_delviery) == TRUE)
                {
                    matching_del_count++;
                    break;
                }

                next_index = GetMfnNextIndexFromDelivery(&next_delviery);
                bucket = FindDeliveryBucketForSlot(next_index, delivery_info->type,
                    &bucket_index);

                if (bucket != NULL)
                {
                    GetDeliveryInfo(bucket, bucket_index, &next_delviery);
                }
            } while (bucket != NULL);

            if (matching_del_count == num_of_mfn_del_per_ts)
            {
                EPGE_DBG(("CheckIfAdditionalDeliveryFoundInScan: Delivery Matches"));
                is_all_matching = TRUE;
            }
        }
        scan_index++;
    }

    return is_all_matching;
}

static BOOLEAN IsDeliveryMatching(_in_ DELIVERY_DESC_INFO* desc_info,
    _in_ ONS_DELIVERY next_delviery)
{
    BOOLEAN is_del_matching = FALSE;

    EPGE_DBG(("IsDeliveryMatching desc info tag = %d", desc_info->desc.tag));
    switch (desc_info->desc.tag)
    {
        case TERRESTRIAL_DELIVERY_TAG:
        {
            if ((desc_info->desc.network.terrestrial.frequency ==
                    next_delviery.delivery.ter.frequency) &&
                (desc_info->signal_quality ==
                    next_delviery.delivery.ter.signal_quality) &&
                (desc_info->signal_strength ==
                    next_delviery.delivery.ter.signal_strength))
            {
                is_del_matching = TRUE;
            }
            break;
        }

        case T2_TERRESTRIAL_DELIVERY_TAG:
        {
            if ((desc_info->desc.network.t2_terrestrial.frequency ==
                    next_delviery.delivery.ter2.frequency) &&
                (desc_info->signal_quality ==
                    next_delviery.delivery.ter2.signal_quality) &&
                (desc_info->signal_strength ==
                    next_delviery.delivery.ter2.signal_strength))
            {
                is_del_matching = TRUE;
            }
            break;
        }

        case ISDBTb_DELIVERY_TAG:
        {
            if ((desc_info->desc.network.isdb_tb_delivery.frequency ==
                    next_delviery.delivery.isdbt.frequency) &&
                (desc_info->signal_quality ==
                    next_delviery.delivery.isdbt.signal_quality) &&
                (desc_info->signal_strength ==
                    next_delviery.delivery.isdbt.signal_strength))
            {
                is_del_matching = TRUE;
            }
            break;
        }

        default:
            EPGE_ERROR_DBG(("IsDeliveryMatching: Invalid descriptor tag [%d]",
                desc_info->desc.tag));
            break;
    }
    EPGE_DBG(("IsDeliveryMatching returns = %d", is_del_matching));
    return is_del_matching;
}

static void CheckAdditionalDelivery(_in_ LOCATOR *loc,
    _in_ ONS_SERVICE_INFO *epg_svc_info)
{
    SCAN_INFO *scan = NULL;
    USHORT del_index = ONS_INVALID_SLOT_ID;
    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_INVALID;
    DELIVERY_DESC_INFO *desc_info = NULL;

    delivery_type = GetStoredDeliveryType(epg_svc_info->desc_info.desc.tag);

    if(IsTerrestrial(delivery_type) == TRUE)
    {
        desc_info = &epg_svc_info->desc_info;
        /* Only Terrestrial Services Support MFN */
        scan = ONSIM_GetScannedServiceContainer();

        /* Locator will contain the scan service list index, with the
           service list index, find the service in the scan list and the
           service entry will contain the delivery index, use this
           delivery index to start searching for additional delivery
           Reason: Only the first found delivery entry will have the services
           added to the list and all other services in additional delivery will
           be considered as duplicate and will be ignored */
        del_index = scan->ch_list[loc->extra_info.cache_info.cache_index].desc_index;

        /* Check if already added to the list, if added, there is no need to
           check for additional deliveries */
        if (scan->desc_list[del_index].is_added == FALSE)
        {
            scan->desc_list[del_index].is_added = TRUE;

            /* Start adding addtional delivery from the found index + 1 as this
               index will be already added as part of service addition */
            del_index++;

            /* Find the delivery with the same TS Ref in the list */
            for (; del_index < scan->desc_count; del_index++)
            {
                if ((desc_info->srv_ref.transport_stream_id ==
                    scan->desc_list[del_index].desc_info.srv_ref.transport_stream_id) &&
                (desc_info->srv_ref.original_network_id ==
                    scan->desc_list[del_index].desc_info.srv_ref.original_network_id))
                {
                    if ( ( (delivery_type == DELIVERY_TYPE_TERRESTRIAL) &&
                        (scan->desc_list[del_index].desc_info.desc.tag ==
                            TERRESTRIAL_DELIVERY_TAG) )
                        || ((delivery_type == DELIVERY_TYPE_TERRESTRIAL2) &&
                        (scan->desc_list[del_index].desc_info.desc.tag ==
                            T2_TERRESTRIAL_DELIVERY_TAG) )
                        || ((delivery_type == DELIVERY_TYPE_ISDB_TERRESTRIAL) &&
                        (scan->desc_list[del_index].desc_info.desc.tag ==
                            ISDBTb_DELIVERY_TAG)))
                    {
                        AddEPGDelivery(&scan->desc_list[del_index].desc_info, 0x0);
                        scan->desc_list[del_index].is_added = TRUE;
                    }
                }
            }
        }
    }
}

static BOOLEAN IsTerrestrial(_in_ DELIVERY_TYPE delivery_type)
{
    BOOLEAN is_terrestrial = FALSE;

    if( (delivery_type == DELIVERY_TYPE_TERRESTRIAL) || (delivery_type == DELIVERY_TYPE_TERRESTRIAL2) ||
        (delivery_type == DELIVERY_TYPE_ISDB_TERRESTRIAL) )
    {
        is_terrestrial = TRUE;
    }
    return is_terrestrial;
}

#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

void ONSIM_GetNetworkInfo(USHORT *network_id, USHORT *num_network_ts)
{
    *network_id = f_current_network_info.network_config.network_id;
    *num_network_ts = f_current_network_info.network_config.num_network_ts;
}

#ifdef FEATURE_TERRESTRIAL_SUPPORT
/* Build the terrestrial delivery descriptor list from the terrestrial network
 * information */
STATUS ONSIM_BuildTerrestrialDeliveryList(_in_ TERRESTRIAL_NETWORK_INFO *ter_nw_info,
    _out_ NETWORK_SEARCH_PARAM *search_param, _in_ UBYTE tag_to_scan)
{
    DELIVERY_DESC      *delivery_list   =   NULL;
    ULONG               freq            =   0;
    USHORT              delivery_index  =   0;
    USHORT              trans_index     =   0;
    USHORT              constel_index   =   0;
    USHORT              code_high_index =   0;
    USHORT              guard_index     =   0;
    STATUS				status			= ERROR;

    if(ter_nw_info != NULL && search_param != NULL)
    {
        delivery_list = search_param->delivery_descriptor_list;
        search_param->delivery_desc_num = 0;

        freq = ter_nw_info->start_freq;
        while (freq <= ter_nw_info->end_freq)
        {
            code_high_index = 0;
            while (code_high_index < EPGE_MAX_NUM_CODE_RATE)
            {
                if (ter_nw_info->code_rate_high[code_high_index] ==
                    NETWORK_PARAM_INVALID)
                {
                    break;
                }

                guard_index = 0;
                while (guard_index < EPGE_MAX_NUM_GUARD_INTERVAL)
                {
                    if (ter_nw_info->guard_interval[guard_index] ==
                        NETWORK_PARAM_INVALID)
                    {
                        break;
                    }

                    constel_index = 0;
                    while (constel_index < EPGE_MAX_NUM_CONSTELLATION)
                    {
                        if (ter_nw_info->constellation[constel_index] ==
                            NETWORK_PARAM_INVALID)
                        {
                            break;
                        }

                        trans_index = 0;
                        while (trans_index < EPGE_MAX_NUM_TRANS_MODE)
                        {
                            if (ter_nw_info->trans_mode[trans_index] ==
                                NETWORK_PARAM_INVALID)
                            {
                                break;
                            }

                            if (delivery_index ==
                                EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS)
                            {
                                /* Make all the parameters to exceed the limit
                                 * so that all exits loop */
                                trans_index = EPGE_MAX_NUM_TRANS_MODE;
                                constel_index = EPGE_MAX_NUM_CONSTELLATION;
                                guard_index = EPGE_MAX_NUM_GUARD_INTERVAL;
                                code_high_index = EPGE_MAX_NUM_CODE_RATE;
                                freq = ter_nw_info->end_freq +
                                    ter_nw_info->step_freq; /* invalid range */
                                EPGE_DBG(("ONSIM_BuildTerrestrialDeliveryList: "
                                    "Dynamic Delivery list reached max [%d] ",
                                    delivery_index));
                                break;
                            }
                            if(tag_to_scan == T2_TERRESTRIAL_DELIVERY_TAG)
                            {
                                delivery_list[delivery_index].tag =
                                    T2_TERRESTRIAL_DELIVERY_TAG;
                                delivery_list[delivery_index].network.
                                    t2_terrestrial.frequency = freq;
                                delivery_list[delivery_index].network.
                                    t2_terrestrial.plp_id = DVBT2_PLP_ID_UNKNOWN;
                                delivery_list[delivery_index].network.
                                    t2_terrestrial.siso_miso = DVB_IO_AUTO;
                                delivery_list[delivery_index].network.
                                    t2_terrestrial.guard_interval =
                                        ter_nw_info->guard_interval[guard_index];
                                delivery_list[delivery_index].network.t2_terrestrial.
                                    transmission_mode = ter_nw_info->trans_mode[trans_index];

                                /* Mulitple Parameters are not supported for following */
                                delivery_list[delivery_index].network.
                                    t2_terrestrial.bandwidth = ter_nw_info->bandwidth[0];
                                delivery_list[delivery_index].network.
                                    t2_terrestrial.other_frequency_flag =
                                                ter_nw_info->other_freq_flag[0];

                                CONTENT_DBG(("[%3d] Freq[%d] Guard[0x%x] Tans[0x%x] \n",
                                    delivery_index,
                                    delivery_list[delivery_index].network.t2_terrestrial.frequency,
                                    delivery_list[delivery_index].network.t2_terrestrial.guard_interval,
                                    delivery_list[delivery_index].network.t2_terrestrial.transmission_mode));
                            }
                            else
                            {
                                delivery_list[delivery_index].tag =
                                    TERRESTRIAL_DELIVERY_TAG;
                                delivery_list[delivery_index].network.terrestrial.frequency =
                                    freq;
                                delivery_list[delivery_index].network.
                                    terrestrial.code_rate_hi =
                                        ter_nw_info->code_rate_high[code_high_index];
                                delivery_list[delivery_index].network.terrestrial.
                                    constellation = ter_nw_info->constellation[constel_index];
                                delivery_list[delivery_index].network.terrestrial.
                                    guard_interval = ter_nw_info->guard_interval[guard_index];
                                delivery_list[delivery_index].network.terrestrial.
                                    transmission_mode = ter_nw_info->trans_mode[trans_index];
                                /* Mulitple Parameters are not supported for following */
                                delivery_list[delivery_index].network.terrestrial.
                                    bandwidth = ter_nw_info->bandwidth[0];
                                delivery_list[delivery_index].network.terrestrial.
                                    hierarchy_info = ter_nw_info->hierarchy[0];
                                delivery_list[delivery_index].network.terrestrial.
                                    code_rate_lo = ter_nw_info->code_rate_low[0];
                                delivery_list[delivery_index].network.terrestrial.
                                    other_frequency_flag = ter_nw_info->other_freq_flag[0];

                                CONTENT_DBG(("[%3d] Freq[%d] Code[0x%x] Cons[0x%x] Guard[0x%x] Tans[0x%x] \n",
                                    delivery_index,
                                    delivery_list[delivery_index].network.terrestrial.frequency,
                                    delivery_list[delivery_index].network.terrestrial.code_rate_hi,
                                    delivery_list[delivery_index].network.terrestrial.constellation,
                                    delivery_list[delivery_index].network.terrestrial.guard_interval,
                                    delivery_list[delivery_index].network.terrestrial.transmission_mode));
                            }

                            delivery_index++;
                            trans_index++;
                        }

                        constel_index++;
                    }

                    guard_index++;
                }

                code_high_index++;
            }

            if (ter_nw_info->step_freq == 0)
            {
                /* Single Frequency */
                break;
            }
            freq += ter_nw_info->step_freq;
        }

        search_param->delivery_desc_num = delivery_index;
        status = OK;
    }
    return status;
}

/*This will form the ISDB terrestrial delivery descriptor list from the network
 *information passed by application*/
STATUS ONSIM_BuildIsdbTerrestrialDeliveryList(
    _in_ ISDB_TERRESTRIAL_NETWORK_INFO* isdb_ter_nw_info,
    _out_ NETWORK_SEARCH_PARAM *search_param)
{
    DELIVERY_DESC *delivery_list = NULL;
    ULONG freq = 0;
    USHORT delivery_index = 0;
    USHORT trans_index = 0;
    USHORT guard_index = 0;
    STATUS status = ERROR;

    if(isdb_ter_nw_info != NULL && search_param != NULL)
    {
        delivery_list = search_param->delivery_descriptor_list;
        search_param->delivery_desc_num = 0;

        freq = isdb_ter_nw_info->start_freq;
        while (freq <= isdb_ter_nw_info->end_freq)
        {
            guard_index = 0;
            while (guard_index < EPGE_MAX_NUM_GUARD_INTERVAL)
            {
                if (isdb_ter_nw_info->guard_interval[guard_index] ==
                    NETWORK_PARAM_INVALID)
                {
                    break;
                }
                trans_index = 0;
                while (trans_index < EPGE_MAX_NUM_TRANS_MODE)
                {
                    if (isdb_ter_nw_info->trans_mode[trans_index] ==
                        NETWORK_PARAM_INVALID)
                    {
                        break;
                    }
                    if (delivery_index == EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS)
                    {
                        /* Make all the parameters to exceed the limit so that
                         * all exits loop */
                        trans_index = EPGE_MAX_NUM_TRANS_MODE;
                        guard_index = EPGE_MAX_NUM_GUARD_INTERVAL;
                        freq = isdb_ter_nw_info->end_freq +
                            isdb_ter_nw_info->step_freq; /* invalid range */
                        EPGE_DBG(("ONSIM_BuildIsdbtTerrestrialDeliveryList: "
                            "Dynamic Delivery list reached max [%d] ",
                            delivery_index));
                        break;
                    }
                    delivery_list[delivery_index].tag = ISDBTb_DELIVERY_TAG;
                    delivery_list[delivery_index].network.isdb_tb_delivery.
                            frequency = freq;
                    delivery_list[delivery_index].network.isdb_tb_delivery.
                        guard_interval = isdb_ter_nw_info->guard_interval[guard_index];
                    delivery_list[delivery_index].network.isdb_tb_delivery.
                        transmission_mode = isdb_ter_nw_info->trans_mode[trans_index];

                    CONTENT_DBG(("[%3d] Freq[%d] Guard[0x%x] Tans[0x%x] \n",
                        delivery_index,
                        delivery_list[delivery_index].network.isdb_tb_delivery.frequency,
                        delivery_list[delivery_index].network.isdb_tb_delivery.guard_interval,
                        delivery_list[delivery_index].network.isdb_tb_delivery.transmission_mode));

                    delivery_index++;

                    trans_index++;
                }
                guard_index++;
            }
            if (isdb_ter_nw_info->step_freq == 0)
            {
                /* Single Frequency */
                break;
            }
            freq += isdb_ter_nw_info->step_freq;
        }
        search_param->delivery_desc_num = delivery_index;
        status = OK;
    }
    return status;
}
#endif /* FEATURE_TERRESTRIAL_SUPPORT */


