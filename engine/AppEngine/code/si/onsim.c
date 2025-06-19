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

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apiinit.h"
#include "api_eve.h"
#include "apiofs.h"
#include "apidld.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apimodem.h"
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
#include "transportstream.h"
#include "istorage.h"
#include "favourites.h"
#include "blocked.h"
#include "onsim.h"
#include "networksearch.h"
#include "cablescan.h"
#include "autofav.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "stream.h"
#include "onstore_new.h"
#include "system.h"
#include "eitschscanstore.h"
#include "streamstate.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "sdbmadapter.h"
#include "switchback.h"
#include "clientdef.h"

#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
#include "tpsvcaquisition.h"
#endif

/*For Logger*/
#include "applog.h"

#include "sdbm.h"

/*Macros*/
/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_ONSIM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef ONS_ENABLE_DEBUG_ASSERT
#define EPGE_ASSERT (((STORED_SERVICE_INFO*)0)->checksum++)
#else
#define EPGE_ASSERT
#endif /* ONS_ENABLE_DEBUG_ASSERT */

#define PRINT_SCANNED_LIST()
#define CONTENT_DBG(x)

#define SERVICE_LIST_ENTRY_SIZE    (0x03)
#define ONS_MAX_DELIVERY_DESC_LIST (255)

#ifndef SERVICE_INDEX
/*Macro to extract the service index only. This macro extracts the service index
 *from the cache index by extracting the bits from 0-14*/
#define SERVICE_INDEX(__CACHEIDX__) (__CACHEIDX__ & 0x7FFF)
#endif

#ifndef BITS_PER_BYTE
#define BITS_PER_BYTE (8)
#endif

/* Search Related */
static SCAN_INFO f_scan;

static SATELLITE_NETWORK_INFO f_current_network_info = {{{{0}}}} ;
#ifdef FEATURE_SATELLITE_SUPPORT
static USHORT f_search_ts_id  = 0 ;
#endif /* FEATURE_SATELLITE_SUPPORT */
static CLIENT_NETWORK_INFO f_client_net_info;
static NETWORK_CONFIG f_net_config;

/* This desc list is used if no of delivery descriptor is greater than
   EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS */
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static DELIVERY_DESC* f_searched_delivery_desc_list   = NULL;
#endif

/* ----------------------------------------------------------------------------*/
/******************************* Static Function Prototypes  *******************/
/* ----------------------------------------------------------------------------*/

static void UpdateFTANITTable(void);

static STATUS GetExtendedServiceInfo(_in_ LOCATOR *serv_loc,
    _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info);

static STATUS GetOnsInfoFromList(_in_ LOCATOR * loc, _in_ ONS_SERVICE_INFO *ons_info);

#ifdef FEATURE_SATELLITE_SUPPORT
static USHORT GenerateSingleScanTSID(_in_ DELIVERY_DESC *tuning_data);

static STATUS NewSatelliteTsFound(_in_ DELIVERY_DESC *desc,
    _in_ NETWORK_SEARCH_SCAN_TYPE scan_type);

static BOOLEAN IsTransportStreamStored(_in_ DELIVERY_DESC *tuning_data,
    _out_ USHORT *found_ts_id);

static BOOLEAN IsExcludeScannedServices(_in_ USHORT scanned_network_id);

static USHORT GetTotalDeliveryCount(_in_ ULONG count_mask);
#endif /* FEATURE_SATELLITE_SUPPORT */

static void GetScanServiceAtIndex(_in_ USHORT service_index,
    _out_ ONS_SERVICE_INFO *ons_info);

static BOOLEAN CheckIfServicePresentInScanList(_in_ SERVICE_REF *srv_ref);

static BOOLEAN CheckIfFilterMatches(_in_ DVB_CHANNEL_INFO *dvb_info,
    _in_ NETWORK_SEARCH_PARAM *search_param);

static BOOLEAN CheckIfServiceTypeMatches(_in_ ULONG service_type,
    _in_ ULONG service_type_mask);

static BOOLEAN CheckIfCATypeMatches(_in_ UBYTE ca_type,_in_ ULONG ca_type_mask);

static STATUS AcquireSearchFilterList(_in_ SCAN_INFO *scan,
    _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
    _in_ DVB_SERVICE_FILTER *srv_filter, _out_ UBYTE* filter_list_index);

static STATUS  CreateSearchServiceList(_in_ SCAN_INFO *scan,
    _in_ USHORT user_list_type, _in_ DVB_SERVICE_FILTER* svc_filter,
    _out_ ULONG *list_size);

static void DestroySearchServiceList(_in_ SCAN_INFO *scan,
    _in_ USHORT user_list_type, _in_ DVB_SERVICE_FILTER* srv_filter);

static STATUS PopulateSearchFilterList(_in_ SCAN_INFO *scan,
    _in_ UBYTE filter_index);

static STATUS CopyUniqueServices(_in_ LOCATOR *locator,
    _in_ ONS_SERVICE_INFO *epg_svc_info);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static STATUS CopyServicesToONS(
    _in_ FILTERED_ONS_SEARCH_LIST *filterd_ons_search_list, _in_ USHORT copy_type,
    _out_ USHORT *copied_services );

static void GetSatelliteIdFromChannelNumber(_in_ USHORT channel_num,
    _out_ UBYTE* satellite_id);

/* Process the search string based on the Service Filter */
static BOOLEAN ProcessOnsSearchString(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _in_ EPG_SERVICE_LIST_FILTER *filter);

static BOOLEAN ProcessOnsSearchStringWithSlot(_in_ EPG_SERVICE_LIST_FILTER *filter,
    _in_ USHORT slot);

static BOOLEAN ProcessService(_in_ SERVICE_REF *service_ref,
                            _in_ SERVICE_TYPE service_type,
                            _in_ SERVICE_CHANNEL_NUM pseudo_ch,
                            _in_ EPG_SERVICE_LIST_FILTER *filter,
                            _in_ SERV_INFO *serv_info);

static BOOLEAN ProcessServiceGenre(_in_ USHORT slot,
    _in_ DVB_SERVICE_GENRE_INFO *service_genre_info);
#endif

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

static void TerRemoveMfnDeliverySignalValue(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index);

static USHORT AddEPGDelivery(_in_ DELIVERY_DESC_INFO* desc_info, _in_ ULONG mask);

static void UpdateDeliveryInformation(_in_ SCAN_INFO *scan);

static STATUS SwapBestMFNFreq(_in_ USHORT ts_id, _in_ USHORT nw_id,
    _in_ ULONG frequency, _in_ DELIVERY_TYPE delivery_type);

static USHORT GetMfnNextIndexFromDelivery(_in_ SDBM_DELIVERY* delivery_info);

static SDBM_DELIVERY_BUCKET* GetEPGDeliveryBucket(_in_ DELIVERY_TYPE delivery_type);

static USHORT GetUsageCount(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index);

static BOOLEAN IsFoundInMFNScan(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index);

static STATUS GetDeliveryInfo(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _out_ SDBM_DELIVERY* delivery_info);

static BOOLEAN IsAdditionalDelivery(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index);

static BOOLEAN IsTsNwIdMatching(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ USHORT ts_id, _in_ USHORT network_id);

static BOOLEAN IsFreqMatchOrLastInMFN(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ ULONG frequency);

static void SwapBestMFNFreqInONSDB(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ ULONG frequency);

static SDBM_DELIVERY_BUCKET* FindDeliveryBucketForSlot(_in_ USHORT slot,
    _in_ DELIVERY_TYPE type, _out_ USHORT* slot_in_bucket_ptr);

static BOOLEAN CheckIfAdditionalDeliveryFoundInScan( _in_ SCAN_INFO *scan,
    _in_ USHORT scan_index, _in_ SDBM_DELIVERY *delivery_info);

static BOOLEAN IsDeliveryMatching(_in_ DELIVERY_DESC_INFO* desc_info,
    _in_ SDBM_DELIVERY next_delviery);

static void CheckAdditionalDelivery(_in_ LOCATOR *loc,
    _in_ ONS_SERVICE_INFO *epg_svc_info);
#endif

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static void RefreshServiceListDatabase(void);
#endif

/*Method compares the input param country with client define value
(CLIENT_SATELLITE_IDS_BY_COUNTRY) And if the match finds then it fills the
network information data based on input param client_index and returns to caller.*/
static STATUS GetClientNetworkInfoByCountry(_in_ COUNTRY_CODE country,
    _in_ USHORT client_index, _out_ CLIENT_NETWORK_INFO *info);

/*Function fills NETWORK_CONFIG information from input param data.*/
static void GetNetworkConfigInfo(_in_ CLIENT_NETWORK_INFO *data,
    _out_ NETWORK_CONFIG *net_config);

static void GetEPGServiceFilterFromDVBServiceListFilter(
    _in_ DVB_SERVICE_FILTER * dvb_serv_filter,
    _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE ons_user_list_type,
    _out_ EPG_SERVICE_LIST_FILTER * epg_serv_filter);

static STATUS GetONServiceNameBySlot(_in_ USHORT slot, _out_ UBYTE *srv_name,
    _in_out_ USHORT *name_len);

static USHORT GetSlotIndexFromChannelNumber(_in_ USHORT pseudo_channel_num,
    _in_ BOOLEAN find_nearest_serv);

static BOOLEAN CheckIfServiceLocatorIsInTable(_in_ LOCATOR *locator,
    _out_ USHORT *slot);

static USHORT GetPseudoChannelNumberAtSlotIndex(_in_ USHORT slot);

static STATUS GetServiceLocatorAtSlot(_in_ USHORT slot,
    _out_ LOCATOR *service_locator);

static STATUS GetServiceWithChannelNumber(_in_ USHORT channel_num,
    _out_ ONS_SERVICE_INFO *ons_info, _in_ BOOLEAN find_nearest_serv);

static STATUS AddServiceAtStoredFilteredList(_in_ LOCATOR* loc,
    _in_ USHORT svc_index, _in_ EPG_SERVICE_LIST_FILTER* svc_filter);

static DELIVERY_TYPE GetStoredDeliveryType(_in_ UBYTE delivery_tag);

/*************************** MODULE INITIALIZATION ***************************/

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
    status = SDBM_API_InitDB(SDBMAdapter_GetHandle(), SDBM_ONSDB);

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

/********** External Functions Definition ***********/

/* Get the cached service list */
STATUS ENGAPIOnSimGetServiceAtIndex (_in_ USHORT index_stored,
    _in_ USHORT list_type, _in_ DVB_SERVICE_FILTER *svc_filter,
    _in_ USHORT user_list_type, _out_ LOCATOR *locator)
{
    EPG_SERVICE_LIST_FILTER epg_svc_filter = {0};
    ONS_SERVICE_INFO ons_info = {{{0}}};
    SERVICE_TYPE serv_type = 0;

    STATUS status = ERROR;
    USHORT slot = ONS_INVALID_SLOT_ID;
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;
    BOOLEAN is_valid_service = TRUE;

    EPGE_ENTRY_DBG(("ENGAPIOnSimGetServiceAtIndex"));
    EPGE_DBG(("ENGAPIOnSimGetServiceAtIndex: Called with "
        "user_list_type [%d], list_type [%d], at index [%d] ",
        user_list_type,list_type,index_stored));

    if ((locator != NULL) && (svc_filter != NULL))
    {
        if(list_type == OTHER_NETWORK_SERVICES_LIST_TYPE_STORED)
        {
            /*convert dvb filter to epg service list filter*/
            GetEPGServiceFilterFromDVBServiceListFilter(svc_filter, user_list_type, &epg_svc_filter);
            status = ONSTORE_GetSlotFromFilterList (index_stored, &epg_svc_filter,
                &slot);

            if(status == OK)
            {
                status = GetServiceLocatorAtSlot(slot, locator);
            }
            ENGAPIOnSimGetServiceType(locator, &serv_type);
        }
        else if(list_type == OTHER_NETWORK_SERVICES_LIST_TYPE_SEARCH)
        {
            status = AcquireSearchFilterList(&f_scan, user_list_type, svc_filter,
                &filter_list_index);

            if ((status == OK) &&
                (f_scan.filter_list[filter_list_index].in_use == TRUE))
            {
                GetScanServiceAtIndex(
                    SERVICE_INDEX(f_scan.filter_list[filter_list_index].
                        mark_cache_index[index_stored]), &ons_info);

                locator->extra_info.cache_info.cache_type =
                    LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH;
                locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
                locator->extra_info.cache_info.cache_index = SERVICE_INDEX(
                    f_scan.filter_list[filter_list_index].mark_cache_index[index_stored]);

                locator->loc.srv_ref = ons_info.epg_svc_info.serv_locator.loc.srv_ref;
            }
        }

        if(status == OK)
        {
            if(user_list_type == OTHER_NETWORK_SERVICE_USER_LIST_TYPE_AUTO)
            {
                if((locator->loc.srv_ref.transport_stream_id == 0) &&
                   (locator->loc.srv_ref.original_network_id == 0) &&
                   (locator->loc.srv_ref.service_id == 0))
                {
                    EPGE_ERROR_DBG(("ENGAPIOnSimGetServiceAtIndex: "
                        "Invalid service info"));
                    is_valid_service = FALSE;
                }
                else
                {
                    is_valid_service = TRUE;
                }
            }

            if(is_valid_service == TRUE)
            {
                if(((svc_filter->filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_TYPE) ==
                    DVB_SERVICE_FILTER_MASK_SERVICE_TYPE ) &&
                    (list_type == OTHER_NETWORK_SERVICES_LIST_TYPE_STORED))
                {
                    is_valid_service = CheckIfServiceTypeMatches(serv_type,
                           svc_filter->serv_type_mask);
                }
            }

            if(is_valid_service == TRUE)
            {
                locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
            }
        }

        EPGE_DBG(("ENGAPIOnSimGetServiceAtIndex: ServiceRef: [%d, %d, %d]",
            locator->loc.srv_ref.service_id, locator->loc.srv_ref.transport_stream_id,
            locator->loc.srv_ref.original_network_id));
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimGetServiceAtIndex"));
    return status;
}

STATUS ENGAPIOnSimCreateServiceListCache(_in_ USHORT list_type,
    _in_ DVB_SERVICE_FILTER *srv_filter, _in_ USHORT user_list_type,
    _out_ ULONG *list_size)
{
    EPG_SERVICE_LIST_FILTER epg_svc_list_filter = {0};
    STATUS status = ERROR;
    USHORT max_srch_lists = EPGE_MAX_ONS_SEARCH_SERVICE_LISTS_SUPPORTED;

    EPGE_ENTRY_DBG(("ENGAPIOnSimCreateServiceListCache"));
    EPGE_DBG(("ENGAPIOnSimCreateServiceListCache: User List Type [%d], List Type [%d]",
        user_list_type,list_type));

    if (srv_filter != NULL)
    {
        GetEPGServiceFilterFromDVBServiceListFilter(srv_filter,
            user_list_type, &epg_svc_list_filter);

        if (list_type == OTHER_NETWORK_SERVICES_LIST_TYPE_STORED)
        {
            status = ONSTORE_CreateStoredServiceList(&epg_svc_list_filter,
                list_size);
        }
        else if (list_type == OTHER_NETWORK_SERVICES_LIST_TYPE_SEARCH)
        {
            /* This is a restriction that with the legacy impl destroy
               list is not supported, so more than one list should not
               be configured. If search lists are configured more thatn one,
               then this legacy API should not be called */
            if (max_srch_lists == 1)
            {
                /* HACK for Legacy EPGs - Destroy the list before creating
                   new search list */
                f_scan.filter_list[0].in_use = FALSE;
                status = CreateSearchServiceList(&f_scan, user_list_type,
                    srv_filter, list_size);
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIOnSimCreateServiceListCache: "
                "Invalid list type = [%d]", list_type));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimCreateServiceListCache"));
    return status;
}


/* Destroy the cached service list */
STATUS ENGAPIOnSimDestroyServiceListCache(_in_ USHORT list_type,
    _in_ DVB_SERVICE_FILTER *srv_filter, _in_ USHORT user_list_type)
{
    EPG_SERVICE_LIST_FILTER epg_serv_filter = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimDestroyServiceListCache"));
    EPGE_DBG(("ENGAPIOnSimDestroyServiceListCache: Parameter: "
        "list_type = [%d] srv_filter = [%p] user_list_type = [%d]",
        list_type, srv_filter, user_list_type));

    if (srv_filter != NULL)
    {
        if (list_type == OTHER_NETWORK_SERVICES_LIST_TYPE_STORED)
        {
            GetEPGServiceFilterFromDVBServiceListFilter(srv_filter, user_list_type,
                &epg_serv_filter);
            status = ONSTORE_DestroyStoredServiceList(&epg_serv_filter, user_list_type);
        }
        else if (list_type == OTHER_NETWORK_SERVICES_LIST_TYPE_SEARCH)
        {
            DestroySearchServiceList(&f_scan, user_list_type, srv_filter);
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIOnSimDestroyServiceListCache: Invalid "
                "list type = [%d]", list_type));
        }
    }

    EPGE_DBG(("ENGAPIOnSimDestroyServiceListCache status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIOnSimDestroyServiceListCache"));
    return status;
}

/* Gets the Service type defined in the DVB specification */
STATUS ENGAPIOnSimGetServiceType(_in_ LOCATOR *serv_loc,
    _out_ SERVICE_TYPE *service_type)
{
    STATUS status = ERROR;
    ONS_SERVICE_INFO ons_info = {{{0}}};

    EPGE_ENTRY_DBG(("ENGAPIOnSimGetServiceType"));

    if((serv_loc != NULL) && (service_type != NULL))
    {
        status = GetOnsInfoFromList(serv_loc, &ons_info);
    }

    if(status == OK)
    {
        *service_type = ons_info.epg_svc_info.serv_type;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOnSimGetServiceType: "
            "Invalid other Network Service information retrieved"));
    }

    EPGE_DBG(("ENGAPIOnSimGetServiceType: status[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIOnSimGetServiceType"));
    return status;
}

STATUS ENGAPIOnSimGetOtherNetworkServiceInfo(_in_ LOCATOR *serv_loc,
    _out_ ONS_SERVICE_INFO *ons_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimGetOtherNetworkServiceInfo"));
    if( (serv_loc != NULL) && (ons_info != NULL) )
    {
        status = GetOnsInfoFromList(serv_loc, ons_info);
    }
    EPGE_DBG(("ENGAPIOnSimGetOtherNetworkServiceInfo: status= %d",status));
    EPGE_EXIT_DBG(("ENGAPIOnSimGetOtherNetworkServiceInfo"));
    return status;
}

/* Gets the Service info */
STATUS ENGAPIOnSimGetServiceInfo(_in_ LOCATOR *serv_loc,
    _out_ DVB_SERVICE_INFO *service_info)
{
    DVB_SERVICE_GENRE_INFO *genre_info = NULL;
    EPG_SERVICE_INFO *epg_svc_info = NULL;
    ONS_SERVICE_INFO ons_info = {{{0}}};

    USHORT genre_index = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimGetServiceInfo"));

    if( (serv_loc != NULL) && (service_info != NULL) )
    {
        status = GetOnsInfoFromList(serv_loc, &ons_info);
    }

    if(status == OK)
    {
        epg_svc_info = &ons_info.epg_svc_info;
        if (LOCATOR_CACHE_TYPE_DVB_FTA_STORED ==
            serv_loc->extra_info.cache_info.cache_type)
        {
            /* Get the pseudo channel number from PCN Map Table */
            service_info->pseudo_ch = GetPseudoChannelNumberAtSlotIndex(
                (USHORT)(serv_loc->extra_info.cache_info.cache_index));
        }
        else
        {
            service_info->pseudo_ch = (USHORT)
                (serv_loc->extra_info.cache_info.cache_index);
        }
        service_info->serv_type = epg_svc_info->serv_type;
        service_info->serv_ref = epg_svc_info->serv_locator.loc.srv_ref;
        service_info->serv_info.eitpf_flag = epg_svc_info->serv_info.eitpf_flag;
        service_info->serv_info.eitsc_flag = epg_svc_info->serv_info.eitsc_flag;
        service_info->serv_info.free_ca_mode =
            epg_svc_info->serv_info.free_ca_mode;
        service_info->serv_info.running_status =
            epg_svc_info->serv_info.running_status;
        genre_info = &epg_svc_info->service_genre;

        service_info->service_genre.genre_list_size = genre_info->genre_list_size;
        for (genre_index = 0; genre_index < genre_info->genre_list_size;
            genre_index++)
        {
            service_info->service_genre.genre_list[genre_index] =
                genre_info->genre_list[genre_index];
        }
        service_info->record_replay_info = ons_info.xtv_record_replay_info;
        EPGE_DBG(("ENGAPIOnSimGetServiceInfo: Service Ref [%d:%d:%d] name = [%s] ",
            epg_svc_info->serv_locator.loc.srv_ref.service_id,
            epg_svc_info->serv_locator.loc.srv_ref.transport_stream_id,
            epg_svc_info->serv_locator.loc.srv_ref.original_network_id,
            ons_info.short_name));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOnSimGetServiceInfo: "
            "Invalid other Network Service information retrieved"));
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimGetServiceInfo"));
    return status;
}

/* Gets the extended service info */
STATUS ENGAPIOnSimGetExtendedServiceInfo(_in_ LOCATOR *serv_loc,
    _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimGetExtendedServiceInfo"));

    if( (serv_loc != NULL) && (ext_service_info != NULL) )
    {
        status = GetExtendedServiceInfo(serv_loc, ext_service_info);
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimGetExtendedServiceInfo"));
    return status;
}

/* Get the service name from the service locator */
STATUS ENGAPIOnSimGetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name,
    _in_out_ USHORT *size)
{
    STATUS status = ERROR;
    EXTENDED_DVB_SERVICE_INFO ext_service_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIOnSimGetServiceName "));
    if ((serv_loc != NULL) && (serv_name != NULL) && (size != NULL))
    {
        ext_service_info.title = serv_name;
        ext_service_info.title_length = (USHORT)(*size);

        status = GetExtendedServiceInfo(serv_loc, &ext_service_info);
        if(status == OK)
        {
            *size = ext_service_info.title_length;
            EPGE_DBG(("ENGAPIOnSimGetServiceName: Service name retrived "
                "from the list - size = [%d]", *size));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIOnSimGetServiceName: "
                "Invalid other Network Service information retrieved"));
        }
    }

    EPGE_DBG(("ENGAPIOnSimGetExtendedServiceInfo() status[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIOnSimGetServiceName "));
    return status;
}

/* Get the network info client config */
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

/* Get the network info client config by index */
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

STATUS ENGAPIOnSimChangeNetworkDomain (_in_ PRESENT_NETWORK_DOMAIN domain_type)
{
    STATUS status = ERROR;
    BOOLEAN acquire_si_for_other_network =
        CLIENT_IsSIAcquisitionSupportedForOtherNetwork();

    EPGE_ENTRY_DBG(("ENGAPIOnSimChangeNetworkDomain"));
    EPGE_DBG(("ENGAPIOnSimChangeNetworkDomain: Parameter: domain_type = [%d]",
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

    EPGE_ENTRY_DBG(("ENGAPIONSIMUpdateNITRegisterFromNetworkId"));

    ENGAPIStorageGetNetworkId(&broadcaster_network_id);
    EPGE_DBG(("ENGAPIONSIMUpdateNITRegisterFromNetworkId: Parameter: "
        "network_id = [0x%x] broadcaster_network_id = [0x%x]", network_id,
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
    STATUS status = ERROR;
    USHORT serv_index = 0;
    LOCATOR locator = {0};

    EPGE_ENTRY_DBG(("ENGAPIOnSimCommitOtherNetworkServiceListAll"));

    if (NULL != dvb_service_filter)
    {
        status = OK;
    }

    for(serv_index = 0; (status == OK) && (serv_index < list_size); serv_index++)
    {
        status = ENGAPIOnSimGetServiceAtIndex(serv_index, list_type,
            dvb_service_filter, user_service_list_type, &locator);
        if(status == OK)
        {
            status = ENGAPIOnSimSetOtherNetworkServiceAtIndex(&locator, serv_index,
                list_type, dvb_service_filter);
        }
    }

    if(status == OK)
    {
        status = ENGAPIOnSimCommitOtherNetworkServiceList();
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimCommitOtherNetworkServiceListAll"));
    return status;
}

STATUS ENGAPIOnSimSetOtherNetworkServiceAtIndex(_in_ LOCATOR* loc,
    _in_ USHORT svc_index, _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
    _in_ DVB_SERVICE_FILTER* svc_filter)
{
    EPG_SERVICE_LIST_FILTER epg_serv_filter = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimSetOtherNetworkServiceAtIndex"));

    EPGE_DBG(("ENGAPIOnSimSetOtherNetworkServiceAtIndex: svc_index = %d \n",
        svc_index));

    if ((loc != NULL) && (svc_filter != NULL))
    {
        GetEPGServiceFilterFromDVBServiceListFilter(svc_filter, user_list_type,
            &epg_serv_filter);

        status = AddServiceAtStoredFilteredList(loc, svc_index, &epg_serv_filter);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOnSimSetOtherNetworkServiceAtIndex: Invalid Pointers "
            "loc = [%p] svc_filter = [%p]",loc, svc_filter));
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimSetOtherNetworkServiceAtIndex"));
    return status;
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

    status = ONSTORE_CommitDB();

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    if (status == OK)
    {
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

        /*Sort all the service lists once the other network services are commited
         * after scan*/
        SERVICEQUERY_CreateSortedServiceDatebase(SORT_ACTION_ONS_UPDATE);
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
    EPG_SERVICE_LIST_FILTER epg_filter = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimRemoveServiceAtIndex"));
    EPGE_DBG(("ENGAPIOnSimRemoveServiceAtIndex: Remove service at index = [%d] ",
        svc_index));

    if ((svc_filter != NULL) && (svc_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED))
    {
        GetEPGServiceFilterFromDVBServiceListFilter(svc_filter, user_list_type,
            &epg_filter);

        status = ONSTORE_RemoveServiceByFilter(svc_index, &epg_filter);
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        if (OK == status)
        {
            PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
        }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOnSimSetOtherNetworkServiceAtIndex: "
            "Invalid Pointers - svc_filter = [%p]", svc_filter));
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimRemoveServiceAtIndex"));
    return status;
}

/* Finds Service with the given service locator in the Cache*/
BOOLEAN ENGAPIOnSimIsOtherNetworkServiceStored(_in_ LOCATOR *locator,
    _in_ SERVICE_TYPE service_type, _out_ USHORT *slot)
{
    BOOLEAN is_stored = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIOnSimIsOtherNetworkServiceStored"));

    /* Check for Error Conditions*/
    if (locator != NULL)
    {
        is_stored = ONSIM_IsOtherNetworkServiceStored(locator, slot);
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimIsOtherNetworkServiceStored"));
    return is_stored;
}

BOOLEAN ENGAPIOnSimFindServiceInList(_in_ LOCATOR* locator,
    _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
    _in_ DVB_SERVICE_FILTER* svc_filter, _out_ USHORT* list_index)
{
    EPG_SERVICE_LIST_FILTER epg_serv_filter = {0};
    BOOLEAN is_stored = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIOnSimFindServiceInList"));

    if (!locator || !svc_filter || !list_index)
        goto Exit;

    EPGE_DBG(("ENGAPIOnSimFindServiceInList: Parameter: Service Ref = [%d:%d:%d] "
        "user_list_type = [%d]", locator->loc.srv_ref.service_id,
        locator->loc.srv_ref.transport_stream_id,
        locator->loc.srv_ref.original_network_id, user_list_type));

    GetEPGServiceFilterFromDVBServiceListFilter(svc_filter, user_list_type,
        &epg_serv_filter);

    is_stored = ONSTORE_FindServiceInList(locator, &epg_serv_filter, list_index);

Exit:
    EPGE_EXIT_DBG(("ENGAPIOnSimFindServiceInList"));
    return is_stored;

}

STATUS ENGAPIOnSimRemoveAllServices(
    _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
    _in_ DVB_SERVICE_FILTER* svc_filter)
{
    EPG_SERVICE_LIST_FILTER epg_serv_filter = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimRemoveAllServices"));
    EPGE_DBG(("ENGAPIOnSimRemoveAllServices: Parameter: user_list_type = [%d]",
        user_list_type));

    if (NULL != svc_filter)
    {
        GetEPGServiceFilterFromDVBServiceListFilter(svc_filter, user_list_type,
            &epg_serv_filter);

        status = ONSTORE_RemoveAllServices(&epg_serv_filter);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        if (OK == status)
        {
            if ((epg_serv_filter.filter_mask != DVB_SERVICE_FILTER_MASK_NONE) &&
                (epg_serv_filter.serv_type_mask != SERV_TYPE_MASK_ALL))
            {
                PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
            }
        }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

    }

    EPGE_EXIT_DBG(("ENGAPIOnSimRemoveAllServices"));
    return status;
}

STATUS ENGAPIOnSimResetOtherNetworkServices(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimResetOtherNetworkServices"));
    status = ONSTORE_ResetOtherNetworkServices();

    EPGE_EXIT_DBG(("ENGAPIOnSimResetOtherNetworkServices"));
    return status;
}

STATUS ENGAPIOnSimMoveServiceAtIndex(_in_ USHORT svc_index, _in_ USHORT to_index,
    _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
    _in_ DVB_SERVICE_FILTER* svc_filter)
{
    EPG_SERVICE_LIST_FILTER epg_serv_filter = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimMoveServiceAtIndex"));
    EPGE_DBG(("ENGAPIOnSimMoveServiceAtIndex: Parameter: Move service "
        "from [%d] to [%d] in user_list_type = [%d]", svc_index, to_index,
        user_list_type ));

    /* Check for Error Condition */
    if (NULL != svc_filter)
    {
        GetEPGServiceFilterFromDVBServiceListFilter(svc_filter, user_list_type,
            &epg_serv_filter);

        status = ONSTORE_MoveServiceByFilter(&epg_serv_filter, svc_index, to_index);
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        if (OK == status)
        {
            PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
        }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
    }
    else
    {
        status = ERROR;
        EPGE_ERROR_DBG(("ENGAPIOnSimMoveServiceAtIndex: Invalid Service Index."));
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimMoveServiceAtIndex: status [%d]", status));
    return status;
}

STATUS ENGAPIOnSimSwapServicesAt(_in_ USHORT index1, _in_ USHORT index2,
    _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
    _in_ DVB_SERVICE_FILTER* svc_filter)
{
    EPG_SERVICE_LIST_FILTER epg_serv_filter = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimSwapServicesAt"));

    /* Check for Error Condition */
    if (NULL != svc_filter)
    {
        GetEPGServiceFilterFromDVBServiceListFilter(svc_filter, user_list_type,
            &epg_serv_filter);

        status = ONSTORE_SwapServicesByFilter(&epg_serv_filter, index1, index2);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        if (OK == status)
        {
            PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
        }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

    }

    EPGE_EXIT_DBG(("ENGAPIOnSimSwapServicesAt: status [%d]", status));
    return status;

}

STATUS ENGAPIOnSimEnableAllEITSchedule(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimEnableAllEITSchedule "));
    status = SDBM_API_EnableAllEITScheduleInfo(SDBMAdapter_GetHandle(),
        SDBM_ONSDB);

    EPGE_DBG(("ENGAPIOnSimEnableAllEITSchedule return status = %d",status));

    EPGE_EXIT_DBG(("ENGAPIOnSimEnableAllEITSchedule"));
    return status;
}

STATUS ENGAPIOnSimDisableAllEITSchedule(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimDisableAllEITSchedule "));
    status = SDBM_API_DisableAllEITScheduleInfo(SDBMAdapter_GetHandle(),
        SDBM_ONSDB);
    EPGE_DBG(("DisableAllEITSchedule return status = %d",status));

    EPGE_EXIT_DBG(("ENGAPIOnSimDisableAllEITSchedule"));
    return status;
}

/* Revert the changes made to OtherNetworkService information in RAM*/
STATUS ENGAPIOnSimRollback(void)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIOnSimRollback"));

    status = SDBM_API_RollbackDB(SDBMAdapter_GetHandle(), SDBM_ONSDB);
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    if (status == OK)
    {
        PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
    }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */


    EPGE_EXIT_DBG(("ENGAPIOnSimRollback"));
    return status;
}

STATUS ENGAPIOnSimGetLastServiceScanTime(_out_ ULONG *scan_time)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOnSimGetLastServiceScanTime"));
    if (NULL != scan_time)
    {
        status = SDBM_API_GetONSLastStorageTime(
            SDBMAdapter_GetHandle(), scan_time);
    }
    EPGE_DBG(("ENGAPIOnSimGetLastServiceScanTime: status %d, scan_time:%lu",
        status, *scan_time));

    EPGE_EXIT_DBG(("ENGAPIOnSimGetLastServiceScanTime"));
    return status;
}

/* CR:ULive01289264 : This API has been exposed for SCTV/SIMWARE project to
   support live Tune.Application provided delivery parameters, which will be
   registered first for Other network NIT section using below API followed by
   Tune request.
 *
 * Note -> del_info_param can be passed as NULL,
 * which will read the deliveries internally for other network stored services.
 */
STATUS ENGAPIOnSimRegisterOtherNetworkNIT(_in_ DELIVERY_INFO_PARAM *del_info_param)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIOnSimRegisterOtherNetworkNIT "));
    /*Flush previously registered section*/
    SDBM_API_RegisterNITOthersInfo(SDBMAdapter_GetHandle(), TRUE, NULL);
    status = SDBM_API_RegisterNITOthersInfo(SDBMAdapter_GetHandle(), FALSE,
                del_info_param);

    EPGE_DBG(("ENGAPIOnSimRegisterOtherNetworkNIT : return status %u",status));
    EPGE_EXIT_DBG((" ENGAPIOnSimRegisterOtherNetworkNIT "));

    return status;
}

/* Function to initialize unitialized global variables */
void ONSIM_InitGlobals(void)
{
    EPGE_ENTRY_DBG((" ONSIM_InitGlobals "));

    memset( &f_scan, 0, sizeof(SCAN_INFO));

    memset( &f_current_network_info, 0, sizeof(SATELLITE_NETWORK_INFO));

    memset( &f_client_net_info, 0, sizeof(CLIENT_NETWORK_INFO));

    memset( &f_net_config, 0, sizeof(NETWORK_CONFIG));

    ONSTORE_InitGlobals();

    EPGE_EXIT_DBG((" ONSIM_InitGlobals "));
}

BOOLEAN ONSIM_IsPCNBelongsToOtherNetworkServices(_in_ SERVICE_CHANNEL_NUM pcn)
{
    BOOLEAN belongs_to_ons = FALSE;

    SDBM_API_GetStatusOfPCNBelongsToONS(SDBMAdapter_GetHandle(), pcn,
        &belongs_to_ons);

    EPGE_DBG(("ONSTORE_IsPCNBelongsToOtherNetworkServices: belongs_to_ons[%d]",
        belongs_to_ons));
    return belongs_to_ons;
}

/* Intialize the network search module */
STATUS ONSIM_SearchInit(_in_ NETWORK_SEARCH_PARAM *network_search_param,
    _in_ NETWORK_INFO *network_info, _in_ BOOLEAN flush, _in_ UBYTE tag_to_scan)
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
        f_scan.ch_count = 0;
        f_scan.desc_count = 0;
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

    return status;
}

STATUS ONSIM_HandleNewSearchTSFoundEx(_in_ PL_SEARCH_MODE_TS_FOUND_EX *new_ts_info,
    _in_ NETWORK_SEARCH_PARAM *search_param)
{
    STATUS status = ERROR;
    SCAN_DELIVERY_LIST *scan_desc = NULL;
    TABLE_TYPE table_type = 0;
    LINKAGE_REF linkage_ref = {0};

    if (f_scan.desc_count >= EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED)
        goto Exit;

    scan_desc = &f_scan.desc_list[f_scan.desc_count];
    memset(scan_desc, 0, sizeof(SCAN_DELIVERY_LIST));

    EPGE_DBG(("ONSIM_HandleNewSearchTSFoundEx() Delivery Tag: %d",
        new_ts_info->found.tag));

    if (new_ts_info->found.tag == SATELLITE_DELIVERY_TAG)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        NewSatelliteTsFound(&new_ts_info->found, search_param->scan_type);
        /* NewSatelliteTsFound API will generate the TS ID and will be
           stored in f_search_ts_id */
        scan_desc->desc_info.srv_ref.transport_stream_id = f_search_ts_id;
        scan_desc->desc_info.srv_ref.original_network_id =
            CLIENT_NIT_OTHER_NETWORK_ID;
        scan_desc->desc_info.satellite_id =
            f_current_network_info.network_config.network_id;
#endif /* FEATURE_SATELLITE_SUPPORT */
    }
    else
    {
        CLIENT_GetLinkageDescriptorInfo(&table_type, &linkage_ref);
#ifdef FEATURE_CABLESCAN
        if (linkage_ref.linkage_type == LINKAGE_TYPE_UNKNOWN)
        {
            CABLESCAN_UpdateTSServiceRef(new_ts_info);
        }
#endif /* FEATURE_CABLESCAN */
        scan_desc->desc_info.srv_ref.transport_stream_id =
            new_ts_info->transport_stream_id;
        scan_desc->desc_info.srv_ref.original_network_id =
            new_ts_info->original_network_id;
        scan_desc->desc_info.satellite_id = 0;
    }

    scan_desc->desc_info.desc = new_ts_info->found;
    scan_desc->desc_info.signal_quality = new_ts_info->signal_quality.signal_margin;
    scan_desc->desc_info.signal_strength = new_ts_info->signal_quality.signal_level;
    scan_desc->usage_count = 0;
    f_scan.desc_count++;
    status = OK;

Exit:
    return status;
}

STATUS ONSIM_HandleNewSearchTSFound(_in_ PL_SEARCH_MODE_TS_FOUND *new_ts_info,
    _in_ NETWORK_SEARCH_PARAM *search_param)
{
    STATUS status = ERROR;
    SCAN_DELIVERY_LIST *scan_desc = NULL;

    if (f_scan.desc_count < EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED)
    {
        scan_desc = &f_scan.desc_list[f_scan.desc_count];
        memset(scan_desc, 0, sizeof(SCAN_DELIVERY_LIST));

        if (new_ts_info->found.tag == SATELLITE_DELIVERY_TAG)
        {
#ifdef FEATURE_SATELLITE_SUPPORT
            NewSatelliteTsFound(&new_ts_info->found, search_param->scan_type);
            /* NewSatelliteTsFound API will generate the TS ID and will be
               stored in f_search_ts_id */
            scan_desc->desc_info.srv_ref.transport_stream_id = f_search_ts_id;
            scan_desc->desc_info.srv_ref.original_network_id =
                CLIENT_NIT_OTHER_NETWORK_ID;
            scan_desc->desc_info.satellite_id =
                f_current_network_info.network_config.network_id;
            status = OK;
#endif /* FEATURE_SATELLITE_SUPPORT */
        }
        else
        {
            status = OK;
        }

        if (status == OK)
        {
            scan_desc->desc_info.desc = new_ts_info->found;
            f_scan.desc_count++;
        }
    }

    return status;
}

STATUS ONSIM_HandleNewChannelFound(_in_ CHANNEL_INFO_EX *payload,
    _in_ NETWORK_SEARCH_PARAM *search_param, _out_ SCAN_RESULT *result)
{
    STATUS              status              = ERROR;
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    BOOLEAN             is_service_found    = FALSE;
    USHORT              service_index       = 0;
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    USHORT              desc_index          = 0;
    USHORT              lcn                 = 0;
    DVB_CHANNEL_INFO    dvb_info            = {{0}};
    UBYTE               xtv_record_replay_info = 0;
    UBYTE               num_of_genres       = 0;
    UBYTE               service_genre_bytes[BYTES_SERVICE_GENRE_LEN];

    EPGE_DBG(("ONSIM_HandleNewChannelFound() Channel info Tag: %d",
        payload->type_tag));

    memset(service_genre_bytes, 0, BYTES_SERVICE_GENRE_LEN);
    if (payload->type_tag == NETWORK_DVB_EPG_INFO)
    {
        memcpy(&(dvb_info.service_ref),
            &(payload->ch_info.dvb_info_epg.service_ref),
            sizeof(SERVICE_REF));
        dvb_info.eitsc_flag = payload->ch_info.dvb_info_epg.eitsc_flag;
        dvb_info.eitpf_flag = payload->ch_info.dvb_info_epg.eitpf_flag;
        dvb_info.free_ca_mode = payload->ch_info.dvb_info_epg.free_ca_mode;
        dvb_info.running_status =
            payload->ch_info.dvb_info_epg.running_status;
        dvb_info.service_type = payload->ch_info.dvb_info_epg.service_type;
        memcpy(&(dvb_info.short_name),
            &(payload->ch_info.dvb_info_epg.short_name),
            (sizeof(UBYTE)* BYTES_DVB_CHANNEL_NAME_LEN));
        num_of_genres = payload->ch_info.dvb_info_epg.num_of_genres;
        memcpy(service_genre_bytes,
            &(payload->ch_info.dvb_info_epg.service_genre_bytes),
            BYTES_SERVICE_GENRE_LEN);
        xtv_record_replay_info =
            payload->ch_info.dvb_info_epg.xtv_record_replay_info;
        lcn = payload->ch_info.dvb_info_epg.pseudo_channel_no;
    }
    else if (payload->type_tag == NETWORK_DVB_EX)
    {
        memcpy(&(dvb_info.service_ref),
            &(payload->ch_info.dvb_info_ex.service_ref),
            sizeof(SERVICE_REF));

        dvb_info.eitsc_flag = payload->ch_info.dvb_info_ex.eitsc_flag;
        dvb_info.eitpf_flag = payload->ch_info.dvb_info_ex.eitpf_flag;
        dvb_info.free_ca_mode = payload->ch_info.dvb_info_ex.free_ca_mode;
        dvb_info.running_status = payload->ch_info.dvb_info_ex.running_status;
        dvb_info.service_type = payload->ch_info.dvb_info_ex.service_type;

        memcpy(&(dvb_info.short_name),
            &(payload->ch_info.dvb_info_ex.short_name),
            (sizeof(UBYTE)* BYTES_DVB_CHANNEL_NAME_LEN));
        lcn = payload->ch_info.dvb_info_ex.pseudo_channel_no;
    }
    else
    {
        memcpy(&(dvb_info), &(payload->ch_info.dvb_info),
            sizeof(dvb_info));
        lcn = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
    }
    f_scan.type_tag = payload->type_tag;
    result->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    result->locator.extra_info.cache_info.cache_type =
        LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH;

    switch (search_param->network_info_type)
    {
    case NETWORK_TYPE_SATELLITE:
#ifdef FEATURE_SATELLITE_SUPPORT
        if(IsExcludeScannedServices(dvb_info.service_ref.original_network_id)
            == FALSE)
        {
            dvb_info.service_ref.original_network_id = CLIENT_NIT_OTHER_NETWORK_ID;
            if(f_search_ts_id != 0)
            {
                dvb_info.service_ref.transport_stream_id = f_search_ts_id;
            }
            status = OK;
        }
        else
        {
            EPGE_DBG(("ONSIM_HandleNewChannelFound(): Scanned services are excluded"
            "as network id is found for the list & notification will be ignored"));
        }
#endif /* FEATURE_SATELLITE_SUPPORT */
        break;

    case NETWORK_TYPE_TERRESTRIAL:
    case NETWORK_TYPE_ISDB_TERRESTRIAL:
#ifdef FEATURE_TERRESTRIAL_SUPPORT
        if (search_param->search_source == NETWORK_SEARCH_SOURCE_NIT)
        {
            /* Channels should not be added while MFN scanning */
            status = ERROR;
        }
        else
        {
            result->locator.loc.srv_ref = dvb_info.service_ref;
            /* Use the same TS & Nw id as it is for terrestrial.
               As we are not hardcoding the nw id, the duplicate channels
               with BAT has to be removed while adding a service to the list */
            status = DVBSIM_CheckIfServRefIsInTable(&result->locator,
                &is_service_found, &service_index);
            if ((status == OK) && (is_service_found == TRUE))
            {
                /* Do not add to the scanned list as it is already
                   present in the BAT list */
                status = ERROR;
                EPGE_DBG(("ONSIM_HandleNewChannelFound: Service Ref "
                    "[%d:%d:%d] Name [%s] found in BAT list - not added ",
                    dvb_info.service_ref.service_id,
                    dvb_info.service_ref.transport_stream_id,
                    dvb_info.service_ref.original_network_id,
                    dvb_info.short_name));
            }
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
        break;

    case NETWORK_TYPE_CABLE:
    case NETWORK_TYPE_PRESET_CABLE:
        status = OK;
        break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
    case NETWORK_TYPE_ATSC_TERRESTRIAL:
        status = OK;
        break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

    default:
        break;
    }

    if (status == OK)
    {
        if ((f_scan.ch_count   < EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED) &&
            (f_scan.desc_count < EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED) &&
            (f_scan.desc_count > 0))
        {
            /* Check for duplicates in already searched list */
            if (CheckIfServicePresentInScanList(&dvb_info.service_ref) == FALSE)
            {
                /* Check with FTA/CAS filter with free_ca_mode bit before
                   adding to the list */
                if (CheckIfFilterMatches(&payload->ch_info.dvb_info,
                        search_param) == TRUE)
                {
                    EPGE_DBG(("ONSIM_HandleNewChannelFound: Service Ref [%d:%d:%d] "
                            "Name [%s] added at index = [%d]",
                            dvb_info.service_ref.service_id,
                            dvb_info.service_ref.transport_stream_id,
                            dvb_info.service_ref.original_network_id,
                            dvb_info.short_name,
                            f_scan.ch_count));

                    /* The variable f_scan.desc_count will always point free
                       slot in the list, so decrement by 1 to get the last
                       added entry */
                    desc_index = f_scan.desc_count - 1;
                    f_scan.ch_list[f_scan.ch_count].dvb_info = dvb_info;
                    f_scan.ch_list[f_scan.ch_count].desc_index = desc_index;
                    f_scan.ch_list[f_scan.ch_count].pseudo_channel_no = lcn;
                    f_scan.ch_list[f_scan.ch_count].num_of_genres = num_of_genres;
                    memcpy(&(f_scan.ch_list[f_scan.ch_count].service_genre_bytes),
                      &service_genre_bytes, BYTES_SERVICE_GENRE_LEN);
                    f_scan.ch_list[f_scan.ch_count].xtv_record_replay_info =
                        xtv_record_replay_info;
                    f_scan.ch_count++;

                    f_scan.desc_list[desc_index].usage_count += 1;

                    /* This is required for TS_FOUND notification as we do
                       not receive TS & Nw id along with TS_FOUND */
                    if ((f_scan.desc_list[desc_index].desc_info.srv_ref.transport_stream_id == 0) ||
                        (f_scan.desc_list[desc_index].desc_info.srv_ref.original_network_id == 0))
                    {
                        f_scan.desc_list[desc_index].desc_info.srv_ref.transport_stream_id =
                            dvb_info.service_ref.transport_stream_id;
                        f_scan.desc_list[desc_index].desc_info.srv_ref.original_network_id =
                            dvb_info.service_ref.original_network_id;
                    }

                    result->locator.loc.srv_ref = dvb_info.service_ref;
                    result->locator.extra_info.cache_info.cache_index =
                        f_scan.ch_count - 1;
                    result->notify_app = TRUE;
                    status = OK;
                }
                else
                {
                    EPGE_DBG(("ONSIM_HandleNewChannelFound: "
                        "Filter doesn not match to add to list "));
                }
            }
            else
            {
                EPGE_DBG(("ONSIM_HandleNewChannelFound: Service already present "));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ONSIM_HandleNewChannelFound: Max count reached - "
                "Services [%d] Delivery [%d] ", f_scan.ch_count,
                f_scan.desc_count));
        }
    }

    return status;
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
                    APIFree(f_searched_delivery_desc_list);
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
                SDBM_API_UpdateTableVersionInONSDB(SDBMAdapter_GetHandle(), BAT,
                    bat_verion);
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

void ONSIM_DoNITPostProcessing(void)
{
    USHORT idx = 0;
    USHORT new_idx = 0;
    STATUS status = ERROR;
    SERVICE_REF srv_ref = {0, 0, 0};
    SERVICE_REF *ons_srv_ref = NULL;
    DELIVERY_DESC delivery;

    EPGE_DBG(("ONSIM_DoNITPostProcessing() Total Scanned Services:%d",
        f_scan.ch_count));

    for (idx = 0; idx < f_scan.ch_count; idx++)
    {
        ons_srv_ref = &(f_scan.ch_list[idx].dvb_info.service_ref);

        EPGE_DBG(("ONSIM_DoNITPostProcessing() Channel [%04d:%04d:%04d], Name:%s",
            ons_srv_ref->original_network_id, ons_srv_ref->transport_stream_id,
            ons_srv_ref->service_id, f_scan.ch_list[idx].dvb_info.short_name));

        if (!(srv_ref.original_network_id == ons_srv_ref->original_network_id &&
            srv_ref.transport_stream_id == ons_srv_ref->transport_stream_id))
        {
            srv_ref.original_network_id = ons_srv_ref->original_network_id;
            srv_ref.transport_stream_id = ons_srv_ref->transport_stream_id;

            EPGE_DBG(("ONSIM_DoNITPostProcessing() Got new TS Ref...... [%d:%d]",
                srv_ref.original_network_id, srv_ref.transport_stream_id));
            /* Try the get Delivery descriptor of scanned service from HomeTS NIT
             * If found it means this service belongs to HomeTS NIT and
             * should be listed in guild, otherwise should be removed
             */
            delivery.tag = CABLE_DELIVERY_SYSTEM;
            status = APIGetDeliveryDescriptor(&srv_ref, &delivery);

            if (status != OK)
            {
                EPGE_DBG(("ONSIM_DoNITPostProcessing() "
                    "TS Ref not found in NIT status:%d", status));
                do
                {
                    EPGE_DBG(("ONSIM_DoNITPostProcessing() Not Found Channel "
                        "[%04d:%04d:%04d], Name:%s",
                        ons_srv_ref->original_network_id,
                        ons_srv_ref->transport_stream_id, ons_srv_ref->service_id,
                        f_scan.ch_list[idx].dvb_info.short_name));

                    idx++;
                    ons_srv_ref->service_id = INVALID_ONS_SERVICE_INDEX;
                    if (idx < f_scan.ch_count)
                        ons_srv_ref = &(f_scan.ch_list[idx].dvb_info.service_ref);
                } while(idx < f_scan.ch_count &&
                    srv_ref.original_network_id == ons_srv_ref->original_network_id &&
                    srv_ref.transport_stream_id == ons_srv_ref->transport_stream_id);
                idx--;
            }
        }
    }

    for (new_idx = 0, idx = 0; idx < f_scan.ch_count; idx++)
    {
        ons_srv_ref = &(f_scan.ch_list[idx].dvb_info.service_ref);
        while ((ons_srv_ref->service_id == INVALID_ONS_SERVICE_INDEX) &&
            (idx < f_scan.ch_count))
        {
            idx++;
            ons_srv_ref = &(f_scan.ch_list[idx].dvb_info.service_ref);
        }

        if (idx < f_scan.ch_count)
        {
            if (idx != new_idx)
            {
                f_scan.desc_list[f_scan.ch_list[idx].desc_index].usage_count--;
                memcpy((void *)&(f_scan.ch_list[new_idx]),
                    (void *)&(f_scan.ch_list[idx]), sizeof(f_scan.ch_list[new_idx]));
            }
            new_idx++;
        }
    }
    f_scan.ch_count = new_idx;

    EPGE_DBG(("ONSIM_DoNITPostProcessing() Left Scanned Services:%d, status:%d",
        f_scan.ch_count, status));
}

STATUS ONSIM_PostManualTuneHandler(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    EPGE_DBG(("ONSIM_PostManualTuneHandler()"));
    /* ULive00686772 NIT O registration is not required for the project
        Which does not support Other Network services  */
    if ( TRUE == ONSIM_IsOtherNetworkServicesSupported() )
    {
        status = ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_FTA);
    }
    return status;
}

USHORT ONSIM_GetSlotIndexFromChannelNumber(_in_ USHORT pseudo_channel_num,
    _in_ BOOLEAN find_nearest_serv)
{
    return GetSlotIndexFromChannelNumber(pseudo_channel_num, find_nearest_serv);;
}

USHORT ONSIM_GetPseudoChannelNumberAtSlotIndex(_in_ USHORT slot_num)
{
    return GetPseudoChannelNumberAtSlotIndex(slot_num);
}

USHORT ONSIM_GetListIndexOfSlot(_in_ USHORT slot_num)
{
    USHORT ret_list_index = INVALID_ONS_SERVICE_INDEX;

    SDBM_API_GetONSListIndexOfSlot(SDBMAdapter_GetHandle(),
        slot_num, &ret_list_index);

    EPGE_DBG(("ONSIM_GetListIndexOfSlot: ret_list_index[%d]", ret_list_index));
    return ret_list_index;
}

BOOLEAN ONSIM_IsHiddenChannel(_in_ SERVICE_CHANNEL_NUM pseudo_ch_number)
{
    BOOLEAN is_hidden = FALSE;
    USHORT hidden_lcn = 0;

    EPGE_ENTRY_DBG(("ONSIM_IsHiddenChannel"));

    CLIENT_GetBroadcasterHiddenLCN(&hidden_lcn);
    if (hidden_lcn != 0)
    {
        if ((pseudo_ch_number != INVALID_ONS_PSUEDO_CHANNEL_NUMBER) &&
         (pseudo_ch_number > hidden_lcn))
        {
            is_hidden = TRUE;
        }
    }

    EPGE_DBG(("ONSIM_IsHiddenChannel::is_hidden = [%d]", is_hidden));
    EPGE_EXIT_DBG(("ONSIM_IsHiddenChannel"));
    return is_hidden;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

STATUS ONSIM_FindNearestChannelNumber( _in_ SERVICE_CHANNEL_NUM chan_num,
    _out_ SERVICE_CHANNEL_NUM *ons_chan_num, _out_ BOOLEAN *ch_found)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ONSIM_FindNearestChannelNumber"));
    EPGE_DBG(("ONSIM_FindNearestChannelNumber: chan_num = %u",chan_num));

    if((ons_chan_num != NULL) && (ch_found != NULL))
    {
        status = SDBM_API_FindNearestChannelNumber (SDBMAdapter_GetHandle(), chan_num, ons_chan_num,
            ch_found,SDBM_ONSDB);
    }

    EPGE_DBG(("ONSIM_FindNearestChannelNumber: status = %u",status));
    EPGE_EXIT_DBG(("ONSIM_FindNearestChannelNumber"));
    return status ;
}

/*To get the filterd Other Network Service List according to passed filter*/
STATUS ONSIM_GetFilteredOtherNetworkStoredServiceList(
    _in_ EPG_SERVICE_LIST_FILTER *serv_filter,
    _out_ FILTERED_ONS_STORED_LIST **filtered_ons_list)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ONSIM_GetFilteredOtherNetworkStoredServiceList"));
    if ((serv_filter != NULL) && (filtered_ons_list != NULL))
    {
        status = ONSTORE_GetFilteredOtherNetworkStoredServiceList(serv_filter,
            filtered_ons_list);
    }
    else
    {
        EPGE_ERROR_DBG(("ONSIM_GetFilteredOtherNetworkStoredServiceList: "
            "Invalid parameters"));
    }

    EPGE_EXIT_DBG(("ONSIM_GetFilteredOtherNetworkStoredServiceList::status= %d",
        status));

    return status;
}

STATUS ONSIM_GetNewFilteredOtherNetworkServiceList(
    _out_ FILTERED_ONS_STORED_LIST **filtered_ons_list)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ONSIM_GetNewFilteredOtherNetworkServiceList"));

    if(filtered_ons_list != NULL)
    {
        status = ONSTORE_GetNewFilteredOtherNetworkServiceList(filtered_ons_list);
    }

    EPGE_EXIT_DBG(("ONSIM_GetNewFilteredOtherNetworkServiceList::status= %d",
        status));
    return status;
}

STATUS ONSIM_GetFilteredOtherNetworkSearchServiceList(
    _in_ EPG_SERVICE_LIST_FILTER *serv_filter,
    _out_ FILTERED_ONS_SEARCH_LIST **filtered_search_list)
{
    STATUS                      status          = ERROR;
    UBYTE                       filter_list_index = 0;
    DVB_SERVICE_FILTER          dvb_serv_filt   = {0};
    OTHER_NETWORK_SERVICE_USER_LIST_TYPE list_type =
        OTHER_NETWORK_SERVICE_USER_LIST_TYPE_AUTO;

    EPGE_ENTRY_DBG(("ONSIM_GetFilteredOtherNetworkSearchServiceList"));

    if ((serv_filter != NULL) && (filtered_search_list != NULL))
    {
        SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter(serv_filter,
            &dvb_serv_filt);

        if (serv_filter->list_type == EPG_SERVICE_LIST_TYPE_MANUAL)
            list_type = OTHER_NETWORK_SERVICE_USER_LIST_TYPE_MANUAL;

        status = AcquireSearchFilterList(&f_scan, list_type, &dvb_serv_filt,
            &filter_list_index);

        if (status == OK)
        {
            memset(&f_scan.filter_list[filter_list_index], 0,
                sizeof(FILTERED_ONS_SEARCH_LIST));
            f_scan.filter_list[filter_list_index].dvb_service_filter = dvb_serv_filt;
            f_scan.filter_list[filter_list_index].user_list_type = list_type;
            status = PopulateSearchFilterList(&f_scan, filter_list_index);
            if (status == OK)
            {
                f_scan.filter_list[filter_list_index].in_use = TRUE;
                *filtered_search_list = &f_scan.filter_list[filter_list_index];
            }
        }
    }

    EPGE_EXIT_DBG(("ONSIM_GetFilteredOtherNetworkSearchServiceList::status= %d",
        status));
    return status;
}

STATUS ONSIM_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
    _in_ FILTERED_ONS_STORED_LIST *filterd_list)
{
    ONS_SERVICE_INFO epg_svc_info = {{{0}}};
    STATUS status = ERROR;

    status = ONSTORE_AddServiceAtIndex(loc, service_index, filterd_list,
        &epg_svc_info);

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    if(OK == status)
    {
        CheckAdditionalDelivery(loc, &epg_svc_info);
    }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

    return status;
}

STATUS ONSIM_RemoveServiceAtIndex(_out_ EPG_SERVICE_INFO *serv_info,
    _in_ USHORT service_index, _in_ FILTERED_ONS_STORED_LIST *filterd_list)
{
    STATUS status = ERROR;
    USHORT slot_num = 0xffff;

    EPGE_DBG(("ONSIM_RemoveServiceAtIndex: Remove service at index = [%d] ",
        service_index));

    if (filterd_list != NULL)
    {
        if(service_index < filterd_list->num_services)
        {
            slot_num = SERVICE_INDEX(filterd_list->mark_cache_index[service_index]);

            /* Using the index instead of slot as RemoveAtSlot will not give
               deleted service information */
            status = ONSTORE_RemoveServiceAtIndex(service_index, filterd_list,
                serv_info);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            if (status == OK)
            {
                PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
            }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
        }
    }

    return status;
}

STATUS  ONSIM_RemoveServices(_in_ FILTERED_ONS_STORED_LIST *filterd_list,
    _in_ UBYTE remove_type, _out_ USHORT *num_removed_services)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ONSIM_RemoveServices"));

    if ((filterd_list != NULL)
        && (num_removed_services != NULL))
    {
        status = ONSTORE_RemoveServices(filterd_list, remove_type,
            num_removed_services);
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        if (OK == status)
        {
            PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
        }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
    }

    EPGE_EXIT_DBG(("ONSIM_RemoveServices::status[%d]", status));
    return status;
}

STATUS ONSIM_MoveService(_in_ FILTERED_ONS_STORED_LIST *filterd_list,
    _in_ USHORT from_index, _in_ USHORT to_index)
{
    STATUS status = ERROR;

    if(filterd_list != NULL)
    {
        status = ONSTORE_MoveServiceByIndex(filterd_list->list_id,from_index, to_index);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        if(OK == status)
        {
            PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
        }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
    }

    return status;
}

STATUS ONSIM_SwapService(_in_ FILTERED_ONS_STORED_LIST *filterd_list,
    _in_ USHORT index1, _in_ USHORT index2)
{
    STATUS status = ERROR;

    if(filterd_list != NULL)
    {
        status = ONSTORE_SwapServicesInFilterList(index1, index2,
            filterd_list->list_id);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        if(OK == status)
        {
            PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
        }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
    }

    return status;
}


void ONSIM_ResetUserInfo(USHORT reset_bit_mask)
{
    EPGE_ENTRY_DBG((" ONSIM_ResetUserInfo "));
    SDBM_API_ResetUserInfoInDb(SDBMAdapter_GetHandle(), reset_bit_mask,
        SDBM_ONSDB);
    EPGE_EXIT_DBG((" ONSIM_ResetUserInfo "));
}

void ONSIM_UpdateUserInfo(USHORT ons_slot_index, USHORT user_mask)
{
    EPGE_ENTRY_DBG((" ONSIM_UpdateProfileServiceInfo "));
    SDBM_API_UpdateUserInfoInDb(SDBMAdapter_GetHandle(), user_mask, ons_slot_index,
        SDBM_ONSDB);
    EPGE_EXIT_DBG((" ONSIM_UpdateProfileServiceInfo "));
}

BOOLEAN ONSIM_ProcessService( _in_ SERVICE_REF service_ref,
    _in_ SERVICE_TYPE service_type, _in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _in_ EPG_SERVICE_LIST_FILTER *filter, _in_ SERV_INFO *serv_info)
{
    BOOLEAN add_to_filtered_list = FALSE;

    EPGE_ENTRY_DBG((" ONSIM_ProcessService "));

     if((filter != NULL) && (serv_info != NULL))
        {
    add_to_filtered_list = ProcessService( &service_ref, service_type, pseudo_ch,
        filter, serv_info);

    if (add_to_filtered_list == TRUE)
    {
            if ((filter->filter_mask & DVB_SERVICE_FILTER_MASK_STRING_TYPE) ==
                DVB_SERVICE_FILTER_MASK_STRING_TYPE)
            {
                add_to_filtered_list = ProcessOnsSearchString(pseudo_ch, filter);
            }
        }
    }

    EPGE_EXIT_DBG((" ONSIM_ProcessService:: add_to_filtered_list= %d",
        add_to_filtered_list));
    return add_to_filtered_list;
}

 BOOLEAN ONSIM_ProcessServiceBasedOnSlot( _in_ EPG_SERVICE_LIST_FILTER *filter,
    _in_ USHORT slot)
{
    BOOLEAN add_to_filtered_list = FALSE;
    DVB_SERVICE_FILTER_MASK svc_filter_mask = DVB_SERVICE_FILTER_MASK_NONE;
    EPG_SERVICE_INFO epg_serv_info = {{0}};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ONSIM_ProcessServiceBasedOnSlot "));

    if(filter != NULL)
    {
        svc_filter_mask = filter->filter_mask;
        status = ONSIM_GetEPGServiceInfoAtIndex(slot , &epg_serv_info,
            EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED);

        if(status == OK)
        {
            add_to_filtered_list  = ProcessService(
                &(epg_serv_info.serv_locator.loc.srv_ref), epg_serv_info.serv_type,
                epg_serv_info.actual_channel_num, filter,
                &(epg_serv_info.serv_info));

            if (add_to_filtered_list == TRUE)
            {
                if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY)
                    == DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY )
                {
                    if(0 != filter->service_genre_info.genre_list_size)
                    {
                        add_to_filtered_list = ProcessServiceGenre(slot,
                            &(filter->service_genre_info));
                    }
                }
            }
            if (add_to_filtered_list == TRUE)
            {
                if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_STRING_TYPE) ==
                    DVB_SERVICE_FILTER_MASK_STRING_TYPE)
                {
                    add_to_filtered_list = ProcessOnsSearchStringWithSlot(filter,
                        slot);
                }
            }
        }
    }

     EPGE_EXIT_DBG((" ONSIM_ProcessServiceBasedOnSlot:: add_to_filtered_list= %d",
        add_to_filtered_list));
     return add_to_filtered_list;
 }

STATUS ONSIM_GetServiceLocatorAtIndex(_in_ USHORT slot,
    _out_ LOCATOR *service_locator, _in_ ULONG list_cat)
{
    STATUS status = ERROR;
    ONS_SERVICE_INFO ons_info = {{{0}}};

    EPGE_DBG(("ONSIM_GetServiceLocatorAtIndex: slot[%d],list_cat[%ld]",
        slot, list_cat));

    if (service_locator != NULL)
    {
        if((list_cat == EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH) &&
            (slot < EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED))
        {
            GetScanServiceAtIndex(slot, &ons_info);
            service_locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
            service_locator->loc.srv_ref =
                ons_info.epg_svc_info.serv_locator.loc.srv_ref;
            service_locator->extra_info.cache_info.cache_type =
                LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH;
            service_locator->extra_info.cache_info.cache_index = slot;
            status = OK;
        }
        else
        {
            status = GetServiceLocatorAtSlot(slot, service_locator);
        }
    }

    EPGE_DBG(("ONSIM_GetServiceLocatorAtIndex::status= %d",status));
    return status;
}

STATUS ONSIM_CommitSearchedList(_in_ ULONG oper_mask)
{
    STATUS status = ERROR;
    USHORT slot = 0;
    USHORT srv_idx = 0;
    USHORT max_srch_filter_lists = EPGE_MAX_ONS_SEARCH_SERVICE_LISTS_SUPPORTED;
    BOOLEAN srv_found = FALSE;
    LOCATOR locator = {0};
    FILTERED_ONS_SEARCH_LIST *filtered_search_list = NULL;
    ONS_SERVICE_INFO ons_info = {{{0}}};
    USHORT num_services = 0;

    EPGE_DBG(("ONSIM_CommitSearchedList:"));

    if (max_srch_filter_lists == 1)
    {
        /* By default consider the list at index 0 as this has to be changed from
           the interface level */
        filtered_search_list = &f_scan.filter_list[0];
    }
    else
    {
        EPGE_DBG(("ONSIM_CommitSearchedList: Required List id in case of "
            "multipe search lists "));
    }

    if (filtered_search_list == NULL || !filtered_search_list->in_use)
    {
        /*When Engine itself commits the serv list without the intervention of EPG, filters will
            not be applied and hence take care of storing the services into FFS without filters*/
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
        if (TPSVCACQ_IsAcqInProgress())
        {
            num_services = f_scan.ch_count;
        }
        else
#endif
        {
            EPGE_ERROR_DBG(("ONSIM_CommitSearchedList: Error in parameters "));
            goto Exit;
        }
    }
    else
    {
        num_services = filtered_search_list->num_services;
    }

    for (srv_idx = 0; srv_idx < num_services; srv_idx++)
    {
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
        if (TPSVCACQ_IsAcqInProgress())
        {
            GetScanServiceAtIndex(srv_idx,&ons_info);
        }
        else
#endif
        {
        GetScanServiceAtIndex(
                SERVICE_INDEX(filtered_search_list->mark_cache_index[srv_idx]),&ons_info);
        }

        /* Check for duplicate Entries */
        locator.loc.srv_ref = ons_info.epg_svc_info.serv_locator.loc.srv_ref;
        EPGE_DBG(("ONSIM_CommitSearchedList: Srv: [%d:%d:%d], %s ",
            locator.loc.srv_ref.original_network_id,
            locator.loc.srv_ref.transport_stream_id,
            locator.loc.srv_ref.service_id, ons_info.short_name));

        if (oper_mask & COMMIT_OPER_REMOVE_DUPLICATE)
            srv_found = ENGAPIOnSimIsOtherNetworkServiceStored(&locator, 0, &slot);

        if (srv_found == TRUE)
        {
            status = SDBM_API_UpdateExistingServicesInONS(SDBMAdapter_GetHandle(),
                slot, &ons_info);
        }
        else
        {
            /* Append new service to the cache list */
            locator.extra_info.cache_info.cache_type =
                LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH;
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
            if (TPSVCACQ_IsAcqInProgress())
            {
                locator.extra_info.cache_info.cache_index = srv_idx;
            }
            else
#endif
            {
            locator.extra_info.cache_info.cache_index =
                SERVICE_INDEX(filtered_search_list->mark_cache_index[srv_idx]);
            }

            status = ONSIM_GetServiceInfo(&locator, &ons_info);
            if(OK == status)
            {
                status = CopyUniqueServices(&locator, &ons_info);
            }

            EPGE_DBG(("ONSIM_CommitOtherNetworkServiceList "
                "CopyUniqueServices() status= %d", status));
        }

        if (status != OK)
            break;
    }

    if (status == OK)
    {
        /* Mark Services as deleted if requested. */
        if (oper_mask & COMMIT_OPER_MARK_DELETED)
            SDBM_API_RemoveONSServiceListByMask(SDBMAdapter_GetHandle(),
                    COMMIT_OPER_MARK_DELETED);

        status = ENGAPIOnSimCommitOtherNetworkServiceList();
    }

Exit:
    EPGE_DBG(("ONSIM_CommitOtherNetworkServiceList status= %d", status));
    return status;
}

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

STATUS ONSIM_GetEPGServiceInfoAtIndex(_in_ USHORT slot_num,
    _out_ EPG_SERVICE_INFO *serv_info, _in_ ULONG list_cat)
{
    STATUS status = ERROR;
    ONS_SERVICE_INFO ons_info = {{{0}}};

    if (serv_info != NULL)
    {
        if(list_cat == EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH)
        {
            if (slot_num < EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED)
            {
                GetScanServiceAtIndex(slot_num, &ons_info);
                *serv_info = ons_info.epg_svc_info;

                serv_info->pseudo_ch = slot_num;
                serv_info->actual_channel_num = slot_num;
                serv_info->serv_user_info = 0;
                serv_info->serv_locator.extra_info.cache_info.cache_type =
                    LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH;

                serv_info->hybrid_serv_info.delivery_type_mask =
                    DVBSIM_GetServiceDeliveryType(ons_info.desc_info.desc.tag);
                serv_info->hybrid_serv_info.delivery_type =
                    DVBSIM_GetServiceDeliveryType(ons_info.desc_info.desc.tag);

                serv_info->serv_locator.extra_info.cache_info.cache_index =
                    slot_num;

                status = OK;
            }
        }
        else
        {
            status = SDBM_API_GetEPGServiceInfoByIndex(SDBMAdapter_GetHandle(),
                serv_info, slot_num, SDBM_ONSDB);
        }
    }

    return status;
}

STATUS ONSIM_CheckIfServiceLocatorIsInTable(_in_ LOCATOR* locator,
    _out_ BOOLEAN *serv_found,_out_ USHORT *serv_index)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT svc_slot = 0;
    BOOLEAN is_equal= FALSE;

    EPGE_ENTRY_DBG(("ONSIM_CheckIfServiceLocatorIsInTable"));

    if((locator != NULL) && (serv_found != NULL) && (serv_index != NULL))
    {
        svc_slot = locator->extra_info.cache_info.cache_index;
        EPGE_DBG(("ONSIM_CheckIfServiceLocatorIsInTable: Cache Type[%d] "
            "Cache Index [%d] ", locator->extra_info.cache_info.cache_type,
            svc_slot));

        switch (locator->extra_info.cache_info.cache_type)
        {
            case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
                for(count = 0; count < f_scan.ch_count; count++)
                {
                    is_equal = APPBASE_CompareDVBServiceRef(&locator->loc.srv_ref,
                        &(f_scan.ch_list[count].dvb_info.service_ref));
                    if(is_equal == TRUE)
                    {
                        *serv_index = count;
                        *serv_found = TRUE;
                        status = OK;
                        EPGE_DBG(("ONSIM_CheckIfServiceLocatorIsInTable:"
                            " Service found at Index = [%d]", count));
                        break;
                    }
                }
                break;

            case  LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                *serv_found = CheckIfServiceLocatorIsInTable(locator,
                    serv_index);
                break;

            default:
                break;
        }
    }
    EPGE_EXIT_DBG(("ONSIM_CheckIfServiceLocatorIsInTable"));
    return status;
}

BOOLEAN ONSIM_IsServiceAvailable(USHORT slot)
{
    BOOLEAN is_available = FALSE;

    SDBM_API_GetServiceAvailablityBySlot (SDBMAdapter_GetHandle(),
        slot, &is_available, SDBM_ONSDB);

    EPGE_DBG(("ONSIM_IsServiceAvailable: is_available[%lu]", is_available));
    return is_available;
}

STATUS ONSIM_GetServiceWithChannelNumber(_in_ USHORT channel_num,
    _out_ ONS_SERVICE_INFO *ons_info, _in_ BOOLEAN find_nearest_serv)
{
    STATUS status = ERROR;

    EPGE_DBG(("ONSIM_GetServiceWithChannelNumber: Parameter: Channel Number=%u",
        channel_num));

    if (NULL != ons_info)
    {
        status = GetServiceWithChannelNumber(channel_num, ons_info,
            find_nearest_serv);
    }

    return status;
}

STATUS ONSIM_GetFirstBroadcasterNetworkService(_out_ LOCATOR *serv_loc,
    _in_ SERVICE_TYPE svc_type)
{
    STATUS status = ERROR;

    if ((NULL != serv_loc) && (TRUE == CLIENT_IsBATServicesSubsetOfOtherNetwork()))
    {
        status = SDBM_API_GetFirstBroadcasterNetworkService(
                SDBMAdapter_GetHandle(), serv_loc, svc_type, SDBM_ONSDB);
    }

    EPGE_DBG(("ONSIM_GetFirstBroadcasterNetworkService: status[%d]", status));
    return status;
}


void ONSIM_ReOrderScannedServicesAccordingToNIT(void)
{
    USHORT  srv_idx = 0;
    USHORT  count = 0;
    SCAN_CHANNEL_LIST temp;

    EPGE_ENTRY_DBG(("ONSIM_ReOrderScannedServicesAccordingToNIT"));

    /* If tag is not equal to NETWORK_DVB_EX then return here as we will do
     * sorting on getting BAT */
    if (f_scan.type_tag == NETWORK_DVB_EX)
    {
        for (srv_idx = 1; srv_idx < f_scan.ch_count; ++srv_idx)
        {
            for (count = (f_scan.ch_count -1) ; count >= srv_idx ; --count)
            {
                if((f_scan.ch_list[count -1].pseudo_channel_no) >
                    (f_scan.ch_list[count].pseudo_channel_no))
                {
                    memmove(&temp, &(f_scan.ch_list[count -1]), sizeof(temp));
                    memmove(&(f_scan.ch_list[count -1]), &(f_scan.ch_list[count]),
                        sizeof(temp));
                    memmove(&(f_scan.ch_list[count]), &temp, sizeof(temp));
                }
            }
        }
    }

    PRINT_SCANNED_LIST();

    EPGE_EXIT_DBG(("ONSIM_ReOrderScannedServicesAccordingToNIT"));
}

STATUS ONSIM_ReOrderOtherNetworkServicesAccordingToBAT(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ONSIM_ReOrderOtherNetworkServicesAccordingToBAT"));
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    PROFILE_InitialiseUserInfo(FALSE, SERVICE_CACHE_TYPE_MASK_FTA);
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
    status = ENGAPIOnSimCommitOtherNetworkServiceList();

    FAVOURITES_CheckAndUpdateList();
    BLOCKED_CheckAndUpdateList();

    EPGE_EXIT_DBG(("ONSIM_ReOrderOtherNetworkServicesAccordingToBAT"));
    return status;
}

STATUS ONSIM_GetOtherNetworkServiceLastStorageTime(_out_ ULONG *time_in_sec)
{
    STATUS status = ERROR;

    if (NULL != time_in_sec)
    {
        status = SDBM_API_GetONSLastStorageTime(SDBMAdapter_GetHandle(),
            time_in_sec);
    }
    return status;
}

/* Finds Service with the given service locator in the Cache*/
BOOLEAN ONSIM_IsOtherNetworkServiceStored(_in_ LOCATOR* locator,
    _out_ USHORT *slot)
{
    STATUS status = ERROR;
    USHORT stored_slot = INVALID_ONS_SERVICE_INDEX;
    BOOLEAN is_stored = FALSE;

    if ((NULL != slot) && (NULL != locator))
    {
        status = SDBM_API_GetOtherNetworkServiceStoredStatus(
            SDBMAdapter_GetHandle(), locator, &stored_slot, &is_stored);

        if(OK == status)
        {
            *slot = stored_slot;
        }
    }

    EPGE_DBG(("ONSIM_IsOtherNetworkServiceStored: is_stored[%ld]",
        is_stored));
    return is_stored;
}

/** This function return true if the third party services are Supported .
    Otherwise returns false */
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

    EPGE_DBG(("ONSIM_IsOtherNetworkServicesSupported is_supported = %d",
        is_supported));
    return is_supported;
}

STATUS ONSIM_GetDeliveryList(_in_ UBYTE delivery_tag, _in_out_ USHORT *max_num_ts,
    _out_ DELIVERY_DESC *delivery_desc)
{
    STATUS status = ERROR;

    if ((NULL != max_num_ts) && (NULL != delivery_desc))
    {
        status = SDBM_API_GetONSDeliveryList(SDBMAdapter_GetHandle(), max_num_ts,
            delivery_desc, delivery_tag);
    }

    EPGE_DBG(("ONSIM_GetDeliveryList: status[%d]", status));
    return status;
}

SCAN_INFO* ONSIM_GetScannedServiceContainer(void)
{
    return &f_scan;
}

STATUS ONSIM_GetServiceInfo(_in_ LOCATOR *loc, _out_ ONS_SERVICE_INFO *ons_info)
{
    STATUS status = ERROR;
    USHORT ons_index = 0;

    if ((NULL != loc) && (NULL != ons_info))
    {
        status = GetOnsInfoFromList(loc, ons_info);
        if (loc->extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH)
        {
            ons_index = (USHORT)(loc->extra_info.cache_info.cache_index);
            ons_info->epg_svc_info.pseudo_ch = f_scan.ch_list[ons_index].pseudo_channel_no;
            ons_info->desc_info = f_scan.desc_list[f_scan.ch_list[ons_index].desc_index].desc_info;
        }
        else if (loc->extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_STORED)
        {
            if (status == OK)
            {
                ons_info->epg_svc_info.pseudo_ch =
                    ONSIM_GetPseudoChannelNumberAtSlotIndex(loc->extra_info.cache_info.cache_index);
            }
        }
    }

    return status;
}

STATUS ONSIM_NewBatReceived(void)
{
    STATUS status = ERROR;
    
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    status = ENGAPIOnSimCommitOtherNetworkServiceList();
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

    return status;
}

USHORT ONSIM_GetNumberOfStoredServices(void)
{
    USHORT num_of_services = 0;

    SDBM_API_GetNumOfServices (SDBMAdapter_GetHandle(), &num_of_services,
        SDBM_ONSDB);

    EPGE_DBG(("ONSIM_GetNumberOfStoredServices: num_of_services = %d",
        num_of_services));
    return num_of_services;
}

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
BOOLEAN ONSIM_IsNitVerChangedForMFN(void)
{
    STATUS status = ERROR;
    BOOLEAN is_version_changed = TRUE;
    UBYTE version_number = 0;
    UBYTE stored_version = 0;

    status = DVBSIM_GetCurrentTableVersion(NIT, &version_number);
    SDBM_API_GetNITActualVersionFromDB(SDBMAdapter_GetHandle(), &stored_version);

    if (status == OK)
    {
        if (version_number == stored_version)
        {
            is_version_changed = FALSE;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ONSIM_IsNitVerChangedForMFN: Unable to get "
            "Version - status[%d]", status));
    }

    return is_version_changed;
}

void ONSIM_HandleMFNAlternateFreqLocked(_in_ ULONG event, _in_ void *payload)
{
    STATUS            status              = ERROR;
    ULONG             frequency           = 0;
    USHORT            transport_stream_id = 0;
    USHORT            network_id          = 0;
    DELIVERY_TYPE     delivery_type = DELIVERY_TYPE_INVALID;
    PL_MFN_ALTERNATE_FREQUENCY_LOCKED    *mfn_payload    = NULL;
    PL_MFN_ALTERNATE_FREQUENCY_LOCKED_EX *mfn_payload_ex = NULL;

    if (payload != NULL)
    {
        if(event == EV_MFN_ALTERNATE_FREQUENCY_LOCKED)
        {
            mfn_payload = (PL_MFN_ALTERNATE_FREQUENCY_LOCKED*)payload;
            transport_stream_id = mfn_payload->transport_stream_id;
            network_id = mfn_payload->network_id;
            frequency = mfn_payload->frequency_locked;
            delivery_type = DELIVERY_TYPE_TERRESTRIAL;
        }

        else if(event == EV_MFN_ALTERNATE_FREQUENCY_LOCKED_EX)
        {
            mfn_payload_ex = (PL_MFN_ALTERNATE_FREQUENCY_LOCKED_EX*)payload;
            transport_stream_id = mfn_payload_ex->transport_stream_id;
            network_id= mfn_payload_ex->network_id;
            frequency = GetTerrestrialFrequencyFromPayload(mfn_payload_ex);
            delivery_type = GetStoredDeliveryType(mfn_payload_ex->delivery.tag);
        }

        EPGE_DBG(("ONSIM_HandleMFNAlternateFreqLocked: Ts[%d] Nw[%d] "
            "Alternate Freq Locked[%d] ", transport_stream_id, network_id, frequency));
        status = SwapBestMFNFreq(transport_stream_id, network_id,
            frequency, delivery_type);
    }
    if (status == OK)
    {
        ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_FTA);
    }
}

void ONSIM_GetNITActualDeliveryCount(_in_ UBYTE delivery_tag,
    _in_out_ NETWORK_SEARCH_PARAM *network_search_param)
{
    STATUS          status                  = ERROR;
    ULONG           num_of_del_in_long      = 0;
    UBYTE           num_of_delivery_desc    = 0;
    USHORT          del_index               = 0;
    USHORT network_id = 0;

    if(network_search_param != NULL)
    {
        status = ENGAPIStorageGetNetworkId(&network_id);
        if(status == OK)
        {
            status = APIGetNumberOfDeliveryDescriptors(network_id, delivery_tag,
                &num_of_del_in_long);
            if ((status == OK) && (num_of_del_in_long > 0))
            {
                if (num_of_del_in_long > ONS_MAX_DELIVERY_DESC_LIST)
                    num_of_delivery_desc = ONS_MAX_DELIVERY_DESC_LIST;
                else
                    num_of_delivery_desc = (UBYTE)num_of_del_in_long;

                    for (del_index = 0; del_index < num_of_delivery_desc;
                        del_index++)
                    {
                        network_search_param->
                            delivery_descriptor_list[del_index].tag = delivery_tag;
                    }
                    status = APIGetDeliveryDescriptors(network_id,
                        network_search_param->delivery_descriptor_list,
                        &num_of_delivery_desc);
                    if(status == OK)
                    {
                        SortDeliveryDescriptorList(
                            network_search_param->delivery_descriptor_list,
                            num_of_delivery_desc);
                        network_search_param->no_of_ter_deliveries_in_nit =
                            RemoveDuplicateDeliveryDescriptors(
                                network_search_param->delivery_descriptor_list,
                                num_of_delivery_desc);
                    }
            }
        }
    }
    EPGE_DBG(("ONSIM_GetNITActualDeliveryCount: delivery_tag = %d, "
        "delivery_tag count = %d", delivery_tag,
        network_search_param->no_of_ter_deliveries_in_nit));
}
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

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
        EPGE_DBG(("ONSIM_IsHomeSatelliteNetwork:network_id = %u\n",network_id));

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

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
STATUS ONSIM_BuildATSCTerrestrialDeliveryList(_in_ ATSC_TERRESTRIAL_NETWORK_INFO* atsc_ter_nw_info,
                                            _out_ NETWORK_SEARCH_PARAM *search_param)
{
    STATUS              status          = ERROR;
    USHORT              desc_index      = 0;
    ULONG               freq            = 0;
    DELIVERY_DESC*      delivery_list   = NULL;

    if ((atsc_ter_nw_info != NULL) &&
        (search_param != NULL))
    {
        delivery_list = search_param->delivery_descriptor_list;
        freq = atsc_ter_nw_info->start_freq;
        do
        {
            delivery_list[desc_index].tag = ATSC_TERRESTRIAL_DELIVERY_TAG;
            delivery_list[desc_index].network.atsc_terrestrial_delivery.frequency = freq;
            delivery_list[desc_index].network.atsc_terrestrial_delivery.modulation =
                                                    atsc_ter_nw_info->modulation;
            freq += atsc_ter_nw_info->step_freq;
            desc_index++;
        }while((freq <= atsc_ter_nw_info->end_freq) && (atsc_ter_nw_info->step_freq != 0) &&
               (desc_index < EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS));

        search_param->delivery_desc_num = desc_index;
        status = OK;
    }
    return status;
}
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
USHORT ONSIM_CopyServices(_in_ FILTERED_ONS_SEARCH_LIST *filterd_ons_search_list,
    _in_ USHORT oper_mask)
{
    STATUS status = ERROR;
    USHORT  num_copied_services = 0;

    EPGE_ENTRY_DBG(("ONSIM_CopyServices"));

    if (filterd_ons_search_list != NULL)
    {
        status = CopyServicesToONS(filterd_ons_search_list, oper_mask,
            &num_copied_services);

        if (status == OK)
        {
            if (oper_mask & LIST_COPY_AND_HIDE_NOT_FOUND_SERVICES_MASK)
            {
                status = SDBM_API_CopyHideNotFoundServicesInONS(
                    SDBMAdapter_GetHandle());
            }
        }
    }

    EPGE_DBG(("ONSIM_CopyServices: Copied Services[%d]", num_copied_services));
    EPGE_EXIT_DBG(("ONSIM_CopyServices"));

    return num_copied_services;
}
#endif  /* FEATURE_OPTIMIZED_SERVICE_LIST */

STATUS ONSIM_CreateFilteredList(SDBM_FILTERED_LIST *filtered_list,
    EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA * sort_criteria)
{
    STATUS status = ERROR;

    if ((NULL != filtered_list) && (NULL != filter) && (NULL != sort_criteria))
    {
        status = SDBM_API_CreateFilteredList(SDBMAdapter_GetHandle(),
            filtered_list, filter, sort_criteria, SDBM_ONSDB);
    }

    EPGE_DBG(("ONSIM_CreateFilteredList: status[%d]", status));
    return status;
}

STATUS ONSIM_GetStoredServiceNameBySlot(_in_ USHORT slot_index,
    _out_ UBYTE *service_name, _in_out_  USHORT *size)
{
    STATUS status = ERROR;

    if ((NULL != service_name) && (NULL != size))
    {
        status = SDBM_API_GetServiceNameBySlot(SDBMAdapter_GetHandle(),
            slot_index, service_name, size);
    }

    return status;
}

USHORT ONSIM_GetMaxStoredONSByDeliveryType(_in_ ULONG del_type)
{
    USHORT max_stored_ons = 0;

    EPGE_ENTRY_DBG(("ONSIM_GetMaxStoredONSByDeliveryType"));

    max_stored_ons = SDBM_API_GetMaxStoredONSByDeliveryType(del_type);
    EPGE_DBG(("ONSIM_GetMaxStoredONSByDeliveryType: count[%d]", max_stored_ons));
    EPGE_EXIT_DBG(("ONSIM_GetMaxStoredONSByDeliveryType"));
    return max_stored_ons;
}

/* ---------------------------------------------------------------------------*/
/* -------------------------------------Static Functions----------------------*/
/* ---------------------------------------------------------------------------*/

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

    SDBM_API_RegisterNITOthersInfo(SDBMAdapter_GetHandle(), TRUE, NULL);
    SDBM_API_RegisterNITOthersInfo(SDBMAdapter_GetHandle(), FALSE, NULL);

    EPGE_EXIT_DBG(("UpdateFTANITTable"));
}

/* Gets the extended service info */
static STATUS GetExtendedServiceInfo(_in_ LOCATOR *serv_loc,
    _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info)
{
    STATUS status = ERROR;
    ONS_SERVICE_INFO ons_info = {{{0}}};
    USHORT length = 0;

    if( (serv_loc != NULL) && (ext_service_info != NULL) )
    {
        status = GetOnsInfoFromList(serv_loc, &ons_info);
    }

    if(status == OK)
    {
        APIStrLen((const UBYTE *)(ons_info.short_name), &length);
        if(length > ext_service_info->title_length)
        {
            length = ext_service_info->title_length;
        }

        APIStrnCpy((UBYTE *)(ext_service_info->title),
                   (const UBYTE *)(ons_info.short_name), length);
        ext_service_info->title_length = (UBYTE)length;
        EPGE_DBG(("GetExtendedServiceInfo: "
            "ONSInfo is retrieved from the list - Service Name [%s]",
            ons_info.short_name));
    }
    else
    {
        EPGE_ERROR_DBG(("GetExtendedServiceInfo: "
            "Invalid other Network Service information retrieved"));
    }

    return status;
}


/* */
static STATUS GetOnsInfoFromList(_in_ LOCATOR * loc,
    _in_ ONS_SERVICE_INFO *ons_info)
{
    STATUS status = ERROR;
    USHORT ons_index = 0;
    SERVICE_REF svc_ref = {0};
    BOOLEAN compare = FALSE;
    LOCATOR_CACHE_DATA loc_cache = {0};

    loc_cache = loc->extra_info.cache_info;

    EPGE_DBG(("GetOnsInfoFromList: locator cache type = [%ld] "
        "service index in list = [%ld]",
        loc_cache.cache_type, loc_cache.cache_index));

    if(loc_cache.cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH)
    {
        ons_index = (USHORT)(loc_cache.cache_index);
        if(ons_index < f_scan.ch_count)
        {
            svc_ref = f_scan.ch_list[ons_index].dvb_info.service_ref;
            compare = APPBASE_CompareDVBServiceRef(&(loc->loc.srv_ref), &svc_ref);
        }

        for(ons_index = 0; ((ons_index < f_scan.ch_count) && (compare == FALSE));
            ons_index++)
        {
            svc_ref = f_scan.ch_list[ons_index].dvb_info.service_ref;
            compare = APPBASE_CompareDVBServiceRef(&(loc->loc.srv_ref), &svc_ref);
            loc_cache.cache_index = ons_index;
        }

        if(compare == TRUE)
        {
            GetScanServiceAtIndex(loc_cache.cache_index, ons_info);
            status = OK;
        }
    }
    else if(loc_cache.cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_STORED)
    {
        status = SDBM_API_GetONSInfoFromLocator(SDBMAdapter_GetHandle(), loc,
                    ons_info);

        EPGE_DBG(("GetOnsInfoFromList: ONSInfo is retrived from the stored list"
            " - status = [%d]", status));
    }

    return status;
}

/* This function TRUE if the given service index matches the given service type.*/
static BOOLEAN CheckIfServiceTypeMatches(_in_ ULONG service_type,
    _in_ ULONG service_type_mask)
{
    BOOLEAN ch_with_svc_type_found = FALSE;
    ULONG svc_type_mask = SERV_TYPE_MASK_UNKNOWN;

    svc_type_mask = DVBSIM_ServTypeMaskFromServType(service_type);

    if ((svc_type_mask !=  SERV_TYPE_MASK_UNKNOWN)
        && ((service_type_mask & svc_type_mask) == svc_type_mask))
    {
        ch_with_svc_type_found = TRUE;
    }

    return ch_with_svc_type_found;
}

static BOOLEAN CheckIfCATypeMatches(_in_ UBYTE ca_type, _in_ ULONG ca_type_mask)
{
    BOOLEAN ch_found  = FALSE;

    ch_found  = DVBSIM_ProcessServiceCAType(ca_type_mask,ca_type);

    return ch_found;
}

static STATUS AcquireSearchFilterList(_in_ SCAN_INFO *scan,
    _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
    _in_ DVB_SERVICE_FILTER *srv_filter, _out_ UBYTE* filter_list_index)
{
    STATUS status = ERROR;
    UBYTE fltr_index = INVALID_FILTER_LIST_INDEX;
    BOOLEAN is_list_found = FALSE;

    /* Check if the required filtered service list is already available */
    for (fltr_index = 0; ((fltr_index < EPGE_MAX_ONS_SEARCH_SERVICE_LISTS_SUPPORTED)
        && (!is_list_found)); fltr_index++)
    {
        if (scan->filter_list[fltr_index].in_use &&
            scan->filter_list[fltr_index].user_list_type == user_list_type)
        {
            switch (user_list_type)
            {
                case OTHER_NETWORK_SERVICE_USER_LIST_TYPE_AUTO:
                    if ((scan->filter_list[fltr_index].dvb_service_filter.serv_type_mask
                            == srv_filter->serv_type_mask) &&
                        (scan->filter_list[fltr_index].dvb_service_filter.ca_type_mask
                            == srv_filter->ca_type_mask))
                    {
                        *filter_list_index = fltr_index;
                        is_list_found = TRUE;
                    }
                    break;

                case OTHER_NETWORK_SERVICE_USER_LIST_TYPE_MANUAL:
                    *filter_list_index = fltr_index;
                    is_list_found = TRUE;
                    break;

                default:
                    EPGE_ERROR_DBG(("AcquireSearchFilterList: Invalid List Type"));
                    break;
            }
        }
    }

    /* Check if any filter list is free */
    if (!is_list_found)
    {
        for (fltr_index = 0;
            fltr_index < EPGE_MAX_ONS_SEARCH_SERVICE_LISTS_SUPPORTED && !is_list_found;
            fltr_index++)
        {
            if (!scan->filter_list[fltr_index].in_use)
            {
                *filter_list_index = fltr_index;
                is_list_found = TRUE;
                EPGE_DBG(("AcquireSearchFilterList: Filtered List found - "
                    "filter index = [%d]", fltr_index));
            }
        }
    }

    if (is_list_found)
    {
        status = OK;
    }

    return status;
}

static STATUS PopulateSearchFilterList(_in_ SCAN_INFO *scan,
    _in_ UBYTE filter_index)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT filtered_count = 0;
    ULONG service_type = SERV_TYPE_MASK_UNKNOWN;
    FILTERED_ONS_SEARCH_LIST *filter_list = NULL;
    BOOLEAN is_matching = TRUE;
    UBYTE free_ca_mode = 0;

    filter_list = &scan->filter_list[filter_index];

    if (filter_list->user_list_type == OTHER_NETWORK_SERVICE_USER_LIST_TYPE_AUTO)
    {
        EPGE_DBG(("PopulateSearchFilterList: Total Scanned services [%d] ",
            scan->ch_count));
        for (count = 0, filtered_count = 0; count < scan->ch_count; count++)
        {
            service_type = scan->ch_list[count].dvb_info.service_type;
            /* If the service type filter is set, then check if service
               type matches, if the service type filter is not set, add
               all the channels to the filtered list */
            if ((filter_list->dvb_service_filter.filter_mask &
                    DVB_SERVICE_FILTER_MASK_SERVICE_TYPE)
                    == DVB_SERVICE_FILTER_MASK_SERVICE_TYPE)
            {
                is_matching = CheckIfServiceTypeMatches(service_type,
                    filter_list->dvb_service_filter.serv_type_mask);
            }

            if (is_matching == TRUE)
            {
                if ((filter_list->dvb_service_filter.filter_mask &
                        DVB_SERVICE_FILTER_MASK_CA_TYPE)
                        == DVB_SERVICE_FILTER_MASK_CA_TYPE)
                {
                    free_ca_mode = (scan->ch_list[count].dvb_info.free_ca_mode == 0)?
                        CA_TYPE_FTA : CA_TYPE_SCRAMBLED;
                    is_matching = CheckIfCATypeMatches(free_ca_mode,
                        filter_list->dvb_service_filter.ca_type_mask);
                }
            }

            if (is_matching == TRUE)
            {
                /* Add current slot number to filter_array if the service type matches*/
                scan->filter_list[filter_index].mark_cache_index[filtered_count]
                    = count;
                filtered_count++;
            }
        }
        scan->filter_list[filter_index].num_services = filtered_count;
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("PopulateSearchFilterList: Unsupported list type [%d]",
            filter_list->user_list_type));
    }
    return status;
}

/* Creates the service list based on the DVB Service Filter */
static STATUS CreateSearchServiceList(_in_ SCAN_INFO *scan,
        _in_ USHORT user_list_type, _in_ DVB_SERVICE_FILTER* svc_filter,
        _out_ ULONG *list_size)
{
    STATUS                  status          =   ERROR;
    UBYTE                   filter_index    =   0;

    status = AcquireSearchFilterList(scan, user_list_type, svc_filter, &filter_index);
    if (status == OK)
    {
        memset(&scan->filter_list[filter_index], 0, sizeof(FILTERED_ONS_SEARCH_LIST));
        scan->filter_list[filter_index].dvb_service_filter = *svc_filter;
        scan->filter_list[filter_index].user_list_type = user_list_type;
        status = PopulateSearchFilterList(scan, filter_index);
        if (status == OK)
        {
            scan->filter_list[filter_index].in_use = TRUE;
            *list_size = scan->filter_list[filter_index].num_services;
            EPGE_DBG(("CreateSearchServiceList: Search List created of size = [%ld]"
                " filter index = [%d] ", *list_size, filter_index));
        }
        else
        {
            EPGE_ERROR_DBG(("CreateSearchServiceList: Service List population failed "));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("CreateSearchServiceList: Unable to acquire filtered list "));
    }
    return status;
}

/* Destroy the service list */
static void DestroySearchServiceList(_in_ SCAN_INFO *scan,
    _in_ USHORT user_list_type, _in_ DVB_SERVICE_FILTER* srv_filter)
{
    STATUS status = ERROR;
    UBYTE filter_index = INVALID_FILTER_LIST_INDEX;

    status = AcquireSearchFilterList(scan, user_list_type, srv_filter,
        &filter_index);
    if (status == OK)
    {
        scan->filter_list[filter_index].in_use = FALSE;
    }
    else
    {
        EPGE_ERROR_DBG(("DestroySearchServiceList: Unable to acquire filter list"));
    }
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/* Process the search string based on the Service Filter
service_index is used to get service name from cache in dvbsim module*/
static BOOLEAN ProcessOnsSearchStringWithSlot(
    _in_ EPG_SERVICE_LIST_FILTER *filter, _in_ USHORT slot)
{
    STATUS status = ERROR;
    USHORT title_len = EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME;
    BOOLEAN add_to_filtered_list = FALSE;
    UBYTE srv_title[EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME + 1] = {0};

    if (slot != INVALID_ONS_SERVICE_INDEX)
    {
        status = GetONServiceNameBySlot(slot, srv_title, &title_len);

        if (status == OK)
        {
                add_to_filtered_list = SERVICEQUERY_ProcessSearchString(
                srv_title,
                EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME,
                filter->search_string,
                filter->string_search_criteria);
        }
    }

    return add_to_filtered_list;
}

static BOOLEAN ProcessServiceGenre(_in_ USHORT slot,
    _in_ DVB_SERVICE_GENRE_INFO *service_genre_info)
{
    BOOLEAN is_matches = FALSE;

    SDBM_API_ProcessONSGenre(SDBMAdapter_GetHandle(), service_genre_info, slot,
        &is_matches);

    return is_matches;
}

static BOOLEAN ProcessService(_in_ SERVICE_REF *service_ref,
    _in_ SERVICE_TYPE service_type, _in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _in_ EPG_SERVICE_LIST_FILTER *filter, _in_ SERV_INFO *serv_info)
{
    BOOLEAN add_to_filtered_list = TRUE;
    DVB_SERVICE_FILTER_MASK svc_filter_mask = DVB_SERVICE_FILTER_MASK_NONE;
    ULONG svc_type_mask = SERV_TYPE_MASK_UNKNOWN ;
    UBYTE satellite_id = {0};
    USHORT nw_id_indx = 0;
    BOOLEAN nw_id_matched = FALSE;
    USHORT slot_num = INVALID_ONS_SERVICE_INDEX;

    svc_filter_mask = filter->filter_mask;

    if(add_to_filtered_list == TRUE)
    {
     if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_START_CHANNEL) ==
      DVB_SERVICE_FILTER_MASK_START_CHANNEL)
     {
         add_to_filtered_list = DVBSIM_ProcessStartChannelNumber((ULONG)(pseudo_ch),
            filter->start_chan_num);
         EPGE_DBG(("ProcessService:DVBSIM_ProcessStartChannelNumber is_add_to_list[%d]",
             add_to_filtered_list));
     }
    }

     if(add_to_filtered_list == TRUE)
     {
         if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_END_CHANNEL) ==
          DVB_SERVICE_FILTER_MASK_END_CHANNEL)
         {
             add_to_filtered_list = DVBSIM_ProcessEndChannelNumber(
                (ULONG)(pseudo_ch),filter->end_chan_num);
             EPGE_DBG(("ProcessService:DVBSIM_ProcessEndChannelNumber is_add_to_list[%d]",
                 add_to_filtered_list));
         }
     }
     if(add_to_filtered_list == TRUE)
     {
         if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_TYPE) ==
            DVB_SERVICE_FILTER_MASK_SERVICE_TYPE )
         {
             svc_type_mask = DVBSIM_ServTypeMaskFromServType(service_type);
             if((filter->serv_type_mask & svc_type_mask) != svc_type_mask)
             {
                 add_to_filtered_list    = FALSE;
                 EPGE_DBG(("ProcessService:DVBSIM_ServTypeMaskFromServType "
                    "is_add_to_list[%d] serv_type_mask[0x%lx:0x%lx]",
                     add_to_filtered_list, filter->serv_type_mask, svc_type_mask));
             }
         }
     }
     if(add_to_filtered_list == TRUE)
     {
         if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_CA_TYPE) ==
            DVB_SERVICE_FILTER_MASK_CA_TYPE)
         {
             add_to_filtered_list = DVBSIM_ProcessServiceCAType(
                filter->ca_type_mask, serv_info->free_ca_mode);
         }
     }
     if (add_to_filtered_list == TRUE)
     {
         if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_EIT_INFO) ==
            DVB_SERVICE_FILTER_MASK_EIT_INFO)
         {
             add_to_filtered_list = DVBSIM_ProcessEITInfo(filter->eit_info,
                serv_info);
             EPGE_DBG(("ProcessService:DVBSIM_ProcessEITInfo is_add_to_list[%d]",
                 add_to_filtered_list));
         }
     }

     if (add_to_filtered_list == TRUE)
     {
         if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE) ==
            DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE)
         {
             GetSatelliteIdFromChannelNumber(pseudo_ch,&satellite_id);
             /* loop through list. if satellite_id matches with any of the list
              * values then to the filtered list */
             for (nw_id_indx = 0; nw_id_indx < filter->nw_id_info.nw_id_list_size;
                nw_id_indx++)
             {
                 if (satellite_id == filter->nw_id_info.nw_id_list[nw_id_indx])
                 {
                     nw_id_matched = TRUE;
                     break;
                 }
             }
             if (((TRUE == nw_id_matched) &&
                (FALSE == filter->nw_id_info.include_flag)) ||
                ((FALSE == nw_id_matched) &&
                (TRUE == filter->nw_id_info.include_flag)))
             {
                 add_to_filtered_list = FALSE;
             }
        }
    }

     if (add_to_filtered_list == TRUE)
     {
         if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE) ==
            DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
         {
            slot_num = ONSIM_GetSlotIndexFromChannelNumber(pseudo_ch, FALSE);
            if (slot_num != INVALID_ONS_SERVICE_INDEX &&
                ONSIM_IsServiceAvailable(slot_num) == TRUE)
            {
                SDBM_API_GetONSDeliveryTypeMatchingStatus(
                    SDBMAdapter_GetHandle(), filter->delivery_type_mask, slot_num,
                    &add_to_filtered_list);

                EPGE_DBG(("ProcessService:ProcessDeliveryType is_add_to_list[%d]",
                    add_to_filtered_list));
            }
        }
    }

    return add_to_filtered_list;
}


/* Process the search string based on the Service Filter
pseudo_ch is used to get service name from core*/
static BOOLEAN ProcessOnsSearchString(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _in_ EPG_SERVICE_LIST_FILTER *filter)
{
    STATUS status = ERROR;
    USHORT title_len = EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME;
    USHORT slot = INVALID_ONS_SERVICE_INDEX;

    BOOLEAN add_to_filtered_list = FALSE;
    UBYTE srv_title[EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME + 1] = {0};

    slot = GetSlotIndexFromChannelNumber(pseudo_ch, FALSE);
    if (slot != INVALID_ONS_SERVICE_INDEX)
    {
         status = GetONServiceNameBySlot(slot, srv_title, &title_len);

        if (status == OK)
        {
            add_to_filtered_list = SERVICEQUERY_ProcessSearchString(
                srv_title, EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME,
                filter->search_string, filter->string_search_criteria);
        }
    }

    return add_to_filtered_list;
}

static void GetSatelliteIdFromChannelNumber(_in_ USHORT channel_num,
    _out_ UBYTE* satellite_id)
{
    ONS_SERVICE_INFO epg_svc_info = {{{0}}};
    LOCATOR service_locator = {0};

    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_INVALID;
    USHORT slot_num = INVALID_ONS_SERVICE_INDEX;
    STATUS status = ERROR;

    if (NULL != satellite_id)
    {
        slot_num  = GetSlotIndexFromChannelNumber(channel_num, FALSE);
        if ((slot_num != INVALID_ONS_SERVICE_INDEX) &&
            (ONSIM_IsServiceAvailable(slot_num) == TRUE))
        {
            status = GetServiceLocatorAtSlot(slot_num, &service_locator);

            if(OK == status)
            {
                status = GetOnsInfoFromList(&service_locator, &epg_svc_info);

                delivery_type = GetStoredDeliveryType(
                    epg_svc_info.desc_info.desc.tag);

                if ((DELIVERY_TYPE_SATELLITE == delivery_type) && (status == OK))
                {
                    *satellite_id = epg_svc_info.desc_info.satellite_id;
                }
            }
        }
    }

    EPGE_DBG(("GetSatelliteIdFromChannelNumber: status[%d]", status));
}


#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

static void GetScanServiceAtIndex(_in_ USHORT service_index,
    _out_ ONS_SERVICE_INFO *ons_info)
{
    SCAN_DELIVERY_LIST *delivery = NULL;
    DVB_SERVICE_GENRE_INFO *genre_info = NULL;
    USHORT desc_index = 0;
    USHORT genre_idx = 0;

    desc_index = f_scan.ch_list[service_index].desc_index;
    delivery = &f_scan.desc_list[desc_index];

    ons_info->epg_svc_info.serv_locator.extra_info.cache_info.cache_index =
        service_index;

    ons_info->epg_svc_info.serv_locator.extra_info.cache_info.cache_type =
        LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH;

    ons_info->epg_svc_info.serv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    ons_info->epg_svc_info.serv_locator.loc.srv_ref =
        f_scan.ch_list[service_index].dvb_info.service_ref;

    ons_info->epg_svc_info.serv_info.eitpf_flag =
        f_scan.ch_list[service_index].dvb_info.eitpf_flag;

    ons_info->epg_svc_info.serv_info.eitsc_flag =
        f_scan.ch_list[service_index].dvb_info.eitsc_flag;

    ons_info->epg_svc_info.serv_info.free_ca_mode =
        f_scan.ch_list[service_index].dvb_info.free_ca_mode;

    ons_info->epg_svc_info.serv_info.running_status =
        f_scan.ch_list[service_index].dvb_info.running_status;

    ons_info->epg_svc_info.serv_type =
    f_scan.ch_list[service_index].dvb_info.service_type;

    ons_info->epg_svc_info.pseudo_ch = f_scan.ch_list[service_index].pseudo_channel_no;

    memcpy(ons_info->short_name, f_scan.ch_list[service_index].dvb_info.short_name,
        BYTES_DVB_CHANNEL_NAME_LEN);

    ons_info->xtv_record_replay_info =
        f_scan.ch_list[service_index].xtv_record_replay_info;
    genre_info = &ons_info->epg_svc_info.service_genre;
    genre_info->genre_list_size = f_scan.ch_list[service_index].num_of_genres;

    for (genre_idx = 0; ((BYTES_SERVICE_GENRE_LEN > genre_idx) &&
            (genre_idx < f_scan.ch_list[service_index].num_of_genres));
            genre_idx++)
    {
        genre_info->genre_list[genre_idx] =
            (ULONG)f_scan.ch_list[service_index].service_genre_bytes[genre_idx];
    }

    ons_info->desc_info.desc = delivery->desc_info.desc;
    ons_info->desc_info.satellite_id = delivery->desc_info.satellite_id;
}

static BOOLEAN CheckIfServicePresentInScanList(_in_ SERVICE_REF *srv_ref)
{
    USHORT ch_index = 0;
    BOOLEAN is_matching = FALSE;

    for (ch_index = 0; ch_index < f_scan.ch_count; ch_index++)
    {
        if (APPBASE_CompareDVBServiceRef(srv_ref,
            &f_scan.ch_list[ch_index].dvb_info.service_ref) == TRUE)
        {
            is_matching = TRUE;
            break;
        }
    }

    return is_matching;
}

#ifdef FEATURE_SATELLITE_SUPPORT
static BOOLEAN IsExcludeScannedServices(_in_ USHORT scanned_network_id)
{
    STATUS status = ERROR;
    USHORT local_index = 0;
    USHORT num_of_item = 0;
    USHORT *scan_exclude_network_id = NULL;
    BOOLEAN exclude_scanned_services = FALSE;

    EPGE_DBG(("IsExcludeScannedServices(): scanned_network_id = %u",
        scanned_network_id));

    status = CLIENT_GetServiceScanExcludeNetworkID(&num_of_item,
        &scan_exclude_network_id);
    EPGE_DBG(("IsExcludeScannedServices() status = %u, num_of_item = %u",
        status,num_of_item));

    if(status == OK)
    {
        for(local_index = 0 ; local_index < num_of_item ; local_index++)
        {
            if(scan_exclude_network_id[local_index] == scanned_network_id)
            {
                exclude_scanned_services = TRUE;
                break;
            }
        }
    }

    return exclude_scanned_services ;
}

/* Generates the transport stream id for a single scan.
   Implementation of CQ168251.
   ---------------------------
 - Transport stream id needs to be generated before every single scan which is
   unique to a given transport stream.

 - If the transport stream has been searched for earlier, then the same tsid is
   used. Else, a new transport stream id is generated which is one greater than
   the last tsid used.

 - In case of the overflow of the tsid (65530), the tsid is reset to the default
   value and all the stored services are removed starting a fresh scan.

*/
static USHORT GenerateSingleScanTSID(_in_ DELIVERY_DESC *tuning_data)
{
    USHORT          last_tsid           = 0;
    DELIVERY_DESC   delivery_desc       = {0};
    BOOLEAN         compare             = FALSE;
    DELIVERY_TYPE   delivery_type       = DELIVERY_TYPE_MAX;
    STATUS          status              = ERROR;
    USHORT          ts_id               = 0;
    USHORT          network_id          = 0;
    USHORT          num_ons_ts          = 0;
    USHORT          generated_ts_id   = 0;
    BOOLEAN         is_tsid_generated = FALSE;

    delivery_type = GetStoredDeliveryType(tuning_data->tag);
    num_ons_ts = GetTotalDeliveryCount(MASK_DELIVERY_COUNT_ALL);

    status = SDBM_API_ONSDeliveryIteratorInit(SDBMAdapter_GetHandle(),
        delivery_type);
    if (status == OK)
    {
        while ((status =/*intentional*/ SDBM_API_ONSDeliveryIteratorNext(
            SDBMAdapter_GetHandle(), &ts_id, &network_id, &delivery_desc)) == OK)
        {
            if(ts_id > last_tsid)
            {
                last_tsid = ts_id;
            }

            TRANSPORTSTREAM_CompareSATDeliveryDescriptor(&delivery_desc,
                &tuning_data[0], &compare);

            if (compare == TRUE)
            {
                /* Transport stream already present, reuse the existing tsid */
                generated_ts_id = ts_id;
                is_tsid_generated = TRUE;
                break;
            }
        }
    }

    if (is_tsid_generated == FALSE)
    {
        if(last_tsid == OTHER_NETWORKS_MAX_TSID)
        {
            /* tsid reached max range, so reset tsid and remove all stored services*/
            last_tsid = OTHER_NETWORKS_DEFAULT_TSID;
            ENGAPIOnSimResetOtherNetworkServices();
        }

        if(num_ons_ts > 0 && generated_ts_id < last_tsid)
        {
            if(OTHER_NETWORKS_DEFAULT_TSID > (last_tsid + 1))
            {
                    generated_ts_id = OTHER_NETWORKS_DEFAULT_TSID;
            }
            else
            {
                    generated_ts_id = (last_tsid + 1);
            }
        }
        else
        {
            /* There are no stored services  */
                    generated_ts_id = OTHER_NETWORKS_DEFAULT_TSID;
        }
        EPGE_DBG(("GenerateSingleScanTSID: New transport stream id is created "
            "- generated_ts_id[%d]", generated_ts_id));
        is_tsid_generated = TRUE;
    }

    return generated_ts_id;
}

static BOOLEAN IsTransportStreamStored(_in_ DELIVERY_DESC *tuning_data,
    _out_ USHORT *found_ts_id)
{
    BOOLEAN is_ts_stored = FALSE;

    SDBM_API_GetTransportStreamStoredStatus(SDBMAdapter_GetHandle(),
        tuning_data, &is_ts_stored, found_ts_id);

    EPGE_DBG(("IsTransportStreamStored: is_ts_stored[%d]",
        is_ts_stored));
    return is_ts_stored;
}

static STATUS NewSatelliteTsFound(_in_ DELIVERY_DESC *desc,
    _in_ NETWORK_SEARCH_SCAN_TYPE scan_type)
{
    STATUS status = ERROR;
    USHORT onsim_index = 0;
    BOOLEAN is_found = FALSE;
    DELIVERY_DESC delivery_desc = {0};

    if (scan_type == NETWORK_SEARCH_SCAN_TYPE_SINGLE)
    {
        /* Single Scan */
        f_search_ts_id = GenerateSingleScanTSID(desc);
        status = OK;
    }
    else
    {
        /* Auto Scan */
        /* Step 1: look for the delivery desc first in the list of stored transponders */
        is_found = IsTransportStreamStored(desc, &f_search_ts_id);
        if (is_found == FALSE)
        {
            /* TS has not been stored already - get the delivery from client */
            for (onsim_index = 0; onsim_index < f_net_config.num_network_ts - 1;
                onsim_index++)
            {
                memcpy(&delivery_desc,
                    &(f_client_net_info.ts_list[onsim_index].ts_delivery_descriptor),
                    sizeof(DELIVERY_DESC));

                TRANSPORTSTREAM_CompareSATDeliveryDescriptor(&delivery_desc, desc,
                    &is_found);
                if (is_found == TRUE)
                {
                    f_search_ts_id = f_client_net_info.ts_list[onsim_index].ts_tid;
                    status = OK;
                    break;
                }
            }
        }

        if (is_found == FALSE)
        {
            /* TS not found in stored list and client list, might be a
               user TP which is added in auto scan for which all channels
               are deleted from the stored list - generate */
            f_search_ts_id = GenerateSingleScanTSID(desc);
            status = OK;
        }
    }
    return status;
}

static USHORT GetTotalDeliveryCount(_in_ ULONG count_mask)
{
    USHORT total_delivery_count = 0;

    SDBM_API_GetTotalDeliveryCountFromONS(SDBMAdapter_GetHandle(), count_mask,
        &total_delivery_count);

    EPGE_DBG(("GetTotalDeliveryCount: total_delivery_count[%d]",
        total_delivery_count));
    return total_delivery_count;
}
#endif /* FEATURE_SATELLITE_SUPPORT */

static BOOLEAN CheckIfFilterMatches(_in_ DVB_CHANNEL_INFO *dvb_info,
    _in_ NETWORK_SEARCH_PARAM *search_param)
{
    BOOLEAN is_matching = FALSE;

    switch (search_param->scan_mode)
    {
        case NETWORK_SEARCH_SCAN_MODE_FTA:
            if (dvb_info->free_ca_mode == 0)
                is_matching = TRUE;
            break;

        case NETWORK_SEARCH_SCAN_MODE_CAS:
            if (dvb_info->free_ca_mode != 0)
                is_matching = TRUE;
            break;

        case NETWORK_SEARCH_SCAN_MODE_ALL:
            is_matching = TRUE;
            break;

        default:
            EPGE_ERROR_DBG(("CheckIfFilterMatches: Unknown Type  Scanmode = %d",
                search_param->scan_mode));
            break;
    }
    return is_matching;
}

static STATUS CopyUniqueServices(_in_ LOCATOR *locator,
    _in_ ONS_SERVICE_INFO *epg_svc_info)
{
    STATUS status = ERROR;
    USHORT slot_num = INVALID_ONS_SERVICE_INDEX;

    if ((NULL != locator) && (NULL != epg_svc_info))
    {
        status = SDBM_API_AppendNewServiceInDB(SDBMAdapter_GetHandle(),
            (void *)epg_svc_info, &slot_num, SDBM_ONSDB);

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
        if (status == OK)
        {
            CheckAdditionalDelivery(locator, epg_svc_info);
        }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
    }

    EPGE_DBG(("CopyUniqueServices: status[%d]", status));
    return status;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static STATUS CopyServicesToONS(
    _in_ FILTERED_ONS_SEARCH_LIST *filterd_ons_search_list, _in_ USHORT copy_type,
    _out_ USHORT *copied_services)
{
    STATUS status = ERROR;
    USHORT num_services = 0;
    USHORT service_index = 0;
    USHORT slot = 0;
    USHORT cache_index = 0;
    USHORT mark_cache_index = 0;
    ONS_SERVICE_INFO ons_info = {{{0}}};

    LOCATOR locator = {0};
    BOOLEAN is_service_found = FALSE;
    BOOLEAN is_marked = FALSE;

    num_services = filterd_ons_search_list->num_services;

    EPGE_DBG(("CopyServicesToONS: Search list size[%d]", num_services));

    for (service_index = 0; service_index < num_services; service_index++)
    {
        mark_cache_index = filterd_ons_search_list->mark_cache_index[service_index];
        cache_index = SERVICE_INDEX(mark_cache_index);
        is_marked  = IS_SERVICE_MARKED(mark_cache_index);

        EPGE_DBG(("CopyServicesToONS: cache_index[%d] marked state[%d]",
            cache_index, is_marked));

        if ((IS_ALL_COPY(copy_type)) ||
            ((IS_ONLY_MARKED_COPY(copy_type)) && (is_marked == TRUE)))
        {
            GetScanServiceAtIndex(cache_index, &ons_info);

            locator.loc.srv_ref = ons_info.epg_svc_info.serv_locator.loc.srv_ref;
            locator.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH;
            locator.extra_info.cache_info.cache_index = cache_index;

            is_service_found = ENGAPIOnSimIsOtherNetworkServiceStored(&locator, 0, &slot);

            if (is_service_found == TRUE)
            {
                status = SDBM_API_UpdateExistingServicesInONS(SDBMAdapter_GetHandle(),
                    slot, &ons_info);
            }
            else
            {
                status = GetOnsInfoFromList(&locator, &ons_info);
                if(OK == status)
                {
                    status = CopyUniqueServices(&locator, &ons_info);
                    if (OK == status)
                    {
                        (*copied_services)++;
                    }
                }
            }

            if (status != OK)
            {
                break;
            }
        }
    }

    return status;
}
#endif  /* FEATURE_OPTIMIZED_SERVICE_LIST */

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

static void GetEPGServiceFilterFromDVBServiceListFilter(
    _in_ DVB_SERVICE_FILTER * dvb_serv_filter,
    _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE ons_user_list_type,
    _out_ EPG_SERVICE_LIST_FILTER * epg_serv_filter)
{
    SERVICEQUERY_GetEPGServiceFilterFromDVBServiceListFilter(dvb_serv_filter,
        epg_serv_filter);

    if (ons_user_list_type == OTHER_NETWORK_SERVICE_USER_LIST_TYPE_MANUAL)
    {
        epg_serv_filter->list_type = EPG_SERVICE_LIST_TYPE_MANUAL;
    }
    else
    {
        epg_serv_filter->list_type = EPG_SERVICE_LIST_TYPE_AUTO;
    }
}

static STATUS GetONServiceNameBySlot(_in_ USHORT slot, _out_ UBYTE *srv_name,
    _in_out_ USHORT *name_len)
{
    LOCATOR serv_loc = {0};
    STATUS status = ERROR;

    if (INVALID_ONS_SERVICE_INDEX != slot)
    {
        status = GetServiceLocatorAtSlot(slot, &serv_loc);
        if (OK == status)
        {
            status = ENGAPIOnSimGetServiceName(&serv_loc, srv_name, name_len);
        }
    }
    return status;
}

static USHORT GetSlotIndexFromChannelNumber(_in_ USHORT pseudo_channel_num,
    _in_ BOOLEAN find_nearest_serv)
{
    USHORT slot_num = INVALID_ONS_SERVICE_INDEX;

    SDBM_API_GetSlotIndexFromChannelNumber(SDBMAdapter_GetHandle(),
        pseudo_channel_num, find_nearest_serv, &slot_num, SDBM_ONSDB);

    EPGE_DBG(("GetSlotIndexFromChannelNumber: slot_num[%d]", slot_num));
    return slot_num;
}

static USHORT GetPseudoChannelNumberAtSlotIndex(_in_ USHORT slot)
{
    STATUS status = ERROR;
    USHORT pseudo_channel_num = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;

    status = SDBM_API_GetPseudoChannelNumberAtSlotIndex(SDBMAdapter_GetHandle(),
        slot, &pseudo_channel_num, SDBM_ONSDB);

    EPGE_DBG(("GetPseudoChannelNumberAtSlotIndex: pseudo_channel_num[%d]",
        pseudo_channel_num));
    return pseudo_channel_num;
}

static STATUS GetServiceLocatorAtSlot(_in_ USHORT slot,
    _out_ LOCATOR *service_locator)
{
    STATUS status = ERROR;

    status = SDBM_API_GetLocatorByIndex (SDBMAdapter_GetHandle(),
        service_locator, slot, SDBM_ONSDB);

    EPGE_DBG(("GetServiceLocatorAtSlot: status[%d] slot[%d]", status, slot));
    return status;
}

static STATUS GetServiceWithChannelNumber(_in_ USHORT channel_num,
    _out_ ONS_SERVICE_INFO *ons_info, _in_ BOOLEAN find_nearest_serv)
{
    USHORT slot_num = INVALID_ONS_SERVICE_INDEX;
    STATUS status = ERROR;

    if (NULL != ons_info)
    {
        slot_num  = GetSlotIndexFromChannelNumber(channel_num,
            find_nearest_serv);

        if (slot_num != INVALID_ONS_SERVICE_INDEX)
        {
            status = SDBM_API_GetONSInfoAtSlot(SDBMAdapter_GetHandle(), slot_num,
                ons_info);
        }
    }

    EPGE_DBG(("GetServiceWithChannelNumber: status[%d] @ slot_num[%d]",
        status, slot_num));
    return status;
}

static BOOLEAN CheckIfServiceLocatorIsInTable(_in_ LOCATOR *locator,
    _out_ USHORT *slot)
{
    USHORT slot_id = INVALID_ONS_SERVICE_INDEX;
    STATUS status = ERROR;
    BOOLEAN serv_found = FALSE;

    status = SDBM_API_IsServiceRefIsInDb(SDBMAdapter_GetHandle(), locator,
        &serv_found, &slot_id, SDBM_ONSDB);

    if (OK == status)
    {
        *slot = slot_id;
    }

    EPGE_DBG(("CheckIfServiceLocatorIsInTable: is serv_found[%d] @ slot_id[%d]",
        serv_found, slot_id));
    return serv_found;
}

static STATUS AddServiceAtStoredFilteredList(_in_ LOCATOR* loc,
    _in_ USHORT svc_index, _in_ EPG_SERVICE_LIST_FILTER* svc_filter)
{
    ONS_SERVICE_INFO epg_svc_info = {{{0}}};
    STATUS status = ERROR;

    status = ONSTORE_AddServiceAtFilteredList(loc, svc_index, svc_filter,
        &epg_svc_info);

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
    if (OK == status)
    {
        CheckAdditionalDelivery(loc, &epg_svc_info);
    }
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */

    return status;
}

static DELIVERY_TYPE GetStoredDeliveryType(_in_ UBYTE delivery_tag)
{
    DELIVERY_TYPE type = DELIVERY_TYPE_MAX;

    SDBM_API_GetONSStoredDeliveryType(delivery_tag, &type);
    EPGE_DBG(("GetStoredDeliveryType: delivery type[%d]", type));
    return type;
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
            SDBM_API_UpdateNITActualIDInONSDB(SDBMAdapter_GetHandle(), NIT,
                table_params.network_id);

            status = APIGetTableVersion(NIT, &table_params, &version_number, xconn);
            EPGE_DBG(("MFNDoPostProcess: New NIT Vesrion for nw id [%d] "
                "xconn [%d] is [%d]", table_params.network_id, xconn,
                version_number));
            if (status == OK)
            {
                SDBM_API_UpdateTableVersionInONSDB(SDBMAdapter_GetHandle(), NIT,
                    version_number);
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

                f_searched_delivery_desc_list = APIMalloc(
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
    SDBM_DELIVERY_BUCKET *bucket = NULL;
    USHORT bucket_index = 0;
    USHORT scan_index = 0;
    SDBM_DELIVERY delivery_info = {0};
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
    SDBM_DELIVERY_BUCKET *bucket = NULL;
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

static SDBM_DELIVERY_BUCKET* GetEPGDeliveryBucket(_in_ DELIVERY_TYPE delivery_type)
{
    STATUS status = ERROR;
    SDBM_DELIVERY_BUCKET *bucket = NULL;

    status = SDBM_API_GetEPGDeliveryBucket(SDBMAdapter_GetHandle(), delivery_type,
        &bucket);

    EPGE_DBG(("GetEPGDeliveryBucket: status [%d]", status));
    return bucket;
}

static USHORT GetMfnNextIndexFromDelivery(_in_ SDBM_DELIVERY* delivery_info)
{
    STATUS status = ERROR;
    USHORT next_index = 0;

    status = SDBM_API_GetMfnNextIndexFromDelivery(SDBMAdapter_GetHandle(),
        delivery_info, &next_index);

    EPGE_DBG(("GetMfnNextIndexFromDelivery: status[%d] next_index[%d]",
        status, next_index));
    return next_index;
}

static USHORT GetUsageCount(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index)
{
    USHORT count = 0;

    SDBM_API_GetEPGDeliveryBucketUsageCount(SDBMAdapter_GetHandle(), bucket,
        bucket_index, &count);

    EPGE_DBG(("GetUsageCount: count[%d]", count));
    return count;
}

static BOOLEAN IsFoundInMFNScan(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index)
{
    BOOLEAN is_found = FALSE;

    SDBM_API_IsFoundInMFNScan(SDBMAdapter_GetHandle(), bucket, bucket_index,
        &is_found);

    EPGE_DBG(("IsFoundInMFNScan: is_found[%ld]", is_found));
    return is_found;
}

static STATUS GetDeliveryInfo(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _out_ SDBM_DELIVERY* delivery_info)
{
    return SDBM_API_GetEPGDeliveryInfo(SDBMAdapter_GetHandle(), bucket,
        bucket_index, delivery_info);
}

static BOOLEAN IsAdditionalDelivery(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index)
{
    BOOLEAN is_add_delvery = FALSE;

    SDBM_API_IsAdditionalDeliveryInEPGDeliveryBucket(SDBMAdapter_GetHandle(),bucket,
                bucket_index, &is_add_delvery);

    EPGE_DBG(("IsAdditionalDelivery: is_additional_delivery[%ld]",
        is_add_delvery));
    return is_add_delvery;
}

static BOOLEAN IsTsNwIdMatching(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ USHORT ts_id, _in_ USHORT network_id)
{
    BOOLEAN is_matching = FALSE;

    SDBM_API_GetTsNwIdMatchingStatus(SDBMAdapter_GetHandle(), bucket,
        bucket_index, ts_id, network_id, &is_matching);

    EPGE_DBG(("IsTsNwIdMatching: is_matching[%ld]", is_matching));
    return is_matching;
}

static BOOLEAN IsFreqMatchOrLastInMFN(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ ULONG frequency)
{
    BOOLEAN is_matching = FALSE;

    SDBM_API_GetFreqMatchOrLastInMFN(SDBMAdapter_GetHandle(), bucket,
        bucket_index, frequency, &is_matching);

    EPGE_DBG(("IsFreqMatchOrLastInMFN: is_matching[%ld]", is_matching));
    return is_matching;
}

static void SwapBestMFNFreqInONSDB(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index, _in_ ULONG frequency)
{
    SDBM_API_SwapBestMFNFreq(SDBMAdapter_GetHandle(), bucket, bucket_index,
        frequency);
}

static void TerRemoveMfnDeliverySignalValue(_in_ SDBM_DELIVERY_BUCKET* bucket,
    _in_ USHORT bucket_index)
{
    SDBM_API_TerRemoveMfnDeliverySignalValue(SDBMAdapter_GetHandle(),
        bucket, bucket_index);
}

static SDBM_DELIVERY_BUCKET* FindDeliveryBucketForSlot(_in_ USHORT slot,
    _in_ DELIVERY_TYPE type, _out_ USHORT* slot_in_bucket_ptr)
{
    STATUS status = ERROR;
    SDBM_DELIVERY_BUCKET *bucket = NULL;

    status = SDBM_API_FindDeliveryBucketForSlot(SDBMAdapter_GetHandle(), slot,
        type, &bucket, slot_in_bucket_ptr);

    EPGE_DBG(("FindDeliveryBucketForSlot: status[%d] slot_in_bucket_ptr[%d]",
        status, *slot_in_bucket_ptr));
    return bucket;
}


/* Find if there is any change needed for the TS in the list based on the
   scan results */
static BOOLEAN CheckIfAdditionalDeliveryFoundInScan( _in_ SCAN_INFO *scan,
    _in_ USHORT scan_index, _in_ SDBM_DELIVERY *delivery_info)
{
    DELIVERY_DESC_INFO *desc_info = NULL;
    SDBM_DELIVERY_BUCKET *bucket = NULL;
    USHORT next_index = ONS_INVALID_SLOT_ID;
    USHORT bucket_index = ONS_INVALID_SLOT_ID;
    BOOLEAN is_all_matching = FALSE;
    USHORT num_of_mfn_del_per_ts = 1; /* Starts with 1 */
    USHORT matching_del_count = 0;
    SDBM_DELIVERY next_delviery = {0};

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
    _in_ SDBM_DELIVERY next_delviery)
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

