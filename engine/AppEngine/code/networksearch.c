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
*  Task/Module Name    :  Network Search Module                               *
*  File Name           :  NetworkSearch.c                                     *
*  Author              :  Ruchid                                       		  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Network Search               *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   ruchid  $$Date:   Oct 10 2008 18:30:02  $ 	  *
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
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_eve.h"
#include "api_ffs.h"
#include "appevent.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"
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
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "istorage.h"
#include "favourites.h"
#include "blocked.h"
#include "onsim.h"
#include "system.h"
#include "cablescan.h"
#include "stream.h"
#include "remotebook.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "purchase.h"

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "service_api.h"
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
#include "dcssprgm.h"
#endif

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#include "clientdef.h"

/* For Logger */
#include "applog.h"

/*Macros*/

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_NETWORKSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define MAX_NUMBER_OF_SERVICES_PER_TS (100)
#define MAX_SCAN_DELIVERY_DESC_LIST (255)

#ifdef FEATURE_DCSS_REPROGRAMMING

#define DCSS_INVALID_STAGE  (0xFF)
#endif

#ifdef FEATURE_SARFT_SUPPORT
#define BAT_ACQUIRED_NONE   (0x00)
#define BAT_ACQUIRED        (0x01)  /* BAT sub table acquired */
#define BAT_FINISHED        (0x02)  /* All BAT is acquired */

typedef enum _NETWORK_SEARCH_SCAN_STATE
{
    NETWORK_SEARCH_SCAN_STATE_NONE,
    NETWORK_SEARCH_SCAN_STATE_DISCOVERY,/*NIT and BAT Acquired*/
    NETWORK_SEARCH_SCAN_STATE_SCAN, /*SDT Acquired*/
}NETWORK_SEARCH_SCAN_STATE;

typedef struct _NETWORK_SEARCH_CONTEXT
{
    BOOLEAN     nit_acquired;
    UBYTE       bat_acquired;
    BOOLEAN     ts_found;
    NETWORK_SEARCH_SCAN_STATE   scan_state;
}NETWORK_SEARCH_CONTEXT;

static NETWORK_SEARCH_CONTEXT f_network_search_context = {0};
static DELIVERY_DESC f_network_search_delivery_desc = {0};
#endif

typedef struct _MULTI_NW_SEARCH_INFO
{
    UBYTE       num_of_nw_configured;
    UBYTE       current_idx;
    BOOLEAN     is_in_progress;
    BOOLEAN     is_aborted_by_epg;
    BOOLEAN     is_satellite_mapping;
    NETWORK_SEARCH_PARAM search_param[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NETWORK_INFO)];
    NETWORK_INFO network_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NETWORK_INFO)];
    NETWORK_MAPPING_INFO    nw_mapping;
}MULTI_NW_SEARCH_INFO;

/* Variable to hold the Stream Decoder stop pending status */
static BOOLEAN f_is_tune_requested = FALSE;

extern char* strstrci (const char *src_str, const char *search_str);

/***************************Global variables*************************/

/* used to store the search parmaters */
static NETWORK_SEARCH_PARAM f_network_search_param;

/* used to store the search results */
static NETWORK_SEARCH_RESULT f_network_search_result;

/* used to store the current search mode  */
static NETWORK_SEARCH_STATE f_search_state = NETWORK_SEARCH_STATE_NONE;

/* Used for controlling the processing of Network Serach Events processing in Engine. */
static BOOLEAN f_process_search_events = FALSE;

/* Used to identify if any service was found during the scan performed */
static BOOLEAN f_is_serv_found_in_last_scan = FALSE;

/* list of the delivery desc which home network search is started*/
static DELIVERY_DESC *f_network_del_desc_list = NULL;

/*The calllback object for the notification */
static NetworkSearchClBk f_notify_network_search_handler = NULL;

/*The calllback object for the notification */
static TMSNetworkSearchCallBack f_TMS_network_search_handler = NULL;

#ifdef FEATURE_DCSS_REPROGRAMMING
static NotifyScanStatusCallBack  f_notify_TMS_network_search_handler = NULL;
static NotifyScanStatusHandler  f_notify_network_search_dcss_handler = NULL;
static DCSS_REPROGRAMMING_STATUS f_DCSS_scan_status = DCSS_STATUS_NONE;
#endif

static BOOLEAN f_ter_home_ts_found = FALSE;

static TAG *f_serv_list_buff = NULL;

static MULTI_NW_SEARCH_INFO f_multi_nw_search = {0};

/******************************* Static Function Prototypes  ********************************/

static STATUS ProcessSearchStart(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS ProcessSearchProgress(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS ProcessNewTSFoundEx(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS ProcessNewTSFound(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS ProcessHomeTSFound(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS ProcessHomeTSNITAcquired(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS ProcessSearchStop(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS RegisterMemoryForScanning(void);
static STATUS ProcessChannelsFound(_in_ void* payload);
static STATUS ProcessNewTSStatus(_in_ void* payload, _out_ SCAN_RESULT *result);

#ifdef ENABLE_EMD_SUPPORT
static void ProcessNewChannel(_in_ SCAN_RESULT *scan_result);
#else
static void ProcessNewChannel(_in_ CHANNEL_INFO_EX *pl);
#endif

static void ReleaseServiceListBuffer(void);

#if API == 40
static STATUS ProcessNetworkSearchXConnectionNewStatus(_in_ void *payload,
    _out_ SCAN_RESULT *result);
#endif

static BOOLEAN IsValidHomeTSRef(_in_ SERVICE_REF *svc_ref, _out_ USHORT *ts_stored_index);
static void populateHomeTSRef(_out_ NVRAM_HOME_TS_REF *home_ts_ref, _in_ USHORT max_size);

/* intializes the search module */
static STATUS SearchInit(_in_ NETWORK_SEARCH_PARAM *search_param , _in_ NETWORK_INFO *network_info,
    _in_ UBYTE start_index,_in_ BOOLEAN flush,_in_ BOOLEAN on_reboot)   ;

static void NotifyToApp(_in_ LOCATOR *loc, _in_ NETWORK_SEARCH_STATE search_state);

/* starts the network search */
static STATUS StartSearch(void);

/* set the search delivery descriptor list  to core */
static STATUS SetSearchTable(void);

/* stops the current network search */
static STATUS StopSearch(void);

/* Validates if search can be started or not */
static BOOLEAN IsStartSearchValid(void);

/* intializes the search module for the Other network search */
static STATUS OtherNetworkInit( _in_ NETWORK_INFO *network_info,
    _in_ UBYTE start_index, _in_ BOOLEAN flush);

/* intializes the search module for the Home network search */
static STATUS HomeNetworkInit(_in_ NETWORK_INFO *network_info, _in_ UBYTE start_index ,_in_ BOOLEAN on_reboot);

/* For enabling processing of Search Events sent by CORE. */
static void EnableEventProcessing(void);

/* For disabling processing of Search Events sent by CORE. */
static void DisableEventProcessing(void);

/* For querying if the Search Event sent by CORE has to be processed. */
static BOOLEAN IsEventProcessingEnabled(ULONG search_event);

static STATUS SetNetworkSearchConfigToCore(void);

static STATUS GetIndexOfDeliveryDescriptor(_in_ DELIVERY_DESC *desc_ref, _in_ ULONG front_end_type,
    _out_ USHORT *ts_stored_index, _out_ BOOLEAN *is_tag_changed);

/* initialized the search module for Auto Scan */
static STATUS HomeNetworkAutoScanInit(_in_ UBYTE start_index ,_in_ BOOLEAN on_reboot );

/* Initializes the search module for Manual Scan */
static STATUS HomeNetworkManualScanInit(_in_ NETWORK_INFO *network_info);

#ifdef FEATURE_SATELLITE_SUPPORT
/* gets the delivery descriptor from the client */
static STATUS GetSatelliteDeliveryDescriptorListFromClientOtherNetwork(
    SATELLITE_NETWORK_INFO *network_info, UBYTE start_index);

static void SatelliteIsHometransponderActive(_in_ SERVICE_REF *service,
                        _in_ TRANSPORT_STREAM home_trns_stream, _out_ BOOLEAN *is_home_transponder_active);
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
static STATUS CabSetNetworkSearchConfigToCore(_in_ STATUS linkage_validation,
                        _in_ TABLE_TYPE table_type, _in_ LINKAGE_REF linkage_ref,
                        _in_ STATUS table_validation, _in_ USHORT validation_tables);

static STATUS GetCableDeliveryDescriptorListFromClientOtherNetwork(
    PRESET_CABLE_NETWORK_INFO *network_info, UBYTE start_index);

static void CableIsHometransponderActive(_in_ SERVICE_REF *service,
                        _in_ TRANSPORT_STREAM home_trns_stream, _out_ BOOLEAN *is_home_transponder_active);
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
static STATUS TerSetNetworkSearchConfigToCore(void);

static STATUS CopyDeliveryDescriptor(_in_ UBYTE tag_to_scan, _in_ USHORT desc_list_index);

static STATUS ProcessTerrestrialSearchStop(_out_ SCAN_RESULT *result);

static void BuildTerrestrialDeliveryDescriptor(_in_ USHORT desc_list_index);

static UBYTE GetTagToScanFromScanMode(void);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
static void ConvertOldToNewChannelInfo(_in_ CHANNEL_INFO *ch_info,
                                    _out_ CHANNEL_INFO_EX *ch_info_ex);
#endif

static STATUS ProcessHomeNetworkSearchStop(_out_ SCAN_RESULT *result);

static STATUS ProcessOtherNetworkSearchStop(_out_ SCAN_RESULT *result);

static STATUS GetClientIndexOfDeliveryDescriptor (_in_ DELIVERY_DESC * desc_ref, _out_ USHORT * ep_index);

static STATUS NtwrkDelvryDescMemAlloc (_in_ USHORT del_desc_size);

static void NtwrkDelvryDescMemFree(void);

static STATUS PopulateDefaultDeliveryDesc(_in_ UBYTE start_index ,_in_ BOOLEAN on_reboot, _in_out_ USHORT *desc_list_index);

static STATUS PopulateDeliveryDescFromSrcNvram (_in_ UBYTE start_index ,_in_ BOOLEAN on_reboot, _in_out_ USHORT *desc_list_index);

static STATUS PopulateDeliveryDescForFallbackTSScan (_in_ BOOLEAN on_reboot, _in_out_ USHORT *desc_list_index);

static STATUS PopulateDeliveryDescFromSrcClient (_in_out_ USHORT *desc_list_index, _in_ USHORT max_ts);

static STATUS PopulateDeliveryDescFromNIT(_in_ USHORT network_id, _in_ USHORT  delivery_tag_type, _in_out_ USHORT *desc_list_index);

#if ((defined FEATURE_CABLE_SUPPORT) || (defined FEATURE_TERRESTRIAL_SUPPORT))
static STATUS SetTableConfigToCore(TABLE_TYPE table, USHORT bat_nit_id, UBYTE linkage);
#endif /* FEATURE_CABLE_SUPPORT || FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static void GetTerrestrialSecondaryTagDescCount(_out_ BOOLEAN *is_primary_ter_mfn_scan);
#endif

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
static STATUS SetSearchConfigurationForATSC(void);
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

#ifdef FEATURE_SARFT_SUPPORT
static STATUS ProcessNewNITFound(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS ProcessNewBATFound(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS ProcessNetworkSearchBATFinished(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS ProcessNewSDTFound(_in_ void *payload, _out_ SCAN_RESULT *result);
static STATUS ScanSDT(void);
static void ProcessSarftSearchStop(_out_ SCAN_RESULT *result);
#endif
static void PrintNetworkInformation(_in_ NETWORK_INFO *network_info, _in_ NETWORK_SEARCH_PARAM *nw_search_param, _in_ USHORT size);
static void PrintDelvryDescInfo(_in_ DELIVERY_DESC *delivery_desc, _in_ UBYTE num_of_delivery_desc,  _in_ USHORT  delivery_tag_type);
static void CopyMultiNetworkSearchInfo(_in_ NETWORK_SEARCH_PARAM *nw_search_param,
    _in_ NETWORK_INFO *network_information, _in_ USHORT configured_size);
static void ProcessNextNetworkSearchStart(_out_ SCAN_RESULT *result);
void NetworkSearchSetDCSSScanStatus(_in_ ULONG event);

static void MoveNextSatIdx(void);
static STATUS GetNextLnbIdx(_in_ NETWORK_MAPPING_INFO *nw_mapping, _in_out_ UBYTE *lnb_idx);
static STATUS GetNextDiseqIdx(_in_ NETWORK_MAPPING_INFO *nw_mapping, _in_out_ UBYTE *diseq_idx);
static STATUS SetDefaultSearchParams(_in_ NETWORK_SEARCH_PARAM *search_param);
static STATUS UpdateNewSignalDetectedInfo(void);
static STATUS ProcessNextSatelliteMapping(_out_ SCAN_RESULT *result);

/*********************External Functions Definition *********************/

/* Register the Network search */
void ENGAPINetworkSearchRegisterSearchHandler(_in_ NetworkSearchClBk clbkFunc)
{
    EPGE_ENTRY_DBG(("ENGAPINetworkSearchRegisterSearchHandler"));

    f_notify_network_search_handler = clbkFunc;

    EPGE_EXIT_DBG(("ENGAPINetworkSearchRegisterSearchHandler: Return "));
}
#ifdef FEATURE_DCSS_REPROGRAMMING
/*******************************************************************************
 *  Function Name : ENGAPINetworkSearchTMSRegisterSearchHandler
 *
 *  Description   : API to register the epgengine notification callback for scan evets.
 *                  This function coming under TMS case and not used by JNI
 *  Arguments In  : [in]callback function pointer
 *
 *  Returns       : None
 *
 *******************************************************************************/

void ENGAPINetworkSearchTMSRegisterSearchHandler(_in_ NotifyScanStatusCallBack  handler)
{
     EPGE_ENTRY_DBG(("ENGAPINetworkSearchTMSRegisterSearchHandler"));

     f_notify_TMS_network_search_handler = handler;

     EPGE_EXIT_DBG(("ENGAPINetworkSearchTMSRegisterSearchHandler"));

}

/*******************************************************************************
 * Function Name : ENGAPINetworkSearchRegisterDCSSSearchHandler
 *
 * Description   : API to register the epgengine notification callback for scan evets.
 *                 This function used by JNI which applicable for NON TMS
 *
 * Arguments In  : [in]callback function pointer
 * Returns       : None
 *
 * *******************************************************************************/

void ENGAPINetworkSearchRegisterDCSSSearchHandler(_in_ NotifyScanStatusHandler  handler)
{
     EPGE_ENTRY_DBG(("ENGAPINetworkSearchRegisterDCSSSearchHandler"));

     f_notify_network_search_dcss_handler = handler;

     EPGE_EXIT_DBG(("ENGAPINetworkSearchRegisterDCSSSearchHandler"));

}

#endif

/*******************************************************************************
 *  Function Name : ENGAPINetworkSearchTMSRegisterNetworkScanHandler
 *
 *  Description   : API to register the epgengine notification callback for network scan evets.
 *                  This function used in case of TMS.
 *  Arguments In  : [in]callback function pointer
 *
 *  Returns       : None
 *
 *******************************************************************************/

void ENGAPINetworkSearchTMSRegisterNetworkScanHandler(_in_ TMSNetworkSearchCallBack  handler)
{
     EPGE_ENTRY_DBG(("ENGAPINetworkSearchTMSRegisterNetworkScanHandler"));

     f_TMS_network_search_handler = handler;

     EPGE_EXIT_DBG(("ENGAPINetworkSearchTMSRegisterNetworkScanHandler"));

}

STATUS NetworkSearch_GetLockedTSIndex(_in_ ULONG front_end_type,_out_ USHORT *locked_ts_index)
{
    STATUS status = ERROR;
    USHORT startup_entrypoint_index = 0;

    EPGE_DBG(("NetworkSearch_GetLockedTSIndex"));
    if(locked_ts_index != NULL)
    {
        if(f_network_search_result.new_ts_found == TRUE)
        {
            *locked_ts_index = f_network_search_result.search_progress_count;
        }
        else
        {
            /* get the startup entry point index as stored in NVRAM */
            ENGAPIStorageGetStartupEntryPointIndex(&startup_entrypoint_index, front_end_type);

            *locked_ts_index = startup_entrypoint_index;
        }
        status = OK;
        EPGE_DBG(("NetworkSearch_GetLockedTSIndex: locked_ts_index:%d",*locked_ts_index));
    }
    EPGE_DBG(("NetworkSearch_GetLockedTSIndex status:%d",status));

    return status;
}


static void PrintDelvryDescInfo(_in_ DELIVERY_DESC *delivery_desc, _in_ UBYTE num_of_delivery_desc, _in_ USHORT delivery_tag_type)
{
#ifdef _DEBUG
    USHORT del_index = 0;
    UBYTE inet4[4] = {0};
    for (del_index = 0; del_index < num_of_delivery_desc; del_index++)
    {
        if(SATELLITE_DELIVERY_TAG == delivery_tag_type)
        {
            EPGE_DBG(("PopulateDeliveryDescFromNIT:: freq[%ld] sym[%ld] orb_pos[%d] mod[%d]\n",
                        delivery_desc[del_index].network.satellite.frequency,
                        delivery_desc[del_index].network.satellite.symbol_rate,
                        delivery_desc[del_index].network.satellite.orbital_position,
                        delivery_desc[del_index].network.satellite.modulation));
            EPGE_DBG((" fec_inn[%d] w_e_flag[%d] pola[%d]\n",
                        delivery_desc[del_index].network.satellite.FEC_inner,
                        delivery_desc[del_index].network.satellite.west_east_flag,
                        delivery_desc[del_index].network.satellite.polarisation));
        }
        else if(IP_DELIVERY_TAG == delivery_tag_type)
        {
            inet4[0] = (UBYTE)((delivery_desc[del_index].network.ip.address.ip_address.address.IPv4_Address) & 0x000000FF);
            inet4[1] = (UBYTE)(((delivery_desc[del_index].network.ip.address.ip_address.address.IPv4_Address) & 0x0000FF00) >> 8);
            inet4[2] = (UBYTE)(((delivery_desc[del_index].network.ip.address.ip_address.address.IPv4_Address) & 0x00FF0000) >> 16);
            inet4[3] = (UBYTE)(((delivery_desc[del_index].network.ip.address.ip_address.address.IPv4_Address) & 0xFF000000) >> 24);
            EPGE_DBG(("PopulateDeliveryDescFromNIT:: ip[%d.%d.%d.%d] port[%d]\n",
                        inet4[0], inet4[1], inet4[2], inet4[3], delivery_desc[del_index].network.ip.port));
        }
    }
#endif
}

static void PrintNetworkInformation(_in_ NETWORK_INFO *network_info, _in_ NETWORK_SEARCH_PARAM *nw_search_param, _in_ USHORT size)
{
#ifdef _DEBUG
    USHORT i = 0;
    EPGE_DBG(("****************NETWORK_INFO*****************"));

    for(i = 0; i < size; i++)
    {
        EPGE_DBG(("Index[%d] nw_info_type[%d]", i, network_info[i].network_info_type));
        if ((NULL != network_info) && (NETWORK_TYPE_SATELLITE == network_info[i].network_info_type))
        {
            EPGE_DBG(("Network Config: network_name[%s] network_id[%d] num_network_ts[%d] is_home_nw[%d]",
                network_info[i].network.satellite_network_info.network_config.network_name,
                network_info[i].network.satellite_network_info.network_config.network_id,
                network_info[i].network.satellite_network_info.network_config.num_network_ts,
                network_info[i].network.satellite_network_info.network_config.is_home_nw));
            EPGE_DBG(("LNB Config: lo1[%d] lo2[%d] sw_point[%d] polarisation_mode[%d] lnb_type[%d] invert[%d] orbital_position[%d] west_east_flag[%d] diseqc_port_mapped[%d] diseqc_satcr_no[%d]",
                network_info[i].network.satellite_network_info.lnb_config.lo1,
                network_info[i].network.satellite_network_info.lnb_config.lo2,
                network_info[i].network.satellite_network_info.lnb_config.sw_point,
                network_info[i].network.satellite_network_info.lnb_config.polarisation_mode,
                network_info[i].network.satellite_network_info.lnb_config.lnb_type,
                network_info[i].network.satellite_network_info.lnb_config.invert,
                network_info[i].network.satellite_network_info.lnb_config.orbital_position,
                network_info[i].network.satellite_network_info.lnb_config.west_east_flag,
                network_info[i].network.satellite_network_info.lnb_config.diseqc_port_mapped,
                network_info[i].network.satellite_network_info.lnb_config.diseqc_satcr_no));
            EPGE_DBG(("diseqc_mode[%d] info_index[%d] num_of_ts[%d]",
                network_info[i].network.satellite_network_info.diseqc_mode,
                network_info[i].network.satellite_network_info.info_index,
                network_info[i].network.satellite_network_info.num_of_ts));
        }
        EPGE_DBG(("*********************************************"));
        if (nw_search_param != NULL)
        {
            EPGE_DBG(("****************NETWORK_SEARCH_PARAM*****************"));
            EPGE_DBG(("Index[%d] search_type[%d] scan_type[%d] scan_mode[%d] network_info_type[%d] search_source[%d]"\
            "start_ts_index[%d] delivery_desc_num[%d] home_network_index[%d] start_index[%d] is_primary[%d] stop_scan_on_ts_found[%d]",i,
            nw_search_param[i].search_type, nw_search_param[i].scan_type, nw_search_param[i].scan_mode,
            nw_search_param[i].network_info_type, nw_search_param[i].search_source, nw_search_param[i].start_ts_index,
            nw_search_param[i].delivery_desc_num, nw_search_param[i].home_network_index, nw_search_param[i].start_index,
            nw_search_param[i].is_primary, nw_search_param[i].stop_scan_on_ts_found));
            EPGE_DBG(("*****************************************************"));
        }
    }
#endif
}

static void CopyMultiNetworkSearchInfo(_in_ NETWORK_SEARCH_PARAM *nw_search_param,
    _in_ NETWORK_INFO *network_information, _in_ USHORT configured_size)
{
    memset(&f_multi_nw_search, 0, sizeof(MULTI_NW_SEARCH_INFO));

    memcpy(&f_multi_nw_search.search_param, nw_search_param, sizeof(NETWORK_SEARCH_PARAM) * configured_size);
    memcpy(&f_multi_nw_search.network_info, network_information, sizeof(NETWORK_INFO) * configured_size);

    f_multi_nw_search.is_in_progress = TRUE;
    f_multi_nw_search.num_of_nw_configured = configured_size;

    PrintNetworkInformation(f_multi_nw_search.network_info, f_multi_nw_search.search_param, configured_size);
}

STATUS ENGAPINetworkSearchStartScan(_in_ NETWORK_SEARCH_PARAM *nw_search_param,
    _in_ NETWORK_INFO *network_information, _in_ BOOLEAN flush, _in_ USHORT configured_size)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPINetworkSearchStartScan"));

    if ((configured_size > 1) && (configured_size <= EPGE_NV_MAX_NETWORK_INFO))
    {
        CopyMultiNetworkSearchInfo(nw_search_param, network_information, configured_size);
    }

    if (IsStartSearchValid() == TRUE)
    {
        status = NetworkSearch_StartSearch(&nw_search_param[0],
            &network_information[0],
            nw_search_param[0].start_ts_index, flush, FALSE);
        EPGE_DBG(("ENGAPINetworkSearchStartScan:NetworkSearch_StartSearch flush[%d] status =[%d]", flush, status));

        EPGE_EXIT_DBG(("ENGAPINetworkSearchStartScan status = [%d]", status));
    }
    return status;
}

/* Starts the network search */
STATUS ENGAPINetworkSearchStartSearch(_in_ NETWORK_SEARCH_PARAM *search_param,
    _in_ NETWORK_INFO *network_info, _in_ UBYTE start_index, _in_ BOOLEAN flush)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPINetworkSearchStartSearch"));

    if (IsStartSearchValid() == TRUE)
    {
        search_param->is_primary = TRUE;
        status = NetworkSearch_StartSearch(search_param, network_info, start_index, flush, FALSE);

        EPGE_DBG(("ENGAPINetworkSearchStartSearch[NetworkSearch_StartSearch status =%d]", status));

        EPGE_EXIT_DBG(("ENGAPINetworkSearchStartSearch[ status = %d ]", status));
    }
    return status;
}

/* Stops the network search */
STATUS ENGAPINetworkSearchStopSearch(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPINetworkSearchStopSearch"));
    if (f_multi_nw_search.is_in_progress)
    {
        f_multi_nw_search.is_aborted_by_epg = TRUE;
    }
    status = StopSearch();

    EPGE_DBG(("ENGAPINetworkSearchStopSearch[StopSearch status %d]", status));

    EPGE_EXIT_DBG(("ENGAPINetworkSearchStopSearch"));
    return status;
}

/*TODO --NEED to improve the impelementaion which should be done with the service list creation module*/
BOOLEAN
	ENGAPINetworkSearchIsHometransponderActive(void)
	{

		TRANSPORT_STREAM    home_trns_stream 				= {{0}};
       	USHORT               		ts_index            					= 0;
        	BOOLEAN				is_home_transponder_active		= FALSE;
		XCONNECTION		xconn 							= XCONNECTION_INVALID;
		SERVICE_REF 		service 							= {0};
		SERVICE_STATUS 		service_status 					= SS_SERVICE_UNAVAILABLE;
		STATUS 				status 							= ERROR;
		USHORT entry_point_type = SATELLITE_DELIVERY_TAG;
		ULONG front_end_type = INVALID_FRONTEND;

        EPGE_ENTRY_DBG(("ENGAPINetworkSearchIsHometransponderActive"));

		ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
        entry_point_type = TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType(front_end_type);
		ENGAPIStorageGetStartupEntryPointIndex(&ts_index, front_end_type);
		ENGAPIStorageGetTransportStream (ts_index,
		    (TRANSPORT_STREAM*) &home_trns_stream, front_end_type);

		status = APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);
        EPGE_DBG(("ENGAPINetworkSearchIsHometransponderActive[APIGetXConnectionByType status =%d]",status));

		status = APICurrentServiceStatus (&service, &service_status, xconn);
        EPGE_DBG(("ENGAPINetworkSearchIsHometransponderActive[APICurrentServiceStatus status =%d]",status));

		switch(entry_point_type)
		{
			case SATELLITE_DELIVERY_TAG:
#ifdef FEATURE_SATELLITE_SUPPORT
                        EPGE_DBG(("ENGAPINetworkSearchIsHometransponderActive [SATELLITE_DELIVERY_TAG]"));
                        SatelliteIsHometransponderActive(&service, home_trns_stream, &is_home_transponder_active);
#endif /* FEATURE_SATELLITE_SUPPORT */
				break;

			case CABLE_DELIVERY_TAG:
#ifdef FEATURE_CABLE_SUPPORT
                        EPGE_DBG(("ENGAPINetworkSearchIsHometransponderActive [CABLE_DELIVERY_TAG]"));
                        CableIsHometransponderActive(&service, home_trns_stream, &is_home_transponder_active);
#endif /* FEATURE_CABLE_SUPPORT */
				break;
			default:
				EPGE_DBG(("ENGAPINetworkSearchIsHometransponderActive [ invalid sentry_point %d]",entry_point_type));
				break;
		}

		EPGE_DBG(("ENGAPINetworkSearchIsHometransponderActive [is_home_transponder_active %d]",is_home_transponder_active ));
        EPGE_EXIT_DBG(("ENGAPINetworkSearchIsHometransponderActive"));

		return is_home_transponder_active;
	}

STATUS ENGAPINetworkSearchIsNetworkScanInProgress(BOOLEAN *is_scan_in_progress)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPINetworkSearchIsNetworkScanInProgress"));

    if (NULL != is_scan_in_progress)
    {
        *is_scan_in_progress = NetworkSearch_IsSearchStarted();
        status = OK;
    }
    else
    {
        EPGE_DBG(("ENGAPINetworkSearchIsNetworkScanInProgress[NULL pointer passed]"));
    }
    EPGE_DBG(("ENGAPINetworkSearchIsNetworkScanInProgress[ *is_scan_in_progress = %d status =%d]",
        *is_scan_in_progress, status));

    EPGE_EXIT_DBG(("ENGAPINetworkSearchIsNetworkScanInProgress"));
    return status;
}

BOOLEAN ENGAPINetworkSearchIsServiceFoundInLastScan(void)
{
    EPGE_DBG(("ENGAPINetworkSearchIsServiceFoundInLastScan: Is service found = %d", f_is_serv_found_in_last_scan));
    return f_is_serv_found_in_last_scan;
}

STATUS ENGAPINetworkSearchIsHomeNetworkFound(_out_ BOOLEAN *is_home_network_found)
{
    STATUS status = ERROR;
    USHORT entry_point_type = SATELLITE_DELIVERY_TAG;

    EPGE_ENTRY_DBG(("ENGAPINetworkSearchIsHomeNetworkFound"));

    if(is_home_network_found != NULL)
    {
        entry_point_type = ENGAPITransportStreamGetEntryPointType();

        switch (entry_point_type)
        {
            case CABLE_DELIVERY_TAG:
#ifdef FEATURE_CABLESCAN
                *is_home_network_found = CABLESCAN_IsHomeNetworkFound();
                status = OK;
#endif /* FEATURE_CABLESCAN */
                break;

            case TERRESTRIAL_DELIVERY_TAG:
            case T2_TERRESTRIAL_DELIVERY_TAG:
                *is_home_network_found = f_ter_home_ts_found;
                status = OK;
                break;

            default :
                break;
        }
        EPGE_DBG((" ENGAPINetworkSearchIsHomeNetworkFound Home TS  = %d  [ status = %d]",*is_home_network_found,status));
    }

    EPGE_EXIT_DBG(("ENGAPINetworkSearchIsHomeNetworkFound"));
    return status;
}

/* Mapping of Satellite to LNB and Disecq port. Currently supports client configured only  */
STATUS ENGAPINetworkSearchStartMapping(_in_ NETWORK_SEARCH_PARAM *search_param,
    _in_ NETWORK_INFO *network_info, _in_ BOOLEAN flush)
{
    STATUS                  status              = ERROR;
    NETWORK_MAPPING_INFO    nw_mapping          = {0};

    EPGE_ENTRY_DBG(("ENGAPINetworkSearchStartMapping"));
    do
    {
        if ((NULL == search_param) || (NULL == network_info))
        {
            break;  /* Invalid param */
        }

        if (TRUE != IsStartSearchValid())
        {
            break;  /* scan in-progress */
        }

        if (OK != CLIENT_GetNetworkMappingInfo(&nw_mapping))
        {
            break;  /* Nothing configured */
        }

        if (search_param->network_info_type != nw_mapping.network_info_type)
        {
            break; /* Requested data not configured */
        }

        if ((NETWORK_TYPE_SATELLITE == nw_mapping.network_info_type) &&
            (0 != nw_mapping.network.sat_nw_info.no_of_sat) &&
            (0 != nw_mapping.network.sat_nw_info.no_of_tp) &&
            (0 != nw_mapping.network.sat_nw_info.no_of_lnb) &&
            (0 != nw_mapping.network.sat_nw_info.no_of_diseq))
        {
            status = ProcessNextSatelliteMapping(NULL);
        }

    }while(FALSE);

    EPGE_DBG(("status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPINetworkSearchStartMapping"));
    return status;
}

STATUS ENGAPINetworkSearchGetMappedInfo(_in_ USHORT nw_index, _out_ NETWORK_INFO* net_info)
{
    STATUS status           = ERROR;
    UBYTE count             = 0;

    EPGE_ENTRY_DBG(("ENGAPINetworkSearchGetMappedInfo"));

    if (net_info != NULL)
    {
        switch (net_info->network_info_type)
        {
            case NETWORK_TYPE_SATELLITE:
            {
                for (count = 0; count < EPGE_NV_MAX_NETWORK_INFO; count++)
                {
                    if ((count == nw_index) && (0 != f_multi_nw_search.network_info[count].network.satellite_network_info.network_config.network_id))
                    {
#ifdef SAFEC_LIB_SUPPORT
                        memcpy_s(net_info, sizeof(NETWORK_INFO), &(f_multi_nw_search.network_info[count]), sizeof(NETWORK_INFO));
#else /* ! SAFEC_LIB_SUPPORT */
                        memcpy(net_info, &(f_multi_nw_search.network_info[count]), sizeof(NETWORK_INFO));
#endif /* SAFEC_LIB_SUPPORT */
                        status = OK;
                        break;
                    }
                }
            }
            break;

            default:
                break;
        }
    }

    EPGE_DBG(("ENGAPINetworkSearchGetMappedInfo status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPINetworkSearchGetMappedInfo "));
    return status;
}

UBYTE ENGAPINetworkSearchGetMappedCount(void)
{
    UBYTE count = 0;
    UBYTE mapped_count = 0;

    EPGE_ENTRY_DBG(("ENGAPINetworkSearchGetMappedInfo"));

    for (count = 0; count < EPGE_NV_MAX_NETWORK_INFO; count++)
    {
        if (0 != f_multi_nw_search.network_info[count].network.satellite_network_info.network_config.network_id)
        {
            mapped_count++;
        }
    }

    EPGE_DBG(("ENGAPINetworkSearchGetMappedInfo mapped_count[%d]", mapped_count));
    EPGE_EXIT_DBG(("ENGAPINetworkSearchGetMappedInfo "));
    return mapped_count;
}

/************************ Functions Internal To AppEngine ******************************/

BOOLEAN NetworkSearch_IsSearchStarted(void)
{
    BOOLEAN search_started = TRUE;

    if ((f_search_state == NETWORK_SEARCH_STATE_STOP) || (f_search_state == NETWORK_SEARCH_STATE_NONE))
    {
        search_started = FALSE;
    }

    return search_started;
}

STATUS NetworkSearch_StartSearch(_in_ NETWORK_SEARCH_PARAM *search_param ,
    _in_ NETWORK_INFO *network_info, _in_ UBYTE start_index, _in_ BOOLEAN flush,
    _in_ BOOLEAN on_reboot)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_OK;

#ifdef FEATURE_CABLE_VOD
    if (CLIENT_PerformSGDAfterManualTune() == TRUE)
    {
        /*ULive01474381: Service Group Discovery fails when the STB boots without RF and doing Autoscan
        by connecting RF and triggering SGD. To acquire the SGD after Autoscan, all the existing SGD
        xconnections needs to be closed */
        EPGE_DBG(("NetworkSearch_StartSearch: SGD xconnection needs to be stopped before start scan"));
        APIStopCoreInternalXconn();
    }
    else
    {
        EPGE_DBG(("NetworkSearch_StartSearch: SGD xconnection need not to be stopped before start scan"));
    }
#endif /*FEATURE_CABLE_VOD*/

    status = SearchInit(search_param, network_info, start_index, flush, on_reboot);
    if (status != OK)
    {
        EPGE_DBG(("NetworkSearch_StartSearch: SearchInit failed"));
        goto Exit;
    }

    /* For SARFT std. video need to be stopped before Tuning by MW stack.
     * NDS-EPG will stop decoder first then calls tuning, so it will always return OK.
     */
    xstatus = STREAMSTATE_CheckAndStopLive();
    if (xstatus == XSTATUS_OK)
    {
        status = StartSearch();
        if (status != OK)
        {
            EPGE_ERROR_DBG(("NetworkSearch_StartSearch: StartSearch failed - status = [%d] ", status));
        }
    }
    else if (xstatus == XSTATUS_ASYNCHRONOUS)
    {
        /* Stop live is Async wait for the NetworkSearch_HandleStreamStop() */
        f_is_tune_requested = TRUE;
    }
    else
    {
        status = XSTATUS_ERROR;
    }

    if (xstatus == XSTATUS_ERROR)
    {
        ReleaseServiceListBuffer();
    }

Exit:
    return status;
}

/* NetworkSearch_Handler */
STATUS NetworkSearch_Handler(ULONG event, void *payload)
{
    STATUS      status = OK;
    SCAN_RESULT result = {0};
#ifdef ENABLE_EMD_SUPPORT
    DP_API_NETWORK_CONFIG   network_scan_config = {0};
#endif /* ENABLE_EMD_SUPPORT */
#ifdef FEATURE_DCSS_REPROGRAMMING
    BOOLEAN scan_type_dcss = FALSE;
#endif


    if (IsEventProcessingEnabled(event) == FALSE)
    {
        EPGE_DBG(("Event not processed as IsEventProcessingEnabled() returned FALSE."));
        goto Exit;
    }

    switch (event)
    {
    case EV_NETWORK_SEARCH_MODE_START:
        EPGE_DBG(("EV_NETWORK_SEARCH_MODE_START"));
        status = ProcessSearchStart(payload, &result);
        break;

    case EV_NETWORK_SEARCH_MODE_PROGRESS:
        EPGE_DBG(("EV_NETWORK_SEARCH_MODE_PROGRESS"));
        status = ProcessSearchProgress(payload, &result);
        break;

    case EV_NETWORK_SEARCH_MODE_TS_FOUND_EX:
        if(TRUE == f_network_search_param.stop_scan_on_ts_found)
        {
            EPGE_DBG(("EV_NETWORK_SEARCH_MODE_TS_FOUND_EX"));
            status = ProcessNewTSFoundEx(payload, &result);
        }
        else
        {
            result.notify_app = FALSE;
            EPGE_DBG(("ProcessNewTSFound: EV_NETWORK_SEARCH_MODE_TS_FOUND_EX - Not stopping the TS scan as application requested not to stop"));
        }
        break;

    case EV_NETWORK_SEARCH_MODE_TS_FOUND:
        if(TRUE == f_network_search_param.stop_scan_on_ts_found)
        {
            EPGE_DBG(("EV_NETWORK_SEARCH_MODE_TS_FOUND"));
            status = ProcessNewTSFound(payload, &result);
        }
        else
        {
            result.notify_app = FALSE;
            EPGE_DBG(("ProcessNewTSFound: EV_NETWORK_SEARCH_MODE_TS_FOUND - Not stopping the TS scan as application requested not to stop"));
        }
        break;

    case EV_NOTIFY_HOME_TS_FOUND:
        EPGE_DBG(("EV_NOTIFY_HOME_TS_FOUND"));
        status = ProcessHomeTSFound(payload, &result);
        break;

    case EV_NIT_ACQUIRED_ON_HOME_TS:
        EPGE_DBG(("EV_NIT_ACQUIRED_ON_HOME_TS"));
        status = ProcessHomeTSNITAcquired(payload, &result);
        break;

    case EV_NETWORK_SEARCH_MODE_STOP:
        EPGE_DBG(("EV_NETWORK_SEARCH_MODE_STOP"));
        status = ProcessSearchStop(payload, &result);
        break;

    case EV_NEW_CHANNEL_DEFINITION:
    case EV_NEW_CHANNEL_DEFINITION_EX:
        EPGE_DBG(("EV_NEW_CHANNEL_DEFINITION_EX"));
        status = ProcessChannelsFound(payload);
        if (CLIENT_IsServicesFoundNotificationEnabledPerTS() > 0)
        {
            f_search_state = NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_OTHER_ON_TS;
            result.notify_app = TRUE;
        }
        break;

    case EV_NETWORK_SEARCH_MODE_TS_STATUS:
        EPGE_DBG(("EV_NETWORK_SEARCH_MODE_TS_STATUS"));
        status = ProcessNewTSStatus(payload, &result);
        break;

#if API == 40
    case EV_XCONNECTION_NEW_STATUS:
        EPGE_DBG(("EV_XCONNECTION_NEW_STATUS"));
        status = ProcessNetworkSearchXConnectionNewStatus(payload, &result);
        break;
#endif

#ifdef FEATURE_SARFT_SUPPORT
    case EV_NEW_NIT_SUB_TABLE:
        EPGE_DBG(("EV_NEW_NIT_SUB_TABLE"));
        status = ProcessNewNITFound(payload, &result);
        break;

    case EV_NEW_SDT_SUB_TABLE:
        EPGE_DBG(("EV_NEW_SDT_SUB_TABLE"));
        status = ProcessNewSDTFound(payload, &result);
        break;

    case EV_NEW_BAT_SUB_TABLE:
        EPGE_DBG(("EV_NEW_BAT_SUB_TABLE"));
        status = ProcessNewBATFound(payload, &result);
        break;

    case EV_NETWORK_SEARCH_MODE_BAT_FINISHED:
        EPGE_DBG(("EV_NETWORK_SEARCH_MODE_BAT_FINISHED"));
        status = ProcessNetworkSearchBATFinished(payload, &result);
        break;
#endif

    default:
        EPGE_ERROR_DBG(("Unknown Type domain_type event = %ul", event));
        break;
    }

#ifdef ENABLE_EMD_SUPPORT
    network_scan_config.nw_scan_started = NetworkSearch_IsSearchStarted();
    network_scan_config.scan_type = f_network_search_param.scan_type;
    network_scan_config.search_type = f_network_search_param.search_type;
    network_scan_config.network_info_type = f_network_search_param.network_info_type;
    network_scan_config.search_source = f_network_search_param.search_source;
    network_scan_config.scan_mode = f_network_search_param.scan_mode;
    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_NW_SCAN,
        (void*)&network_scan_config);
#else
    /** This network search state is required in SDBM module to hadle the
        event processing */
    SDBM_API_UpdateNetworkSearchStatus(NetworkSearch_IsSearchStarted());
#endif /* ENABLE_EMD_SUPPORT */

    if (result.notify_app == TRUE)
    {
        NotifyToApp(&result.locator, f_search_state);
    }
#ifdef FEATURE_DCSS_REPROGRAMMING

     DCSSReprogram_IsNetworkScanTypeDCSS(&scan_type_dcss);
     if (scan_type_dcss == TRUE)
     {
         NetworkSearchSetDCSSScanStatus(event);
     }
#endif

Exit:
    return status;
}

void NetworkSearchSetDCSSScanStatus(_in_ ULONG event)
{
#ifdef FEATURE_DCSS_REPROGRAMMING
     STATUS status = ERROR;
     STORAGE_ODU_REPROGRAM_INFO storage_odu_reprogram_info = {0};
     UBYTE last_successfull_reprogm_stage_version = 0;
     STORAGE_ODU_REPROGRAM_INFO odu_reprogram_info = {0};
     DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};
     BOOLEAN scan_after_reprogramming = FALSE;

     EPGE_ENTRY_DBG(("NetworkSearchSetDCSSScanStatus"));
     /* It will enter only in case of DCSS Scan and locak status success also ntwork ID identifed */
     if(( event == EV_NETWORK_SEARCH_MODE_STOP) && (f_network_search_result.lock_status == TUNER_LOCKED) && (f_network_search_result.original_network_id ==  CLIENT_GetPrimaryBroadcasterNetworkId()))
     {
          f_DCSS_scan_status = DCSS_TEST_STATUS_SUCCESS;
          /* reset DCSS scan flag as false*/
          DCSSReprogram_SetNetworkScanTypeDCSS(FALSE);

          /* Checking for the dynamic flag to know reprogramming data PAIT based implemtation or hardcoding implementation */
          status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
          EPGE_DBG((" dcss_reprogramming_config.dynamic_dcss_flag: %x",dcss_reprogramming_config.dynamic_dcss_flag));
          if ((dcss_reprogramming_config.dynamic_dcss_flag == TRUE) && (status == OK))
          {
                /* Since scan passed and lock status also passed so send DCSS_REPROGRAMMING_STATUS_SUCCESS notification to EPG using below function*/
                DCSSReprogram_NotifyReprogStatus(DCSS_REPROGRAMMING_STATUS_SUCCESS);

                /* Get the last successfull DCSS reprogramming stage version from dcssprgm.c which taken from PAIT .Actually to know what stage version used                    while doing reprogramming and also successfull, same stage version user can fetch using below function  */
                DCSSReprogram_GetReprogramStageVersion(&last_successfull_reprogm_stage_version);
                /* Get the last successfull stage version from NVRAM */
                status = ENGAPIStorageGetODUReprogramInfo(&odu_reprogram_info);
                if(OK == status)
                {
                    /* Check the last successfull stage version is same as already NVRAM stored dcss version then no need to store again */
                    if(odu_reprogram_info.dcss_last_successful_stage_version != last_successfull_reprogm_stage_version)
                    {
                       storage_odu_reprogram_info.dcss_data_version = odu_reprogram_info.dcss_data_version;
                       storage_odu_reprogram_info.odu_vendor_type = odu_reprogram_info.odu_vendor_type;
                       /* last successfull stage version will get it from dcssprgm.c and assign the value */
                       storage_odu_reprogram_info.dcss_last_successful_stage_version = last_successfull_reprogm_stage_version;
                       /* dcss reprogram successfull stage version storing in NVRAM */
                       status = ENGAPIStorageSetODUReprogramInfo(&storage_odu_reprogram_info);
                       if (status == ERROR)
                       {
                          EPGE_ERROR_DBG(("NetworkSearchSetDCSSScanStatus: ENGAPIStorageSetODUReprogramInfo failed - status = [%d] ", status));
                       }
                       else
                       {
                          EPGE_DBG(("NetworkSearchSetDCSSScanStatus : last successfull stage version = %d ",last_successfull_reprogm_stage_version));
                       }
                    }
                    else
                    {
                        EPGE_DBG(("NetworkSearchSetDCSSScanStatus : No Need to store the last successfull stage version since both versions are same"));
                    }
                }
                else
                {
                     EPGE_ERROR_DBG(("NetworkSearchSetDCSSScanStatus: ENGAPIStorageGetODUReprogramInfo failed - status = [%d] ", status));
                }
             }
             else
             {
                 EPGE_DBG(("NetworkSearchSetDCSSScanStatus : DCSS Dynamic flag not enabled"));
             }
     }
     else if(( event == EV_NETWORK_SEARCH_MODE_STOP) && ( (f_network_search_result.lock_status != TUNER_LOCKED) || (f_network_search_result.original_network_id !=  CLIENT_GetPrimaryBroadcasterNetworkId())))
     {
          f_DCSS_scan_status   = DCSS_TEST_STATUS_FAILURE;

          /* Check the scan_after_reprogramming flag to know,scan started after reprogramming or before reprogramming.
           if before reprogramming (ex: stnadby scenario) then it will not do any NVRAM saving with respect to current stage */
          DCSSReprogram_GetScanStatusAfterReprogramming(&scan_after_reprogramming);
          if(scan_after_reprogramming == TRUE)
          {
             /* Checking for the dynamic flag to know reprogramming data PAIT based implemtation or hardcoding implementation */
             status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
             if ((dcss_reprogramming_config.dynamic_dcss_flag == TRUE) && (status == OK))
             {
                /* After Scan ,lock failed so user should proceed with next LNB device. Below API used to procced the next LNB device and for last DEVICE(ex: GI) FAILURE notification send to EPG */
                DCSSReprogram_NextLNBReprogramming();
              }
         }
         /* Reset DCSS scan flag as false */
         DCSSReprogram_SetNetworkScanTypeDCSS(FALSE);
      }
      else
      {
         f_DCSS_scan_status = DCSS_TEST_STATUS_IN_PROGRESS;
      }
      DCSSReprogram_SetNetworkScanStatus(f_DCSS_scan_status);
      if (NULL!= f_notify_TMS_network_search_handler)
      {
            f_notify_TMS_network_search_handler(f_DCSS_scan_status);
      }
      if (NULL!= f_notify_network_search_dcss_handler)
      {
            f_notify_network_search_dcss_handler(f_DCSS_scan_status);
      }

     EPGE_EXIT_DBG(("NetworkSearchSetDCSSScanStatus"));

#endif
}

void NetworkSearch_HandlePVRStateChange(_in_ BOOLEAN enabled)
{
    STATUS status = ERROR;
    XCONNECTION xconn = XCONNECTION_INVALID;

    if (f_network_search_result.null_cons_wait == TRUE &&
        f_search_state == NETWORK_SEARCH_STATE_NONE && enabled == FALSE)
    {
        status = APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);

        if ((status == OK) ||
            (f_network_search_param.network_info_type == NETWORK_TYPE_CABLE) ||
            (f_network_search_param.network_info_type == NETWORK_TYPE_PRESET_CABLE) ||
            (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_HOME) ||
            (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_OTHER))
        {
            status = SetSearchTable();
            f_network_search_result.null_cons_wait = FALSE;
        }
    }

    EPGE_DBG(("NETWORKSEARCH_NotifyPVREnabled status = %d", status ));
}

void NetworkSearch_HandleStreamStop(void)
{
    STATUS status = ERROR;

    EPGE_DBG(("NetworkSearch_HandleStreamStop"));

    if (f_is_tune_requested == TRUE)
    {
        f_is_tune_requested = FALSE;
        status = StartSearch();
        if (status != OK)
        {
            EPGE_ERROR_DBG(("NetworkSearch_StartSearch: StartSearch failed - status = [%d] ", status));
        }
    }

    EPGE_DBG(("NetworkSearch_HandleStreamStop: Exit"));
}

STATUS NetworkSearch_GetLockedTPIndex(_out_ USHORT *locked_tp_index)
{
    STATUS status = ERROR;

    EPGE_DBG(("NetworkSearch_GetLockedTPIndex"));
    if(locked_tp_index != NULL)
    {
        if(f_network_search_result.new_ts_found == TRUE)
        {
            *locked_tp_index = f_network_search_result.search_progress_count;
             status = OK;
        }
    }
    return status;
}

void NetworkSearch_GetSearchProgressCount(_out_ USHORT *search_progress_count)
{
    EPGE_DBG(("NetworkSearch_GetSearchProgressCount"));

    if(search_progress_count != NULL)
    {
        if(f_network_search_result.new_ts_found == FALSE)
        {
            *search_progress_count = f_network_search_result.search_progress_count;
             EPGE_DBG(("NetworkSearch_GetSearchProgressCount search_progress_count:%d",*search_progress_count));
        }
    }
}

/******************************** Static methods *******************************************/

static void NotifyToApp(_in_ LOCATOR *loc, _in_ NETWORK_SEARCH_STATE search_state)
{
    USHORT delivery_desc_num = 0;
    NETWORK_SEARCH_APP_RESULT search_result = {0};

    if( (f_network_search_param.ter_network_preference == DVB_T_T2) ||
        (f_network_search_param.ter_network_preference == DVB_T2_T) )
    {
        if( (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_OTHER) &&
            (f_network_search_param.search_source == NETWORK_SEARCH_SOURCE_NIT) )
        {
            delivery_desc_num = f_network_search_param.no_of_ter_deliveries_in_nit;
        }
        else
        {
            delivery_desc_num = f_network_search_param.delivery_desc_num * 2;
        }
    }
    else
    {
        delivery_desc_num = f_network_search_param.delivery_desc_num;
    }
    if (loc != NULL)
    {
        search_result.loc = loc;
        search_result.search_status = search_state;
        search_result.search_type = f_network_search_param.search_type;
        search_result.cur_ts = f_network_search_result.search_progress_count;
        search_result.max_ts = delivery_desc_num;

        if(search_state == NETWORK_SEARCH_STATE_TS_SIGNAL_INFORMATION)
        {
            memcpy(&(search_result.ts_information.signal_information), &f_network_search_result.signal_information,
                            sizeof(SIGNAL_INFORMATION_EVENT));
            memcpy(&(search_result.ts_information.delivery_desc), &f_network_search_result.delivery_desc,
                            sizeof(DELIVERY_DESC));
            search_result.ts_information.lock_status = f_network_search_result.lock_status;
            search_result.ts_information.tables_acquired = f_network_search_result.tables_acquired;
        }

        if(f_notify_network_search_handler != NULL)
        {
            f_notify_network_search_handler(&search_result);
        }

        if(f_TMS_network_search_handler != NULL)
        {
            f_TMS_network_search_handler(&search_result);
        }
    }
}

static STATUS SearchInit(_in_ NETWORK_SEARCH_PARAM *search_param , _in_ NETWORK_INFO *network_info,
                        _in_ UBYTE start_index, _in_ BOOLEAN flush, _in_ BOOLEAN on_reboot)
{
    STATUS status = ERROR;
    USHORT ts_source_idx = 0;
    ULONG front_end_type = INVALID_FRONTEND;

    if (search_param->delivery_desc_num > EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS)
    {
        return status;
    }

    f_network_search_param.search_type                  = search_param->search_type;
    f_network_search_param.scan_type                    = search_param->scan_type;
    f_network_search_param.scan_mode                    = search_param->scan_mode;
    f_network_search_param.search_source                = search_param->search_source;
    f_network_search_param.delivery_desc_num            = search_param->delivery_desc_num;
    f_network_search_param.home_network_index           = search_param->home_network_index;
    f_network_search_param.start_index                  = start_index;
    f_network_search_param.on_reboot                    = on_reboot;
    f_network_search_param.is_primary                   = search_param->is_primary;
    f_network_search_param.stop_scan_on_ts_found        = search_param->stop_scan_on_ts_found;
    f_network_search_param.isSignalMonitorReq           = search_param->isSignalMonitorReq;

    f_is_serv_found_in_last_scan = FALSE;

    while (ts_source_idx < TS_SOURCE_MAX)
    {
        f_network_search_param.ts_sources[ts_source_idx] = search_param->ts_sources[ts_source_idx];
        ts_source_idx++;
    }

    if(f_network_search_param.is_primary == TRUE)
    {
        if (network_info != NULL)
        {
            f_network_search_param.network_info         = *network_info;
            f_network_search_param.network_info_type = network_info->network_info_type;
        }
        else
        {
            front_end_type = TRANSPORTSTREAM_GetEntryPointType();
            switch (front_end_type)
            {
                case SATELLITE_DELIVERY_TAG:
                    f_network_search_param.network_info_type = NETWORK_TYPE_SATELLITE;
                    break;

                case CABLE_DELIVERY_TAG:
                    f_network_search_param.network_info_type = NETWORK_TYPE_CABLE;
                    break;

                case TERRESTRIAL_DELIVERY_TAG:
                case T2_TERRESTRIAL_DELIVERY_TAG:
                    f_network_search_param.network_info_type = NETWORK_TYPE_TERRESTRIAL;
                    break;

                default:
                    EPGE_ERROR_DBG(("SearchInit: Not a valid Network Info Type."));
                    break;
            }
            EPGE_DBG(("SearchInit[network_info == NULL], default front end:%d",
                f_network_search_param.network_info_type));
        }
    }
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    if(f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL)
    {
        f_network_search_param.ter_network_preference = CLIENT_GetTerrestrialScanPreference();
        f_network_search_param.tag_to_scan                  = GetTagToScanFromScanMode();
    }

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
    else if (f_network_search_param.network_info_type == NETWORK_TYPE_ATSC_TERRESTRIAL)
    {
        f_network_search_param.tag_to_scan = ATSC_TERRESTRIAL_DELIVERY_TAG;
    }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

    /*In any edge case, during the last scan if Engine didnt receive the stop from core or app then memory is not freed
    such memory will be freed in next scan initiation.*/
    NtwrkDelvryDescMemFree();

    if(NETWORK_SEARCH_TYPE_OTHER == f_network_search_param.search_type)
    {
        status = NtwrkDelvryDescMemAlloc(EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS );
        if(OK == status)
        {
            /* This statement is mandatory as the pointer might be changed to
               dynamic memory if the num of deliveries are greater */
            memset(f_network_del_desc_list, 0,(sizeof(DELIVERY_DESC) * EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS));
        }
        else
        {
            EPGE_ERROR_DBG(("SearchInit:: NETWORK_SEARCH_TYPE_OTHER: Failed to alloc mem!!!"));
        }
    }

    if ((f_network_search_param.is_primary == TRUE) &&
        (search_param->delivery_desc_num > 0) &&
        (search_param->delivery_descriptor_list != NULL))
    {
            if(NETWORK_SEARCH_TYPE_HOME== f_network_search_param.search_type)
            {
                status = NtwrkDelvryDescMemAlloc(search_param->delivery_desc_num );
                if(OK == status)
                {
                    memset(f_network_del_desc_list, 0,(sizeof(DELIVERY_DESC) * search_param->delivery_desc_num));
                }
                else
                {
                    EPGE_ERROR_DBG(("SearchInit:: NETWORK_SEARCH_TYPE_HOME: Failed to alloc mem!!!"));
                }
            }
            if(NULL != f_network_del_desc_list)
            {
                /* Need to use Application provided f_network_del_desc_list */
                memcpy(f_network_del_desc_list, search_param->delivery_descriptor_list,
                sizeof(DELIVERY_DESC) * search_param->delivery_desc_num);
            }
    }

    f_network_search_result.new_ts_found = FALSE;
    f_network_search_result.null_cons_wait = FALSE;
    f_network_search_result.transport_stream_id = 0;
    f_network_search_result.original_network_id = 0;
    memset(&(f_network_search_result.delivery_desc), 0, sizeof(DELIVERY_DESC));

    f_search_state = NETWORK_SEARCH_STATE_NONE;

    switch(f_network_search_param.search_type)
    {
        case NETWORK_SEARCH_TYPE_HOME:
            EPGE_DBG(("SearchInit[NETWORK_SEARCH_TYPE_HOME]"));
            /*if f_network_del_desc_list is NULL,then required to fill the delivery descriptor
             values using HomeNetworkInit.Otherwise, application provided delivery descriptor details already availble and user
             can use directly.*/

            if(NULL != f_network_del_desc_list)
            {
               f_network_search_param.delivery_descriptor_list = &(f_network_del_desc_list[0]);
            }
            else
            {
               status = HomeNetworkInit(network_info, start_index, on_reboot);
            }
            break;
        case NETWORK_SEARCH_TYPE_OTHER:
            EPGE_DBG(("SearchInit[NETWORK_SEARCH_TYPE_OTHER]"));
            if(NULL != f_network_del_desc_list)
            {
                f_network_search_param.delivery_descriptor_list = &(f_network_del_desc_list[0]);
                status = OtherNetworkInit(network_info, start_index,flush);
            }
            break;
        default :
            EPGE_ERROR_DBG(("NetworkSearch_Init:Invalid Network type"));
            break;
    }
    /* set the network search configuration with Core */
    status |= SetNetworkSearchConfigToCore();
    if (status == OK)
    {
        EnableEventProcessing();
        DVBSIM_LockNewTableProcessing();
    }

    return status;
}

static void populateHomeTSRef(_out_ NVRAM_HOME_TS_REF *home_ts_ref, _in_ USHORT max_size)
{
    USHORT ts_index = 0;

    if (NULL != home_ts_ref)
    {
        for(ts_index = 0; ts_index<max_size; ts_index++)
        {
            STORAGE_GetHomeTSRef(&(home_ts_ref[ts_index]), ts_index);
        }
    }
    else
    {
        EPGE_DBG(("populateHomeTSRef[ home_ts_ref = NULL ]"));
    }
}

static BOOLEAN IsValidHomeTSRef(_in_ SERVICE_REF *svc_ref, _out_ USHORT *ts_stored_index)
{
    STATUS status = ERROR;
    USHORT ts_index = 0;
    BOOLEAN valid = FALSE;
    NVRAM_HOME_TS_REF home_ts_ref[EPGE_NV_MAX_ENTRY_POINTS] = {{0}};

    if ((NULL != svc_ref) && (CLIENT_IsAutoScanEnabledonUserEntryPoint() == TRUE) &&
        (CLIENT_IsDynamicUpdationOfHomeTSRefEnabled() == TRUE))
    {
        populateHomeTSRef(&(home_ts_ref[0]), EPGE_NV_MAX_ENTRY_POINTS);
        status = OK;
    }

    if (status == OK)
    {
        for (ts_index = 0; ts_index<EPGE_NV_MAX_ENTRY_POINTS; ts_index++)
        {
            if ((svc_ref->original_network_id == home_ts_ref[ts_index].nw_id) &&
                (svc_ref->transport_stream_id == home_ts_ref[ts_index].ts_id))
            {
                valid = TRUE;
                *ts_stored_index = ts_index;
                break;
            }
        }
    }
    else
    {
        EPGE_DBG(("IsValidHomeTSRef[ status = %d]", status ));
    }

    EPGE_DBG(("IsValidHomeTSRef[ valid = %d]", valid ));
    return valid;
}

/* intializes the search module for the Home network search */
static STATUS HomeNetworkInit(_in_ NETWORK_INFO *network_info, _in_ UBYTE start_index ,_in_ BOOLEAN on_reboot )
{
    STATUS status = ERROR;

    if(f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL)
    {
        f_ter_home_ts_found = FALSE;
        status = OK;
    }

    if(f_network_search_param.scan_type == NETWORK_SEARCH_SCAN_TYPE_SINGLE)
    {
        /* For a TERRESTRIAL box, NETWORK_SEARCH_SCAN_TYPE_SINGLE is performed
            on a range of delivery descriptors. Hence, if EPG needs to perform
            single terrestrial scan, then it has to set the same start and end
            frequencies with step size equal to 0. */
        status = HomeNetworkManualScanInit(network_info);
    }
    else
    {
        status = HomeNetworkAutoScanInit(start_index, on_reboot);
    }
    EPGE_DBG(("HomeNetworkInit [status = %d]", status));
    return status;
}

/* Intializes the search module for the Home network Manual scan */
static STATUS HomeNetworkManualScanInit(_in_ NETWORK_INFO *network_info)
{
    STATUS    status      = ERROR;
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    if((f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL) &&
        (network_info != NULL))
    {
        status = NtwrkDelvryDescMemAlloc(EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS);
        if(OK == status)
        {
            memset(f_network_del_desc_list, 0,(sizeof(DELIVERY_DESC) * EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS));
            f_network_search_param.delivery_descriptor_list = &(f_network_del_desc_list[0]);
            status = ONSIM_BuildTerrestrialDeliveryList(&(network_info->network.terrestrial_network_info),
                                                    &f_network_search_param, f_network_search_param.tag_to_scan);
        }
    }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    EPGE_DBG(("HomeNetworkManualScanInit [status = %d]", status));
    return status;
}

/* Intializes the search module for the Home network Manual scan */
static STATUS HomeNetworkAutoScanInit(_in_ UBYTE start_index ,_in_ BOOLEAN on_reboot )
{
    STATUS          status                    = OK;
    USHORT          desc_list_index    = 0;
    USHORT          network_id           = 0;
    ULONG           front_end_type     = INVALID_FRONTEND;
    USHORT          ts_source_idx = 0;
    BOOLEAN         is_delivery_desc_found = FALSE;
    USHORT  delivery_tag_type = SATELLITE_DELIVERY_TAG;

    ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
    delivery_tag_type = TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType (front_end_type);
    network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
    if (network_id != 0)
    {
        status = APISetNetworkId(network_id);
        EPGE_DBG(("HomeNetworkAutoScanInit [APISetNetworkId status = %d]", status));
    }
    else /*if(0 == network_id)*/
    {
        status = ENGAPIStorageGetNetworkId(&network_id);
    }

    EPGE_DBG(("HomeNetworkAutoScanInit search_source[%d]", f_network_search_param.search_source));

    while ((ts_source_idx < TS_SOURCE_MAX) && (desc_list_index <MAX_SCAN_DELIVERY_DESC_LIST))
    {
        EPGE_DBG(("HomeNetworkAutoScanInit:search_param->use_ts_type[%d] = %d",ts_source_idx, f_network_search_param.ts_sources[ts_source_idx] ));
        switch (f_network_search_param.ts_sources[ts_source_idx])
        {
            case TS_SOURCE_NIT:
                status = PopulateDeliveryDescFromNIT(network_id, delivery_tag_type, &desc_list_index);
                if((OK == status) && (desc_list_index > 0))
                {
                    is_delivery_desc_found = TRUE;
                }
                EPGE_DBG(("HomeNetworkAutoScanInit: PopulateDeliveryDescFromNIT:status[%d] desc_list_index[%d]", status, desc_list_index));
                break;
            case TS_SOURCE_HOME_TS:
                status = PopulateDefaultDeliveryDesc(start_index, on_reboot, &desc_list_index);
                if((OK == status) && (desc_list_index > 0))
                {
                    is_delivery_desc_found = TRUE;
                }
                EPGE_DBG(("HomeNetworkAutoScanInit: PopulateDefaultDeliveryDesc TS_SOURCE_HOME_TS:status[%d] desc_list_index[%d]", status, desc_list_index));
                break;
            case TS_SOURCE_PRE_DEFINED:
                status = PopulateDefaultDeliveryDesc(start_index, on_reboot, &desc_list_index);
                if((OK == status) && (desc_list_index > 0))
                {
                    is_delivery_desc_found = TRUE;
                }
                EPGE_DBG(("HomeNetworkAutoScanInit: PopulateDefaultDeliveryDesc TS_SOURCE_PRE_DEFINED:status[%d] desc_list_index[%d]", status, desc_list_index));
                break;
            default:
                EPGE_DBG(("HomeNetworkAutoScanInit: Invalid TS type"));
                f_network_search_param.ts_sources[ts_source_idx]  = TS_SOURCE_INVALID;
                break;
        }
        ts_source_idx++;
    }

    if(TRUE == is_delivery_desc_found)
    {
        /*If delivery desc is found from any one of the above sources provided by EPG then make the staus as OK.
        If EPG provides two sources and desc found in first source and not found in second source then
        final status will be NOT_OK due to which scan wont be performed with descriptorsfound from first source.
        Hence make the status as OK to procedd the scan with whatever descriptors are found.
        In future if any projects needs control whether scan should start only
        if desc found from all the sources passed by EPG then EPG should set some filter with Engine*/
        status = OK;

    }
    else
    {
        /*By default if desc list is not found in NIT, it is filled from default list (NVRAM or Client.h).*/
        status = PopulateDefaultDeliveryDesc(start_index ,on_reboot, &desc_list_index);
    }

    /* Need to set delivery_desc_num with default value only if Application/caller is not setting */
    if((OK == status) && (0 == f_network_search_param.delivery_desc_num) && (desc_list_index > 0))
    {
        f_network_search_param.delivery_desc_num = desc_list_index;
    }

    f_network_search_param.delivery_descriptor_list= &(f_network_del_desc_list[0]);

    EPGE_DBG(("HomeNetworkAutoScanInit status = [0x%x] total del desc num = [%d] ", status, desc_list_index));
    return status;
}

static STATUS PopulateDefaultDeliveryDesc(_in_ UBYTE start_index ,_in_ BOOLEAN on_reboot, _in_out_ USHORT *desc_list_index)
{
    STATUS          status                    = OK;
    USHORT          *ep_src_list = NULL;
    USHORT          ep_src_list_size = 0;
    USHORT          ep_src_count = 0;

    status = CLIENT_GetHomeTSScanEntryPointSource (&ep_src_list, &ep_src_list_size);
    EPGE_DBG(("PopulateDefaultDeliveryDesc : CLIENT_GetHomeTSScanEntryPointSource status = %x size = %d", status, ep_src_list_size ));

    for (ep_src_count = 0; ep_src_count < ep_src_list_size; ep_src_count++)
    {
        switch (ep_src_list[ep_src_count])
        {
            case EP_SOURCE_NVRAM:
                if (CLIENT_IsFallbackTSScanEnabled() == TRUE && on_reboot)
                {
                    status = PopulateDeliveryDescForFallbackTSScan(on_reboot, desc_list_index);
                }
                else
                {
                    status = PopulateDeliveryDescFromSrcNvram (start_index, on_reboot, desc_list_index);
                }
                break;

            case EP_SOURCE_CLIENT:
                status = PopulateDeliveryDescFromSrcClient (desc_list_index, EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS);
                break;

            default:
                status = ERROR;
                EPGE_ERROR_DBG(("PopulateDefaultDeliveryDesc : wrong entry point source"));
                break;
        }
    }

return status;
}

static STATUS NtwrkDelvryDescMemAlloc (_in_ USHORT del_desc_size)
{
    STATUS status = OK;

    EPGE_DBG(("NtwrkDelvryDescMemAlloc: allocate mem for size[%d]", del_desc_size));
    if (NULL == f_network_del_desc_list)
    {
        f_network_del_desc_list = APIMalloc(sizeof(DELIVERY_DESC) * del_desc_size);
    }
    else
    {
        f_network_del_desc_list = APIRealloc(f_network_del_desc_list, (sizeof(DELIVERY_DESC) * del_desc_size));
    }
	
    if (f_network_del_desc_list == NULL)
    {
        EPGE_DBG(("NtwrkDelvryDescMemAlloc: Failed to allocate mem for size[%d] !!!", del_desc_size));
        status = ERROR;
    }

    return status;
}

static void NtwrkDelvryDescMemFree (void)
{
    if (f_network_del_desc_list != NULL)
    {
        APIFree(&f_network_del_desc_list[0]);
        f_network_del_desc_list = NULL;
        f_network_search_param.delivery_descriptor_list = NULL;
        f_network_search_param.delivery_desc_num = 0;
    }
}

static STATUS PopulateDeliveryDescFromSrcNvram (_in_ UBYTE start_index ,_in_ BOOLEAN on_reboot, _in_out_ USHORT *desc_list_index)
{
    STATUS   status    = OK;
    USHORT   entry_point_index   = 0;
    ULONG     front_end_type = INVALID_FRONTEND;
    USHORT nvram_del_desc_num = 0;
    USHORT max_ts = 0;

    EPGE_DBG(("PopulateDeliveryDescFromSrcNvram input index = [%d]", *desc_list_index ));

    status = ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
    status |= ENGAPIStorageGetStartupEntryPointIndex(&entry_point_index, front_end_type);

    if (CLIENT_IsAutoScanEnabledonUserEntryPoint()== TRUE)
    {
        if(front_end_type == IP_FRONTEND)
        {
            nvram_del_desc_num = CLIENT_getDefaultTuningDataListSize(IP_DELIVERY_TAG);
        }
        else
        {
            nvram_del_desc_num  =  EPGE_NV_MAX_ENTRY_POINTS;
        }
    }
    else
    {
        nvram_del_desc_num = CLIENT_NumConstantEntryPoints();

        /* check the default EP is a user editable or not */
        if (entry_point_index >= nvram_del_desc_num)
        {
            /* Even though user EP is disabled for auto scan,
               the user EP will be added in the search list,
               if that EP is default EP. So increase the list
               size by one to fit all the constant entry points */
            nvram_del_desc_num += 1;
        }
    }

    if ((status == OK) && (start_index <= nvram_del_desc_num))
    {
        status = NtwrkDelvryDescMemAlloc((nvram_del_desc_num + (*desc_list_index)));
        if(OK == status)
        {
            memset(&(f_network_del_desc_list[*desc_list_index]), 0,(sizeof(DELIVERY_DESC) * nvram_del_desc_num));
            /* swap the startup delivery desciptor with the 0 index if searching on bootup */
            EPGE_DBG(("PopulateDeliveryDescForSrcNvram [ on_reboot = %d]", on_reboot ));
            if (on_reboot == TRUE )
            {
                max_ts = EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS;
                status = ENGAPIStorageGetDeliveryDescriptor(
                            entry_point_index, &(f_network_del_desc_list[*desc_list_index]), front_end_type);

#ifdef FEATURE_TERRESTRIAL_SUPPORT
                if(f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL)
                {
                    BuildTerrestrialDeliveryDescriptor(*desc_list_index);
                }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
                (*desc_list_index)++;
            }
            else
            {
                max_ts = MAX_SCAN_DELIVERY_DESC_LIST;
            }

            while ((start_index <  nvram_del_desc_num) &&
            (*desc_list_index < max_ts))
            {
                if (on_reboot == TRUE && start_index == entry_point_index)
                {
                    start_index++;
                }
                else
                {
                    status = ENGAPIStorageGetDeliveryDescriptor(
                                start_index, &(f_network_del_desc_list[*desc_list_index]), front_end_type);
#ifdef FEATURE_TERRESTRIAL_SUPPORT
                    if(f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL)
                    {
                        BuildTerrestrialDeliveryDescriptor(*desc_list_index);
                    }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
                    (*desc_list_index)++;
                    start_index++;
                }
            }
        }
    }
    else
    {
        status = ERROR;
        EPGE_ERROR_DBG(("start_index > nvram_del_desc_num"));
    }

    EPGE_DBG(("PopulateDeliveryDescFromSrcNvram status = [0x%x] output index = [%d]", status, *desc_list_index ));
    return status;
}

static STATUS PopulateDeliveryDescForFallbackTSScan (_in_ BOOLEAN on_reboot, _in_out_ USHORT *desc_list_index)
{
    STATUS status    = OK;
    ULONG front_end_type = INVALID_FRONTEND;
    USHORT num_delivery_des = 0;
    UBYTE fallback_ts_scan_start_index = 0;
    UBYTE fallback_ts_scan_end_index = 0;
    UBYTE start_index =0;

    EPGE_DBG(("PopulateDeliveryDescForFallbackTSScan input index = [%d]", *desc_list_index));

    status = ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);

    /* Get  TS index start and end index for Fallback TS scan feature */
    if ((CLIENT_GetFallbackTSScanIndexRange(&fallback_ts_scan_start_index, &fallback_ts_scan_end_index) == OK) && on_reboot)
    {
        if (fallback_ts_scan_end_index > fallback_ts_scan_start_index)
        {
            /* Get the number of delivery descriptors from the start and end index */
            num_delivery_des  = (fallback_ts_scan_end_index - fallback_ts_scan_start_index) + 1;

            EPGE_DBG(("PopulateDeliveryDescForFallbackTSScan start_index:%d end_index:%d",
                fallback_ts_scan_start_index,fallback_ts_scan_end_index));

            status = NtwrkDelvryDescMemAlloc(num_delivery_des);

            if (OK == status)
            {
                memset(&(f_network_del_desc_list[*desc_list_index]), 0, (sizeof(DELIVERY_DESC) * num_delivery_des));

                for (start_index = fallback_ts_scan_start_index; start_index <= fallback_ts_scan_end_index; start_index++)
                {
                    status = ENGAPIStorageGetDeliveryDescriptor(start_index,
                        &(f_network_del_desc_list[*desc_list_index]), front_end_type);
                    (*desc_list_index)++;
                }
            }
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("PopulateDeliveryDescForFallbackTSScan > fallback_ts_scan_end_index"));
        }
    }
    else
    {
        status = ERROR;
        EPGE_ERROR_DBG(("PopulateDeliveryDescForFallbackTSScan:Fail to get fallback index range"));
    }

    EPGE_DBG(("PopulateDeliveryDescForFallbackTSScan status = [0x%x] output index = [%d]", status, *desc_list_index));
    return status;
}


static STATUS PopulateDeliveryDescFromSrcClient (_in_out_ USHORT *desc_list_index, _in_ USHORT max_ts)
{
    ULONG    front_end_type = INVALID_FRONTEND;
    USHORT  delivery_tag_type = SATELLITE_DELIVERY_TAG;
    USHORT  client_ep_list_size = 0;
    USHORT  ep_client_index = 0;
    STATUS  status              = OK;

    EPGE_DBG(("PopulateDeliveryDescForSrcClient input index = [%d]", *desc_list_index ));

    status = ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
    delivery_tag_type = TRANSPORTSTREAM_GetEntryPointTypeFromFrontEndType (front_end_type);
    client_ep_list_size = CLIENT_getDefaultTuningDataListSize (delivery_tag_type);

    if (OK == status)
    {
        status = NtwrkDelvryDescMemAlloc((client_ep_list_size + (*desc_list_index)));
        if(OK == status)
        {
            memset(&(f_network_del_desc_list[*desc_list_index]), 0,(sizeof(DELIVERY_DESC) * client_ep_list_size));
            /* read the client.h entry points and populate in global desc list */
            while ((ep_client_index <  client_ep_list_size) &&
            (*desc_list_index < max_ts))
            {
                f_network_del_desc_list[*desc_list_index].tag = (UBYTE)delivery_tag_type;
                status  = CLIENT_getDefaultTuningData (ep_client_index, &(f_network_del_desc_list[*desc_list_index]));
                (*desc_list_index)++;
                ep_client_index++;
            }
        }
    }

    EPGE_DBG(("PopulateDeliveryDescForSrcClient status = [0x%x] output index = [%d]", status, *desc_list_index ));
    return status;
}

static STATUS PopulateDeliveryDescFromNIT(_in_ USHORT network_id, _in_ USHORT  delivery_tag_type, _in_out_ USHORT *desc_list_index)
{
    STATUS status = ERROR;
    ULONG num_of_del_in_long = 0;
    UBYTE num_of_delivery_desc = 0;
    DELIVERY_DESC *delivery_desc = NULL;
    USHORT del_index = 0;

    status = APIGetNumberOfDeliveryDescriptors(network_id, delivery_tag_type, &num_of_del_in_long);
    EPGE_DBG(("PopulateDeliveryDescFromNIT: No of Delivery desc  in NIT num_of_del_in_long[%d] *desc_list_index[%d] status[%d]", num_of_del_in_long, *desc_list_index, status));
    if ((status == OK) && (num_of_del_in_long > 0))
    {
        /* No of delivery descriptors parameter in API APIGetDeliveryDescriptors
        is UBYTE value, so max of 255 deliveries only can be obtained */

        if(num_of_del_in_long > (MAX_SCAN_DELIVERY_DESC_LIST - (*desc_list_index)))
        {
            num_of_delivery_desc = (MAX_SCAN_DELIVERY_DESC_LIST - (*desc_list_index));
        }
        else
        {
            num_of_delivery_desc = (UBYTE)num_of_del_in_long;
        }
        EPGE_DBG(("PopulateDeliveryDescFromNIT: Final No of Delivery desc going to be used for search[%d]", num_of_delivery_desc));

        status = NtwrkDelvryDescMemAlloc((num_of_delivery_desc + (*desc_list_index)));
        if(OK == status)
        {
            delivery_desc = &(f_network_del_desc_list[*desc_list_index]);
            memset(&(f_network_del_desc_list[*desc_list_index]), 0,(sizeof(DELIVERY_DESC) * num_of_delivery_desc));
            for (del_index = 0; del_index < num_of_delivery_desc; del_index++)
            {
                delivery_desc[del_index].tag = (UBYTE)delivery_tag_type;
            }
            status = APIGetDeliveryDescriptors(network_id, delivery_desc, &num_of_delivery_desc);
            EPGE_DBG(("PopulateDeliveryDescFromNIT: APIGetDeliveryDescriptors-status[%d] num_of_delivery_desc[%d]", status, num_of_delivery_desc));
            if(OK == status)
            {
                (*desc_list_index) += num_of_delivery_desc;

                /*Core creates null consumer for any IP address only if stream type is IP_STREAM_TYPE_SI_DATA
                hence hard code the same for all entries found in NIT*/
                for (del_index = 0; del_index < num_of_delivery_desc; del_index++)
                {
                    if(IP_DELIVERY_TAG == delivery_tag_type)
                    {
                        delivery_desc[del_index].network.ip.stream_type = IP_STREAM_TYPE_SI_DATA;
                    }
                }
            }
        }
    }
/*Debug purpose*/
    PrintDelvryDescInfo(delivery_desc, num_of_delivery_desc, delivery_tag_type);

    return status;
}


#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
static void GetTerrestrialSecondaryTagDescCount(_out_ BOOLEAN *is_primary_ter_mfn_scan)
{
    UBYTE   secondary_tag = 0;

    /*If both DVB T and DVB T2 scannings are supported then engine needs to get
    the total descriptors count from the CORE. This will passed to the EPG
    which will use the same for MFN scan progress bar*/
    if(((f_network_search_param.ter_network_preference == DVB_T_T2) ||
        (f_network_search_param.ter_network_preference == DVB_T2_T)) &&
        (f_network_search_param.is_primary == TRUE))
    {
        if(f_network_search_param.search_source == NETWORK_SEARCH_SOURCE_NIT)
        {
            *is_primary_ter_mfn_scan = TRUE;
            if(f_network_search_param.tag_to_scan == TERRESTRIAL_DELIVERY_TAG)
            {
                secondary_tag = T2_TERRESTRIAL_DELIVERY_TAG;
            }
            else
            {
                secondary_tag = TERRESTRIAL_DELIVERY_TAG;
            }
            ONSIM_GetNITActualDeliveryCount(secondary_tag, &f_network_search_param);
            memset(f_network_del_desc_list, 0, sizeof(DELIVERY_DESC)*EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS);
            f_network_search_param.delivery_descriptor_list = &(f_network_del_desc_list[0]);
            f_network_search_param.delivery_desc_num = 0;
        }
    }
}
#endif

static STATUS OtherNetworkInit( _in_ NETWORK_INFO *network_info, _in_ UBYTE start_index,
    _in_ BOOLEAN flush)
{
    STATUS  status                  = ERROR;
#if ((defined FEATURE_TERRESTRIAL_MFN_SUPPORT) ||(defined FEATURE_TERRESTRIAL_SUPPORT))
    BOOLEAN is_primary_ter_mfn_scan = FALSE;
#endif

    EPGE_DBG(("OtherNetworkInit: network_info->network_info_type = [%d]", network_info->network_info_type));

    if (network_info->network_info_type == NETWORK_TYPE_SATELLITE)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        GetSatelliteDeliveryDescriptorListFromClientOtherNetwork(
            (SATELLITE_NETWORK_INFO *)&(network_info->network.satellite_network_info), start_index);
#endif /* FEATURE_SATELLITE_SUPPORT */
    }
    else if (network_info->network_info_type == NETWORK_TYPE_PRESET_CABLE)
    {
#ifdef FEATURE_CABLE_SUPPORT
        GetCableDeliveryDescriptorListFromClientOtherNetwork(
            (PRESET_CABLE_NETWORK_INFO *)&(network_info->network.preset_cable_network_info), start_index);
#endif /* FEATURE_CABLE_SUPPORT */
    }

    else if (network_info->network_info_type == NETWORK_TYPE_TERRESTRIAL)
    {
        /*This function will use the same delivery descriptor array f_network_search_param
        so it should be called before ONSIM_SearchInit*/
#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
        /*This function will use the same delivery descriptor array f_network_search_param
        so it should be called before ONSIM_SearchInit*/
        GetTerrestrialSecondaryTagDescCount(&is_primary_ter_mfn_scan);
#endif
    }
    status = ONSIM_SearchInit(&f_network_search_param, network_info, flush, f_network_search_param.tag_to_scan);

#ifdef FEATURE_TERRESTRIAL_SUPPORT
    /*If there are no primary tag deliveries present in the NIT then we should skip the
    primary scan and start the secondary scan directly*/
    if(is_primary_ter_mfn_scan == TRUE)
    {
        f_network_search_param.no_of_ter_deliveries_in_nit += f_network_search_param.delivery_desc_num;
        EPGE_DBG(("OtherNetworkInit: Total no of terrestrial deliveries present in NIT = %d",
            f_network_search_param.no_of_ter_deliveries_in_nit));

        if(f_network_search_param.delivery_desc_num == 0)
        {
            EPGE_DBG(("OtherNetworkInit: No primary tag deliveries, skipping the primary scan"));
            f_network_search_param.is_primary = FALSE;
            f_network_search_param.tag_to_scan = GetTagToScanFromScanMode();
            f_search_state = NETWORK_SEARCH_STATE_PRIMARY_SCAN_SKIPPED;
            status = ONSIM_SearchInit(&f_network_search_param, network_info, flush, f_network_search_param.tag_to_scan);
        }
    }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    return status;
}

/* set the search table to core */
static STATUS SetSearchTable(void)
{
    STATUS status = ERROR;

    EPGE_DBG(("SetSearchTable: Searched Started - Num of delivery to Search [%d] ",
        f_network_search_param.delivery_desc_num));
    status = APISetNetworkSearchTable (f_network_search_param.delivery_desc_num,
        f_network_search_param.delivery_descriptor_list);

    if (status != OK)
    {
        ReleaseServiceListBuffer();
        EPGE_ERROR_DBG(("SetSearchTable: APISetNetworkSearchTable return status = [%d]", status));
    }

    return status;
}

/*starts the network search*/
static STATUS
    StartSearch(void)
    {
        STATUS          status      =   ERROR ;
        XCONNECTION     xconn       =   XCONNECTION_INVALID;
        BOOLEAN         search_started = FALSE;

        if (STREAMSTATE_IsPVRStateChangeCompleted() == TRUE)
        {
            status = APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);
            if ((status == OK) ||
                (f_network_search_param.network_info_type == NETWORK_TYPE_CABLE) ||
                (f_network_search_param.network_info_type == NETWORK_TYPE_PRESET_CABLE) ||
                (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_HOME) ||
                (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_OTHER)) /* Allow 3rd party scan before HomeTs scan */
            {
                f_network_search_result.null_cons_wait = FALSE;
                status = SetSearchTable();
                search_started = TRUE;
            }
        }

        if (!search_started)
        {
            EPGE_DBG(("StartSearch: Wait for NULL CONSUMER[%d]", xconn));
            f_network_search_result.null_cons_wait  = TRUE;
            f_search_state = NETWORK_SEARCH_STATE_NONE;
            status = OK;
        }

#ifdef FEATURE_OPEN_APP_SUPPORT
        if (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_OTHER)
        {
            /*Stopping the timer as the Live connection is stopped.Timer will be
            restarted when Live connection is initiate again HandleStreamNotifications()
            Note:- As this is a legacy feature so kept the call under FD
            to avoid any impact on evo projects.*/
            ENGAPIDvbSimClearBroadcasterNetworkTuneTimer();
        }
#endif

        return status;
    }

/* Stops the network search */
static STATUS
	StopSearch(void)
	{
		STATUS	status		= ERROR ;
#ifdef FEATURE_DCSS_REPROGRAMMING
                 BOOLEAN scan_type_dcss = FALSE;
#endif


		if(NetworkSearch_IsSearchStarted() == TRUE)
		{
			status = APIAbortNetworkSearch();
			/* 	APIAbortNetworkSearch() may return Error, if SVM Task is busy. We need to lock processing of
				Search events irrespective of its return status, as we are not interested in any more events.     */
                        /* DisableEventProcessing line commented for scan issue fix only for DCSS. basically networksearch_handler not processing TS_STATUS event due to this check */
#ifdef FEATURE_DCSS_REPROGRAMMING
                        DCSSReprogram_IsNetworkScanTypeDCSS(&scan_type_dcss);
                        if (scan_type_dcss == TRUE)
                        {
                             EPGE_DBG(("ProcessSearchStop: DisableEventProcessing call not required in case of dcss "));
                        }
                        else
                        {
#endif
                        DisableEventProcessing();
#ifdef FEATURE_DCSS_REPROGRAMMING
                        }
#endif
			if(status == OK)
			{
				f_network_search_result.null_cons_wait = FALSE;
				f_search_state = NETWORK_SEARCH_STATE_NONE;
			}
			else
			{
				EPGE_DBG(("StopSearch[ APIAbortNetworkSearch status = %d]", status ));
			}
		}
		else
		{
			status = OK ;
			EPGE_DBG(("StopSearch[Search is not running - search mode is = %d]",f_search_state));
		}

		EPGE_DBG(("StopSearch[ status = %d]", status ));
		return status;
	}

static BOOLEAN
    IsStartSearchValid(void)
    {
        BOOLEAN is_search_valid = TRUE;

        if (NetworkSearch_IsSearchStarted() == TRUE)
        {
            is_search_valid = FALSE;
        }
        EPGE_DBG(("IsStartSearchValid[ is_search_valid = %d]", is_search_valid ));
        return is_search_valid;
    }

static STATUS ProcessSearchStart(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    EPGE_DBG(("ProcessSearchStart: Network Search Started - Network (Home/Other) [%d]",
        f_network_search_param.search_type));
    EPGE_DBG(("ProcessSearchStart: Scan Type (Auto/Single) [%d] Scan Mode (FTA/CAS) [%d]",
        f_network_search_param.scan_type, f_network_search_param.scan_mode));
    EPGE_DBG(("ProcessSearchStart: Network Info Type (Sat/Cab/Ter..) [%d]",
        f_network_search_param.network_info_type));
    EPGE_DBG(("ProcessSearchStart: Network Search Source (App/NIT) [%d]",
        f_network_search_param.search_source));

    if( (f_network_search_param.is_primary == TRUE) ||
        (f_search_state == NETWORK_SEARCH_STATE_PRIMARY_SCAN_SKIPPED) )
    {
        f_network_search_result.search_progress_count = 0;
        f_search_state = NETWORK_SEARCH_STATE_START;
        TRANSPORTSTREAM_SignalLockSwitch(0, TRUE);
        result->notify_app = TRUE;
    }
    return OK;
}

static STATUS ProcessSearchProgress(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    PL_NETWORK_SEARCH_MODE_PROGRESS *progress_payload = NULL;
    if(payload != NULL)
    {
        progress_payload = (PL_NETWORK_SEARCH_MODE_PROGRESS *)payload;
        if(progress_payload->progress_type != PROGRESS_TYPE_PLP)
        {
            f_network_search_result.search_progress_count++;
            EPGE_DBG(("ProcessSearchProgress: Searching Delivery Entry [%d] in search table ",
                f_network_search_result.search_progress_count));
            f_search_state = NETWORK_SEARCH_STATE_PROGRESS;
            result->notify_app = TRUE;
        }
    }
    return OK;
}

static STATUS ProcessNewTSFoundEx(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    STATUS status = OK;
    PL_SEARCH_MODE_TS_FOUND_EX *pl = NULL;
    USHORT ts_stored_index = 0;
    USHORT entry_point_index = 0;
    ULONG front_end_type = INVALID_FRONTEND;
    USHORT validation_tables = 0;

    if (payload != NULL)
    {
        pl = (PL_SEARCH_MODE_TS_FOUND_EX *)payload;
        f_search_state = NETWORK_SEARCH_STATE_TS_FOUND;

        f_network_search_result.transport_stream_id = pl->transport_stream_id;
        f_network_search_result.original_network_id = pl->original_network_id;

        result->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        result->locator.loc.srv_ref.original_network_id = pl->original_network_id;
        result->locator.loc.srv_ref.transport_stream_id = pl->transport_stream_id;
        result->locator.loc.srv_ref.service_id = 0;

        EPGE_DBG(("ProcessNewTSFoundEx: TS [%d] Nw [%d] Tag [%d] Signal Strenght & Quality [%d: %d]",
            pl->transport_stream_id, pl->original_network_id, pl->found.tag,
            pl->signal_quality.signal_level, pl->signal_quality.signal_margin));

        switch (f_network_search_param.search_type)
        {
        case NETWORK_SEARCH_TYPE_HOME:
#ifdef FEATURE_TERRESTRIAL_SUPPORT
            /* ULive00856643: If terrestrial Home TS scan is enabled, then Engine is to stop further reception of Home TS once the first Home TS is
                recieved. Application will stop the scan once they recieve this notification and the DD is stored */
            if(f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL)
            {
                if(f_ter_home_ts_found == FALSE)
                {
                    f_network_search_result.new_ts_found = TRUE;
                    memcpy(&(f_network_search_result.delivery_desc), &(pl->found), sizeof(DELIVERY_DESC));
                }
            }
            else
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
            if (OK == CLIENT_GetHomeTSScanValidationTables (&validation_tables))
            {
                memcpy(&(f_network_search_result.delivery_desc), &(pl->found), sizeof(DELIVERY_DESC));
            }
            else if (TRUE == IsValidHomeTSRef(&(result->locator.loc.srv_ref), &ts_stored_index))
            {
                memcpy(&(f_network_search_result.delivery_desc), &(pl->found), sizeof(DELIVERY_DESC));
                f_network_search_result.new_ts_found = TRUE;
                ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
                /*remember the locked one among the list of HomeTSs*/
                ENGAPIStorageGetStartupEntryPointIndex(&entry_point_index,
                    front_end_type);
                if (entry_point_index != ts_stored_index)
                {
                    ENGAPIStorageSetStartupEntryPointIndex(ts_stored_index,
                        front_end_type);
                }
#ifdef FEATURE_CABLESCAN
                CABLESCAN_SetHomeTS(&(result->locator.loc.srv_ref));
#endif /* FEATURE_CABLESCAN */
                StopSearch();
            }
            break;

        case NETWORK_SEARCH_TYPE_OTHER:
#ifdef FEATURE_SARFT_SUPPORT
            if (f_network_search_param.search_source == NETWORK_SEARCH_SOURCE_APP)
            {
                memset(&(f_network_search_delivery_desc), 0, sizeof(DELIVERY_DESC));
                memcpy(&(f_network_search_delivery_desc), &(pl->found), sizeof(DELIVERY_DESC));

                EPGE_DBG(("ProcessNewTSFoundEx: Tag [%d] Freq [%d] Sym [%d] Mod [%d] FEC_in_out [%d: %d]",
                    f_network_search_delivery_desc.tag, f_network_search_delivery_desc.network.cable.frequency,
                    f_network_search_delivery_desc.network.cable.symbol_rate,
                    f_network_search_delivery_desc.network.cable.modulation,
                    f_network_search_delivery_desc.network.cable.FEC_inner,
                    f_network_search_delivery_desc.network.cable.FEC_outer));
            }
            f_network_search_context.ts_found = TRUE;
            f_network_search_result.new_ts_found = TRUE;
#endif
            memcpy(&(f_network_search_result.delivery_desc), &(pl->found), sizeof(DELIVERY_DESC));
            ONSIM_HandleNewSearchTSFoundEx(pl, &f_network_search_param);
            break;

        default:
            EPGE_ERROR_DBG(("ProcessNewTSFoundEx: Network Type [%d] not supported",
                f_network_search_param.search_type));
            memcpy(&(f_network_search_result.delivery_desc), &(pl->found), sizeof(DELIVERY_DESC));
            break;
        }

        result->notify_app = TRUE;
    }

    return status;
}

static STATUS ProcessNewTSFound(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    STATUS                      status              =   OK;
    PL_SEARCH_MODE_TS_FOUND     *ts_found_payload   =   NULL;

    if (payload != NULL)
    {
        ts_found_payload = (PL_SEARCH_MODE_TS_FOUND *)payload;
        f_search_state = NETWORK_SEARCH_STATE_TS_FOUND;

        memset(&(f_network_search_result.delivery_desc), 0, sizeof(DELIVERY_DESC));
        memcpy(&(f_network_search_result.delivery_desc), &(ts_found_payload->found), sizeof(DELIVERY_DESC));

        EPGE_DBG(("ProcessNewTSFound: Delivery Tag [%d] ", ts_found_payload->found.tag));

        switch (f_network_search_param.search_type)
        {
            case NETWORK_SEARCH_TYPE_HOME:
                EPGE_DBG(("ProcessNewTSFound: NETWORK_SEARCH_TYPE_HOME"));
                f_network_search_result.new_ts_found = TRUE;
                StopSearch();
                /*ULive01922224 - During auto scan, when the Transport stream(TS) is found on network search, AJS EPG expect an
                ENGINE notification where the 'search_state' is set as 'NETWORK_SEARCH_STATE_TS_FOUND'
                We are instead returning 'NETWORK_SEARCH_STATE_NONE' which is incorrect for this use case*/
                result->notify_app = FALSE;
                NotifyToApp(&result->locator, NETWORK_SEARCH_STATE_HOME_TS_FOUND);
                break;

            case NETWORK_SEARCH_TYPE_OTHER:
                EPGE_DBG(("ProcessNewTSFound: NETWORK_SEARCH_TYPE_OTHER"));
                ONSIM_HandleNewSearchTSFound(ts_found_payload, &f_network_search_param);
                result->notify_app = TRUE;
                break;

            default:
                EPGE_DBG(("ProcessNewTSFound: INVALID NETWORK TYPE"));
                result->notify_app = TRUE;
                break;
        }
    }
    return status;
}

static STATUS ProcessHomeTSFound(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    STATUS status = OK;
    PL_NOTIFY_HOME_TS_FOUND *pl = NULL;

    EPGE_DBG(("ProcessHomeTSFound()"));

    pl = (PL_NOTIFY_HOME_TS_FOUND *)payload;
    f_search_state = NETWORK_SEARCH_STATE_HOME_TS_FOUND;

    f_network_search_result.original_network_id = pl->original_network_id;
    f_network_search_result.transport_stream_id = pl->transport_stream_id;

    result->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    result->locator.loc.srv_ref.original_network_id = pl->original_network_id;
    result->locator.loc.srv_ref.transport_stream_id = pl->transport_stream_id;
    result->locator.loc.srv_ref.service_id = 0;

    switch (f_network_search_param.search_type)
    {
    case NETWORK_SEARCH_TYPE_OTHER:
#ifdef FEATURE_CABLESCAN
        if (CABLE_DELIVERY_TAG == TRANSPORTSTREAM_GetEntryPointType())
        {
            CABLESCAN_SetHomeTS(&(result->locator.loc.srv_ref));
        }
#endif /* FEATURE_CABLESCAN */
        break;

    case NETWORK_SEARCH_TYPE_HOME:
#if ((defined FEATURE_TERRESTRIAL_SUPPORT) || (defined FEATURE_CABLE_SUPPORT))
        if ((f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL) &&
                (f_ter_home_ts_found == FALSE))
        {
            f_ter_home_ts_found = TRUE;
            if( (CLIENT_IsAutoScanOnStartupEnabled() == TRUE) &&
                (f_network_search_param.on_reboot == TRUE) )
            {
                StopSearch();
            }
        }
        else if ((f_network_search_param.network_info_type == NETWORK_TYPE_CABLE) ||
            (f_network_search_param.network_info_type == NETWORK_TYPE_PRESET_CABLE))
        {
            f_network_search_result.new_ts_found = TRUE;
            EPGE_DBG(("ProcessHomeTSFound : NETWORK_SEARCH_TYPE_HOME : stopping scan"));
            StopSearch();
        }
#endif /* FEATURE_TERRESTRIAL_SUPPORT || FEATURE_CABLE_SUPPORT */
        break;

    default:
        EPGE_DBG(("ProcessHomeTSFound[ INVALID NETWORK TYPE]"));
        break;
    }

    result->notify_app = TRUE;
    EPGE_DBG(("ProcessHomeTSFound [status = %d]", status));
    return status;
}

static STATUS ProcessHomeTSNITAcquired(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    STATUS status = OK;
    PL_NIT_ACQUIRED_ON_HOME_TS *pl = NULL;

    pl = (PL_NIT_ACQUIRED_ON_HOME_TS *)payload;
    f_search_state = NETWORK_SEARCH_STATE_HOME_TS_NIT_ACQUIRED;
    f_network_search_result.original_network_id = pl->network_id;
    f_network_search_param.delivery_desc_num = pl->number_of_new_transports;

    result->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    result->locator.loc.srv_ref.original_network_id = pl->network_id;
    result->locator.loc.srv_ref.transport_stream_id = 0;
    result->locator.loc.srv_ref.service_id = 0;

    EPGE_DBG(("ProcessHomeTSNITAcquired[ Network ID:%d, New TS Count:%d ]",
        pl->network_id, pl->number_of_new_transports));

    switch (f_network_search_param.search_type)
    {
    case NETWORK_SEARCH_TYPE_OTHER:
#ifdef FEATURE_CABLESCAN
        if (CABLE_DELIVERY_TAG == TRANSPORTSTREAM_GetEntryPointType())
        {
            CABLESCAN_SetHomeTSNITAcquired(TRUE);
        }
#endif /* FEATURE_CABLESCAN */
        break;

    default:
        EPGE_DBG(("ProcessHomeTSNITAcquired[ INVALID NETWORK TYPE]"));
        break;
    }

    result->notify_app = TRUE;
    EPGE_DBG(("ProcessHomeTSNITAcquired [status = %d]", status));
    return status;
}

static void ProcessNextNetworkSearchStart(_out_ SCAN_RESULT *result)
{
    STATUS status = ERROR;

    f_multi_nw_search.current_idx++;
    if ((f_multi_nw_search.current_idx < f_multi_nw_search.num_of_nw_configured) &&
        (FALSE == f_multi_nw_search.is_aborted_by_epg))
    {
        result->notify_app = FALSE;
        f_search_state = NETWORK_SEARCH_STATE_STOP;
        status = NetworkSearch_StartSearch(&f_multi_nw_search.search_param[f_multi_nw_search.current_idx],
            &f_multi_nw_search.network_info[f_multi_nw_search.current_idx],
            f_multi_nw_search.search_param[f_multi_nw_search.current_idx].start_ts_index, FALSE, FALSE);
        EPGE_DBG(("ProcessNextNetworkSearchStart NetworkSearch_StartSearch status[%d]", status));
    }
    else
    {
        /* No need to set in_progress to FALSE explicitly, as whole structure is reset */
        memset(&f_multi_nw_search, 0, sizeof(MULTI_NW_SEARCH_INFO));
        EPGE_DBG(("ProcessNextNetworkSearchStart notify APP[%d]", result->notify_app));
    }
}

static STATUS ProcessSearchStop(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    STATUS                      status                  = OK;
#ifdef FEATURE_DCSS_REPROGRAMMING
    BOOLEAN scan_type_dcss = FALSE;
    BOOLEAN scan_from_middleware = FALSE;
    BOOLEAN scan_after_reprogramming = FALSE;

#endif

    EPGE_DBG(("ProcessSearchStop: Search Stopped "));

#ifdef FEATURE_DCSS_REPROGRAMMING
    /* DisableEventProcessing added to stop the events which received after stop event only dcss case */
    DCSSReprogram_IsNetworkScanTypeDCSS(&scan_type_dcss);
    if (scan_type_dcss == TRUE)
    {
        /* DisableEventProcessing(); */
        DisableEventProcessing();
    }
    else
    {
        EPGE_DBG(("ProcessSearchStop: DisableEventProcessing call not required in case of non dcss "));
    }
#endif
    DVBSIM_UnlockNewTableProcessing();
    TRANSPORTSTREAM_SetNullXConnRequestState(FALSE);

    result->notify_app = TRUE;

    if(TRUE == f_network_search_param.stop_scan_on_ts_found)
    {
        if(f_network_search_param.search_type == NETWORK_SEARCH_TYPE_HOME)
        {
            ProcessHomeNetworkSearchStop(result);
        }
        else
        {
            ProcessOtherNetworkSearchStop(result);
        }
    }
    else
    {
        EPGE_DBG(("ProcessSearchStop We are not handling anything as application requested for TS scan, APIMAnualTune will be taken caee by APP"));
    }

        /* Free the allocated memory for storing the home n/w
       delivery list once the scan is stopped - STOP notification
       will be received in abort scenarios also */
       NtwrkDelvryDescMemFree();

#ifdef FEATURE_SARFT_SUPPORT
    /* Use before f_search_state variable. Calling shouldn't be changed */
    ProcessSarftSearchStop(result);
#endif
#ifdef  FEATURE_DCSS_REPROGRAMMING

    DCSSReprogram_IsNetworkScanTypeDCSS(&scan_type_dcss);
    if (scan_type_dcss == TRUE)
    {
        if ((f_network_search_result.lock_status == TUNER_LOCKED) && (f_network_search_result.original_network_id ==  CLIENT_GetPrimaryBroadcasterNetworkId()))
        {
            status = NetworkSearch_ProcessDCSSSearchStop();
            if (status != ERROR)
            {
                EPGE_DBG(("NetworkSearch_ProcessDCSSSearchStop Success\n"));
                scan_from_middleware = FALSE;
                PMM_SetScanFromMiddlewareStatus(scan_from_middleware);
            }
            else
            {
                EPGE_ERROR_DBG(("ERROR: NetworkSearch_ProcessDCSSSearchStop Failed\n"));
            }
        }
        else
        {
            PMM_IsDcssScanStartedFromMiddleware(&scan_from_middleware);
            if (scan_from_middleware == TRUE)
            {
                /* On standby case, if scan has initated after reprogramming then start reprogramming not required.
                   Only first time, after scan failed, reprograming required */
                DCSSReprogram_GetScanStatusAfterReprogramming(&scan_after_reprogramming);
                if(scan_after_reprogramming == FALSE)
                {
                   status = ENGAPIDCSSStartReProgramming();
                   if (status != ERROR)
                   {
                       EPGE_DBG(("ENGAPIDCSSStartReProgramming Success\n"));
                   }
                   else
                   {
                     EPGE_ERROR_DBG(("ERROR: ENGAPIDCSSStartReProgramming Failed\n"));
                   }
                }
             }
             else
             {
                status = NetworkSearch_ProcessDCSSSearchStop();
                if (status != ERROR)
                {
                   EPGE_DBG(("NetworkSearch_ProcessDCSSSearchStop Success\n"));
                }
                else
                {
                   EPGE_ERROR_DBG(("ERROR: NetworkSearch_ProcessDCSSSearchStop Failed\n"));
                }
             }
         }
    }

#endif
    ReleaseServiceListBuffer();
    EPGE_DBG(("ProcessSearchStop f_multi_nw_search.is_in_progress[%d] f_multi_nw_search.current_idx[%d]",
        f_multi_nw_search.is_in_progress, f_multi_nw_search.current_idx));

    if (f_multi_nw_search.is_satellite_mapping && f_multi_nw_search.is_in_progress)
    {
        ProcessNextSatelliteMapping(result);
    }
    else if (f_multi_nw_search.is_in_progress)
    {
        ProcessNextNetworkSearchStart(result);
    }

    if(result->notify_app == TRUE)
    {
        f_search_state = NETWORK_SEARCH_STATE_STOP;
        TRANSPORTSTREAM_SignalLockSwitch(0, FALSE);
    }
    EPGE_DBG(("ProcessSearchStop returns %d", status));
    return status;
}

static STATUS ProcessHomeNetworkSearchStop(_out_ SCAN_RESULT *result)
{
    STATUS                      status                  = OK;
    TRANSPORT_STREAM            transport_stream        = {{0}};
    USHORT                      ts_index                = 0;
    USHORT                      ts_stored_index         = 0;
    ULONG                       front_end_type          = INVALID_FRONTEND;
    USHORT                      *ep_src_list            = NULL;
    USHORT                      ep_src_list_size        = 0;
    USHORT                      ep_src_count            = 0;
#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
    TRANSPORT_STREAM            ip_transport_stream     = {{0}};
    FRONTEND_TYPE               front_end_source        = INVALID_FRONTEND;
    ULONG                       front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    USHORT                      num_of_front_end        = 0;
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

    EPGE_DBG(("ProcessHomeNetworkSearchStop"));
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    if(f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL)
    {
        ProcessTerrestrialSearchStop(result);
    }
    else
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    {
        EPGE_DBG(("ProcessHomeNetworkSearchStop: Processing non terrestrial network stop"));
        /* Case for Non Terrestrial Network */
        ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);

        if(f_network_search_result.new_ts_found == TRUE)
        {
            if(CLIENT_AutoUpdateDefaultEntryPointIndex() == TRUE)
            {
                status = CLIENT_GetHomeTSScanEntryPointSource (&ep_src_list, &ep_src_list_size);
                for (ep_src_count = 0; ep_src_count < ep_src_list_size; ep_src_count++)
                {
                    ts_stored_index = 0; /* resetting the index to 0 on each loop */
                    ts_index = 0;
                    if (EP_SOURCE_NVRAM == (USHORT)ep_src_list[ep_src_count])
                    {
                        /*check if the del desc is found in the NVRAM. If yes update entry point index and break the loop*/
                        if (OK == GetIndexOfDeliveryDescriptor(&(f_network_search_result.delivery_desc), front_end_type,
                            &ts_stored_index, NULL))
                        {
                            ENGAPIStorageGetStartupEntryPointIndex(&ts_index, front_end_type);
                            if (ts_index != ts_stored_index)
                            {
                                ENGAPIStorageSetStartupEntryPointIndex(ts_stored_index, front_end_type);
                            }
                            break;
                        }
                    }
                    else if (EP_SOURCE_CLIENT == (USHORT)ep_src_list[ep_src_count])
                    {
                        EPGE_DBG(("ProcessSearchStop: Entry point type is EP_SOURCE_CLIENT "));
                        /*loop through the client.h entry points for a possible del desc match. if found update the
                      startup entry point index by adding ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET. On successive
                      bootups check if the entry point is greater than ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET.
                      If yes get the del desc from client.h else get it from NVRAM */
                        if (OK == GetClientIndexOfDeliveryDescriptor (&(f_network_search_result.delivery_desc), &ts_stored_index))
                        {
                            ENGAPIStorageGetStartupEntryPointIndex(&ts_index, front_end_type);
                            if (ts_index != (ts_stored_index + ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET))
                            {
                                EPGE_DBG(("ProcessSearchStop: store entry point index to NVRAM : indx = [%d] ", (ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET+ts_stored_index)));
                                ENGAPIStorageSetStartupEntryPointIndex((ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET+ts_stored_index), front_end_type);
                            }
                            break;
                        }
                    }
                }
            }
            memcpy(&(transport_stream.ts_delivery_descriptor), &(f_network_search_result.delivery_desc), sizeof(DELIVERY_DESC));
        }
        else
        {
            ENGAPIStorageGetStartupEntryPointIndex(&ts_index, front_end_type);
            /* if the index is greater than base index it means we have to get the delivery descriptor from
            client.h instead of from NVRAM */
            if (ts_index < ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET)
            {
                ENGAPIStorageGetDeliveryDescriptor(ts_index,
                    &(transport_stream.ts_delivery_descriptor), front_end_type);
            }
            else
            {
                /* get the delivery desc from client.h */
                ts_index = ts_index - ENTRY_POINT_CLIENT_INDEX_BASE_OFFSET;
                status = TRANSPORTSTREAM_GetTransportStream (ts_index, front_end_type, &transport_stream);
            }
        }

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
        if (OK == ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end)
            && (num_of_front_end == MAX_SUPPORTED_FRONT_ENDS))
        {
            if ((OK == CLIENT_GetDefaultFETypeBasedOnConnectionType( SOURCE_CONNECTION_TYPE_SI,&front_end_source)) &&
                (front_end_source == IP_FRONTEND))
            {
                /* Here we need to register for SAT FE(secondary) and trigger the manual tune for IP FE(primary) */
                (void)TRANSPORTSTREAM_RegisterSecondaryTransportStream(&transport_stream);
                TRANSPORTSTREAM_DoManualTuneForIPFrontend();
            }
            else
            {

                /* Here we need to register for IP FE(secondary) and trigger the manual tune for SAT FE(primary) */
                if(OK == TRANSPORTSTREAM_GetPreviousLockedTSInfo(IP_FRONTEND, &ip_transport_stream))
                {
                    (void)TRANSPORTSTREAM_RegisterSecondaryTransportStream(&ip_transport_stream);
                }
                else
                {
                    EPGE_DBG(("ProcessSearchStop: Registering of secondary FE(IP) failed"));
                }
                TRANSPORTSTREAM_TuneToTransportStream(TUNER_0, &transport_stream, FALSE);
            }
        }
        else
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */
        {
            TRANSPORTSTREAM_TuneToTransportStream(TUNER_0, &transport_stream, FALSE);

            /* For tuning to IP FE, only after SAT or Cable FE*/
            TRANSPORTSTREAM_DoManualTuneForIPFrontend();
        }
    }

    EPGE_DBG(("ProcessHomeNetworkSearchStop returns %d", status));
    return status;
}

static STATUS ProcessOtherNetworkSearchStop(_out_ SCAN_RESULT *result)
{
    BOOLEAN is_handle_search_stop = TRUE;
    BOOLEAN is_user_stopped       = FALSE;
    STATUS   status               = OK;

    EPGE_DBG(("ProcessOtherNetworkSearchStop"));
    if (f_search_state == NETWORK_SEARCH_STATE_NONE)
    {
        is_user_stopped = TRUE;
    }
#ifdef FEATURE_TERRESTRIAL_SUPPORT
    /*
    Secondary scan is to be performed for a terrestrial network only if:
    1. terrestrial network preference says secondary scan reqd AND
    2. user has not yet stopped the scan AND
    3. current scan is a primary terrestrial scan
    */
    if(f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL)
     {
        if(((f_network_search_param.ter_network_preference == DVB_T_T2) ||
            (f_network_search_param.ter_network_preference == DVB_T2_T)) &&
            (is_user_stopped == FALSE) &&
            (f_network_search_param.is_primary == TRUE))
        {
            EPGE_DBG(("ProcessOtherNetworkSearchStop: starting secondary other network scan"));
            f_network_search_param.is_primary = FALSE;
            status = NetworkSearch_StartSearch(&f_network_search_param, &f_network_search_param.network_info,
                f_network_search_param.start_index, FALSE, f_network_search_param.on_reboot);
            if(status == OK)
            {
                result->notify_app = FALSE;
                is_handle_search_stop = FALSE;
            }
        }
    }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
    if(is_handle_search_stop == TRUE)
    {
        ONSIM_HandleSearchStop(&f_network_search_param, is_user_stopped);
    }
    EPGE_DBG(("ProcessOtherNetworkSearchStop returns %d", status));
    return status;
}

#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
static void ConvertOldToNewChannelInfo(_in_ CHANNEL_INFO *ch_info,
    _out_ CHANNEL_INFO_EX *ch_info_ex)
{
    memset(ch_info_ex, 0, sizeof(CHANNEL_INFO_EX));

    ch_info_ex->type_tag = ch_info->type_tag;
    if (ch_info->type_tag == NETWORK_DVB_EX)
    {
        memcpy(&(ch_info_ex->ch_info.dvb_info_ex.service_ref), &(ch_info->ch_info.dvb_info_ex.service_ref),
            sizeof(SERVICE_REF));
        ch_info_ex->ch_info.dvb_info_ex.eitsc_flag = ch_info->ch_info.dvb_info_ex.eitsc_flag;
        ch_info_ex->ch_info.dvb_info_ex.eitpf_flag = ch_info->ch_info.dvb_info_ex.eitpf_flag;
        ch_info_ex->ch_info.dvb_info_ex.free_ca_mode = ch_info->ch_info.dvb_info_ex.free_ca_mode;
        ch_info_ex->ch_info.dvb_info_ex.running_status = ch_info->ch_info.dvb_info_ex.running_status;
        ch_info_ex->ch_info.dvb_info_ex.service_type = ch_info->ch_info.dvb_info_ex.service_type;
        memcpy(&(ch_info_ex->ch_info.dvb_info_ex.short_name), &(ch_info->ch_info.dvb_info_ex.short_name),
            (sizeof(UBYTE)* BYTES_DVB_CHANNEL_NAME_LEN));
        ch_info_ex->ch_info.dvb_info_ex.pseudo_channel_no = ch_info->ch_info.dvb_info_ex.pseudo_channel_no;
    }
    else
    {
        memcpy(&(ch_info_ex->ch_info.dvb_info.service_ref), &(ch_info->ch_info.dvb_info.service_ref),
            sizeof(SERVICE_REF));
        ch_info_ex->ch_info.dvb_info.eitsc_flag = ch_info->ch_info.dvb_info.eitsc_flag;
        ch_info_ex->ch_info.dvb_info.eitpf_flag = ch_info->ch_info.dvb_info.eitpf_flag;
        ch_info_ex->ch_info.dvb_info.free_ca_mode = ch_info->ch_info.dvb_info.free_ca_mode;
        ch_info_ex->ch_info.dvb_info.running_status = ch_info->ch_info.dvb_info.running_status;
        ch_info_ex->ch_info.dvb_info.service_type = ch_info->ch_info.dvb_info.service_type;
        memcpy(&(ch_info_ex->ch_info.dvb_info.short_name), &(ch_info->ch_info.dvb_info.short_name),
            (sizeof(UBYTE)* BYTES_DVB_CHANNEL_NAME_LEN));
        ch_info_ex->ch_info.dvb_info_ex.pseudo_channel_no = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
    }
}
#endif

#ifndef ENABLE_EMD_SUPPORT
static STATUS ProcessChannelsFound(_in_ void *payload)
{
    CHANNEL_INFO_EX ch_info_ex = {{{0}},0};
#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
    CHANNEL_INFO*    ch_info = NULL;
#endif
    PL_NEW_CHANNEL_DEFINITION_EX *pl = (PL_NEW_CHANNEL_DEFINITION_EX*)payload;
    UBYTE   ch_index    = 0;

    if (pl == NULL)
        return ERROR;

    if ((f_network_search_param.search_type != NETWORK_SEARCH_TYPE_OTHER) ||
        (pl->no_of_services == 0))
    {
        EPGE_DBG(("Wrong Search Type | no_of_services = Zero"));
        goto Exit;
    }
    f_is_serv_found_in_last_scan = TRUE;

    for (; ch_index < pl->no_of_services ; ch_index++)
    {
#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
        ch_info = (CHANNEL_INFO*)(pl->service_list_buff) + ch_index;
        ConvertOldToNewChannelInfo(ch_info, &ch_info_ex);
#else
        memcpy(&ch_info_ex, (CHANNEL_INFO_EX*)(pl->service_list_buff) + ch_index, sizeof(CHANNEL_INFO_EX));
#endif

        EPGE_DBG(("ProcessChannelsFound : Service_no[%d] service_name[%s]",
                            ch_index, ch_info_ex.ch_info.dvb_info_ex.short_name));

        ProcessNewChannel(&ch_info_ex);
    }

    Exit:
    return OK;
}

static void ProcessNewChannel(_in_ CHANNEL_INFO_EX *pl)
{
    SERVICE_REF service_ref = {0,0,0};
    SCAN_RESULT result = {0};

    if (pl->type_tag == NETWORK_DVB_EPG_INFO)
    {
        memcpy(&service_ref, &(pl->ch_info.dvb_info_epg.service_ref),
            sizeof(SERVICE_REF));
    }
    else if (pl->type_tag == NETWORK_DVB_EX)
    {
        memcpy(&service_ref, &(pl->ch_info.dvb_info_ex.service_ref),
       sizeof(SERVICE_REF));
    }
    else
    {
        memcpy(&service_ref, &(pl->ch_info.dvb_info.service_ref),
            sizeof(SERVICE_REF));
    }

    EPGE_DBG(("ProcessNewChannel: Service Ref [%d:%d:%d] ",
        service_ref.service_id, service_ref.transport_stream_id,
        service_ref.original_network_id));

    if ((CLIENT_IsHomeNwServiceNotAllowedInAutoScan() == TRUE)   &&
        (service_ref.original_network_id == CLIENT_GetPrimaryBroadcasterNetworkId()))
    {
        f_search_state = NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_HOME;
        result.notify_app = TRUE;
    }
    else
    {
        f_search_state = NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_OTHER;
    }

    EPGE_DBG(("ProcessNewChannel: f_search_state[%d]", f_search_state));

    if (f_search_state == NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_OTHER)
    {
        switch (f_network_search_param.network_info_type)
        {
        case NETWORK_TYPE_CABLE:
        case NETWORK_TYPE_PRESET_CABLE:
#ifdef FEATURE_CABLE_SUPPORT
            EPGE_DBG(("ProcessNewChannel: CABLE_DELIVERY_TAG"));
            if ((service_ref.original_network_id == f_network_search_result.original_network_id) &&
                (service_ref.transport_stream_id == f_network_search_result.transport_stream_id))
            {
                f_network_search_param.scan_mode = NETWORK_SEARCH_SCAN_MODE_ALL;
                ONSIM_HandleNewChannelFound(pl, &f_network_search_param, &result);
            }
#endif /* FEATURE_CABLE_SUPPORT */
            break;

        default:
            EPGE_DBG(("ProcessNewChannel: Default: others"));
            ONSIM_HandleNewChannelFound(pl, &f_network_search_param, &result);
            break;
        }
    }

    if (f_multi_nw_search.is_satellite_mapping && f_multi_nw_search.is_in_progress && (NETWORK_TYPE_SATELLITE == f_network_search_param.network_info_type))
    {
        NETWORK_MAPPING_INFO    nw_mapping          = {0};

        if ((OK == CLIENT_GetNetworkMappingInfo(&nw_mapping)) &&
            (service_ref.original_network_id == nw_mapping.network.sat_nw_info.ONID[f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_sat]))
        {
            UpdateNewSignalDetectedInfo();
            MoveNextSatIdx();
            StopSearch();
        }
    }
    else if (result.notify_app == TRUE)
    {
        EPGE_DBG(("ProcessNewChannel :: Notify EPG for service found for TSREF=[%d %d %d]",
                    result.locator.loc.srv_ref.service_id,result.locator.loc.srv_ref.transport_stream_id,
                    result.locator.loc.srv_ref.original_network_id));
        NotifyToApp(&result.locator, f_search_state);
    }
}
#else
static STATUS ProcessChannelsFound(_in_ void *payload)
{
    STATUS status = OK;
    DBS_PL_APP_NEW_CHANNEL_FOUND *pl = (DBS_PL_APP_NEW_CHANNEL_FOUND *)payload;
    UBYTE ch_index  = 0;

    if (pl == NULL)
        return ERROR;

    if ((f_network_search_param.search_type != NETWORK_SEARCH_TYPE_OTHER) ||
        (pl->no_of_services == 0))
    {
        EPGE_DBG(("Wrong Search Type | no_of_services = Zero"));
        status = ERROR;
    }
    f_is_serv_found_in_last_scan = TRUE;

    EPGE_DBG(("ProcessChannelsFound: no_of_services scanned [%d] scan_result [0x%x]",
        pl->no_of_services, pl->scan_result));

    for (; ch_index < pl->no_of_services; ch_index++)
    {
        ProcessNewChannel(pl->scan_result + ch_index);
    }

    /* Freeing the allocated memory */
    APIFree(pl->scan_result);

    return status;
}

static void ProcessNewChannel(_in_ SCAN_RESULT *scan_result)
{
    EPGE_DBG(("ProcessNewChannel: Service Ref [%d:%d:%d] ",
        scan_result->locator.loc.srv_ref.service_id,
        scan_result->locator.loc.srv_ref.transport_stream_id,
        scan_result->locator.loc.srv_ref.original_network_id));

    if ((CLIENT_IsHomeNwServiceNotAllowedInAutoScan() == TRUE)   &&
        (scan_result->locator.loc.srv_ref.original_network_id == CLIENT_GetPrimaryBroadcasterNetworkId()))
    {
        f_search_state = NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_HOME;
    }
    else
    {
        f_search_state = NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_OTHER;
    }

    EPGE_DBG(("ProcessNewChannel: f_search_state[%d]", f_search_state));

    if (f_search_state == NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_OTHER)
    {
        switch (f_network_search_param.network_info_type)
        {
        case NETWORK_TYPE_CABLE:
        case NETWORK_TYPE_PRESET_CABLE:
#ifdef FEATURE_CABLE_SUPPORT
            EPGE_DBG(("ProcessNewChannel: CABLE_DELIVERY_TAG"));
            if ((scan_result->locator.loc.srv_ref.original_network_id == f_network_search_result.original_network_id) &&
                (scan_result->locator.loc.srv_ref.transport_stream_id == f_network_search_result.transport_stream_id))
            {
                f_network_search_param.scan_mode = NETWORK_SEARCH_SCAN_MODE_ALL;
            }
#endif /* FEATURE_CABLE_SUPPORT */
            break;

        default:
            EPGE_DBG(("ProcessNewChannel: Default: others"));
            break;
        }
    }

    if (scan_result->notify_app == TRUE)
    {
        EPGE_DBG(("ProcessNewChannel:: Notify EPG for service found for TSREF[%d %d %d]",
                    scan_result->locator.loc.srv_ref.service_id,
                    scan_result->locator.loc.srv_ref.transport_stream_id,
                    scan_result->locator.loc.srv_ref.original_network_id));
        NotifyToApp(&scan_result->locator, f_search_state);
    }
}
#endif

#if API == 40
static STATUS ProcessNetworkSearchXConnectionNewStatus(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    STATUS status = OK;
    XCONNECTION xconn  = XCONNECTION_INVALID;

    if ((f_network_search_result.null_cons_wait == TRUE) &&
        (f_search_state == NETWORK_SEARCH_STATE_NONE))
    {
        status = APIGetXConnectionByType(&xconn, XCONNTYPE_NULL_CONSUMER);

        if (status == OK)
        {
            status = SetSearchTable();
            f_network_search_result.null_cons_wait = FALSE;
        }
        else
        {
            EPGE_DBG(("ProcessNetworkSearchXConnectionNewStatus "
                "[APIGetXConnectionByType status = %d]", status ));
        }
    }

    status = OK;
    result->notify_app = FALSE;

    return status;
}
#endif

static STATUS ProcessNewTSStatus(_in_ void* payload, _out_ SCAN_RESULT *result)
{
    PL_SEARCH_MODE_TS_STATUS     *ts_status_payload   =   NULL;
    STATUS                       status = OK;

    EPGE_ENTRY_DBG(("ProcessNewTSStatus"));

    /* As we have to notify this event here, we should not notify later */
    if (payload != NULL)
    {
        ts_status_payload = (PL_SEARCH_MODE_TS_STATUS *)payload;

        f_network_search_result.lock_status = ts_status_payload->lock_status;
        f_network_search_result.transport_stream_id = ts_status_payload->transport_stream_id;
        f_network_search_result.original_network_id = ts_status_payload->original_network_id;
        f_network_search_result.tables_acquired = ts_status_payload->tables_acquired;

#ifdef FEATURE_OPEN_APP_SUPPORT
        /* Fill TS ID and NWID in locator object if tuner is not locked MW will give the last successfull
            network-ID and TS-ID. which is being set */
        if(( f_network_search_param.scan_type == NETWORK_SEARCH_SCAN_TYPE_AUTO ) &&
            ( ts_status_payload->lock_status == TUNER_NOT_LOCKED ))
        {
            result->locator.loc.srv_ref.transport_stream_id = f_network_search_result.search_progress_count;
        }
        else
#endif /* FEATURE_OPEN_APP_SUPPORT */
        {
            result->locator.loc.srv_ref.transport_stream_id = f_network_search_result.transport_stream_id;
        }

        result->locator.loc.srv_ref.original_network_id = f_network_search_result.original_network_id;

        /* Copy delivery decsriptor */
        memcpy(&f_network_search_result.delivery_desc, &ts_status_payload->desc, sizeof(DELIVERY_DESC));

        /* Copy signal information */
        f_network_search_result.signal_information.signalQuality = ts_status_payload->signal_quality.signal_margin;
        f_network_search_result.signal_information.signalStrength = ts_status_payload->signal_quality.signal_level;
        f_network_search_result.signal_information.carrierNoiseRatio = ts_status_payload->signal_quality.carrier_noise;
        f_network_search_result.signal_information.bitErrorRate = TRANSPORTSTREAM_GetBitErrorRate(ts_status_payload->signal_quality.error_count,
                         ts_status_payload->signal_quality.error_window);

        result->notify_app = TRUE;

        f_search_state = NETWORK_SEARCH_STATE_TS_SIGNAL_INFORMATION;
    }

    return status;
}

static void EnableEventProcessing(void)
{
    f_process_search_events = TRUE;
}

static void DisableEventProcessing(void)
{
    f_process_search_events = FALSE;
}

/* This function returrns TRUE if the Search Event sent by CORE has to be processed, returns FALSE otherwise. */
static BOOLEAN IsEventProcessingEnabled(ULONG search_event)
{
    BOOLEAN is_processing_required = TRUE;

    /* An event shouldn't be processed if f_process_search_events is FALSE, unless it is EV_NETWORK_SEARCH_MODE_STOP. */
    if((f_process_search_events == FALSE) && (search_event != EV_NETWORK_SEARCH_MODE_STOP))
    {
        is_processing_required = FALSE;
    }

    return is_processing_required;
}

static STATUS SetNetworkSearchConfigToCore(void)
{
    STATUS status = OK;
#if ((defined FEATURE_SATELLITE_SUPPORT) || (defined FEATURE_TERRESTRIAL_SUPPORT) || (defined FEATURE_IP_SUPPORT))
    NETWORK_SEARCH_CONFIG config = {0};
#endif
#ifdef FEATURE_CABLE_SUPPORT
    TABLE_TYPE table_type = 0;
    LINKAGE_REF linkage_ref = {0};
    STATUS linkage_validation = CLIENT_GetLinkageDescriptorInfo(&table_type, &linkage_ref);
#endif /* FEATURE_CABLE_SUPPORT */

#if ((defined FEATURE_SATELLITE_SUPPORT) || (defined FEATURE_CABLE_SUPPORT))
    USHORT validation_tables = 0;
    STATUS table_validation = CLIENT_GetHomeTSScanValidationTables (&validation_tables);
#endif /* FEATURE_SATELLITE_SUPPORT || FEATURE_CABLE_SUPPORT */

#if ((defined FEATURE_SATELLITE_SUPPORT) || (defined FEATURE_IP_SUPPORT))
    /* This validation is done for APP Source scan, if this is not defined we will
       check for above table_validation, both are not set then engine passes none for
       table validation while tuning. */
    USHORT ts_validation_tables = 0;
    STATUS ts_table_validation = CLIENT_GetTSScanValidationTables (f_network_search_param.network_info_type ,
                                                                &ts_validation_tables);
#endif

#if ((defined FEATURE_SATELLITE_SUPPORT) || (defined FEATURE_TERRESTRIAL_SUPPORT) || (defined FEATURE_IP_SUPPORT))
    config.is_signal_monitor_req = f_network_search_param.isSignalMonitorReq;
#endif

    switch (f_network_search_param.network_info_type)
    {
        case NETWORK_TYPE_TERRESTRIAL:
#ifdef FEATURE_TERRESTRIAL_SUPPORT
            status = TerSetNetworkSearchConfigToCore();
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
            break;

        case NETWORK_TYPE_ISDB_TERRESTRIAL:
#ifdef FEATURE_TERRESTRIAL_SUPPORT
            config.tag = STEP_SCAN_TYPE_TAG;
            config.type.config_scan_type = CONFIG_SCAN_TYPE_ISDB_Tb;

            status = APISetNetworkSearchConfiguration(&config);

            memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));

            if ( (status == OK) && (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_OTHER) )
            {
                config.tag = STEP_SCAN_TABLES_TAG;
                config.type.step_scan_tables = STEP_SCAN_SELECT_TABLE_SDTA;
                status = APISetNetworkSearchConfiguration(&config);
            }
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
            break;

        case NETWORK_TYPE_CABLE:
        case NETWORK_TYPE_PRESET_CABLE:
#ifdef FEATURE_CABLE_SUPPORT
            status = CabSetNetworkSearchConfigToCore(linkage_validation, table_type, linkage_ref,
                            table_validation, validation_tables);
#endif /* FEATURE_CABLE_SUPPORT */
            break;

        case NETWORK_TYPE_SATELLITE:
#ifdef FEATURE_SATELLITE_SUPPORT
            if (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_HOME)
            {
                /* Choose Host PID based on NW type */
                config.tag = STEP_SCAN_NETWORK_TYPE_TAG;
                config.type.is_home_nw_scan = TRUE;
                status = APISetNetworkSearchConfiguration(&config);
                EPGE_DBG(("SetNetworkSearchConfigToCore: tag = %u, is_home_nw_scan = %u", config.tag,config.type.is_home_nw_scan));

                /* Home TS */
                config.tag = STEP_SCAN_TABLES_TAG;

                if((TRUE != f_network_search_param.on_reboot) && (OK == ts_table_validation))
                {
                    config.type.step_scan_tables = ts_validation_tables;
                }
                else if (OK == table_validation)
                {
                    config.type.step_scan_tables = validation_tables;
                }
                else
                {
                    config.type.step_scan_tables = STEP_SCAN_SELECT_TABLE_NONE;
                }
            }
            else if (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_OTHER)
            {
                /* Third partyscan */
                config.tag = STEP_SCAN_TABLES_TAG;
                config.type.step_scan_tables = STEP_SCAN_SELECT_TABLE_SDTA;
            }
            EPGE_DBG(("SetNetworkSearchConfigToCore: config.tag = %u, config.type.step_scan_tables = %u",config.tag,config.type.step_scan_tables));
            status = APISetNetworkSearchConfiguration(&config);
#endif /* FEATURE_SATELLITE_SUPPORT */
            break;

        case NETWORK_TYPE_IP:
#ifdef FEATURE_IP_SUPPORT
            if(f_network_search_param.search_type == NETWORK_SEARCH_TYPE_HOME)
            {
                config.tag = STEP_SCAN_TABLES_TAG;
                if((TRUE != f_network_search_param.on_reboot) && (OK == ts_table_validation))
                {
                    config.type.step_scan_tables = ts_validation_tables;
                }
                else
                {
                    config.type.step_scan_tables = STEP_SCAN_SELECT_TABLE_NONE;
                }
            }
            EPGE_DBG(("SetNetworkSearchConfigToCore: config.tag = %u, config.type.step_scan_tables = %u",config.tag,config.type.step_scan_tables));
            status = APISetNetworkSearchConfiguration(&config);
#endif /* FEATURE_IP_SUPPORT */
            break;

        case NETWORK_TYPE_ATSC_TERRESTRIAL:
#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
            status = SetSearchConfigurationForATSC();
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */
            break;

    }

    /* ULive01737685 :: Engine needed services only on the other network services
       and not on the HOME TS. And hence not required to register the memory*/
    if ((status == OK) &&
        (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_OTHER))
    {
        status = RegisterMemoryForScanning();
    }

    EPGE_DBG(("SetNetworkSearchConfigToCore: return %d", status));
    return status;
}

#if ((defined FEATURE_CABLE_SUPPORT) || (defined FEATURE_TERRESTRIAL_SUPPORT))
static STATUS SetTableConfigToCore(TABLE_TYPE table, USHORT bat_nit_id, UBYTE linkage)
{
    NETWORK_SEARCH_CONFIG config = {0};
    STATUS status = OK;

    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));

    config.tag = HOME_TS_PARAMS_TAG;
    config.type.home_ts_params.home_ts_search_table = table;
    config.type.home_ts_params.bat_nit_id = bat_nit_id;
    config.type.home_ts_params.linkage_type = linkage;
    status = APISetNetworkSearchConfiguration(&config);
    return status;
}
#endif /* FEATURE_CABLE_SUPPORT || FEATURE_TERRESTRIAL_SUPPORT */

static STATUS GetIndexOfDeliveryDescriptor(_in_ DELIVERY_DESC *desc_ref, _in_ ULONG front_end_type,
    _out_ USHORT *ts_stored_index, _out_ BOOLEAN *is_tag_changed)
{
    STATUS status = OK;
    USHORT ts_index = 0;
    BOOLEAN is_found = FALSE;
    DELIVERY_DESC delivery_desc = {0};

    for (ts_index = 0; (ts_index < EPGE_NV_MAX_ENTRY_POINTS) && (OK == status); ts_index++)
    {
        status = ENGAPIStorageGetDeliveryDescriptor(ts_index, &delivery_desc,
            front_end_type);

        if (OK == status)
        {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
            if(f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL)
            {
                status = TRANSPORTSTREAM_CompareTerrestrialDeliveryDescriptor(desc_ref, &delivery_desc, &is_found);
            }
            else
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
            {
                status = TRANSPORTSTREAM_CompareDeliveryDescriptor(desc_ref, &delivery_desc, &is_found);
            }
            if (TRUE == is_found)
            {
                if(is_tag_changed != NULL)
                {
                    if(desc_ref->tag != delivery_desc.tag)
                    {
                        *is_tag_changed = TRUE;
                    }
                }
                *ts_stored_index = ts_index;
                break;
            }
        }
    }
    if (TRUE != is_found)
    {
        status = ERROR;
    }

    EPGE_DBG(("GetIndexOfDeliveryDescriptor() status = [%d] ts_stored_index = [%d]", status, *ts_stored_index));

    return status;
}

static STATUS GetClientIndexOfDeliveryDescriptor (_in_ DELIVERY_DESC * desc_ref, _out_ USHORT * client_index)
{
    DELIVERY_DESC tmp_delivery_desc = {0};
    BOOLEAN is_found = FALSE;
    STATUS status = OK;
    USHORT  ep_client_index = 0;
    USHORT client_tuning_data_list_size = 0;

    tmp_delivery_desc.tag = CLIENT_EntryPointType ();
    client_tuning_data_list_size = CLIENT_getDefaultTuningDataListSize(tmp_delivery_desc.tag);

    for (ep_client_index = 0; ep_client_index < client_tuning_data_list_size; ep_client_index++)
    {
        status = CLIENT_getDefaultTuningData (ep_client_index, &tmp_delivery_desc);
        if (OK == status)
        {
#ifdef FEATURE_TERRESTRIAL_SUPPORT
            if(f_network_search_param.network_info_type == NETWORK_TYPE_TERRESTRIAL)
            {
                status = TRANSPORTSTREAM_CompareTerrestrialDeliveryDescriptor(desc_ref, &tmp_delivery_desc, &is_found);
            }
            else
#endif /* FEATURE_TERRESTRIAL_SUPPORT */
            {
                status = TRANSPORTSTREAM_CompareDeliveryDescriptor(desc_ref, &tmp_delivery_desc, &is_found);
            }
            if (TRUE == is_found)
            {
                *client_index = ep_client_index;
                break;
            }
        }
        else
        {
            EPGE_DBG(("GetClientIndexOfDeliveryDescriptor : CLIENT_getDefaultTuningData returned ERROR status = [0x%x] for entry [%d]", status, ep_client_index));
        }
    }
    EPGE_DBG(("GetClientIndexOfDeliveryDescriptor : status = [0x%x] index = [%d]", status, *client_index));
    return status;
}

#ifdef FEATURE_SATELLITE_SUPPORT
static STATUS GetSatelliteDeliveryDescriptorListFromClientOtherNetwork(
    SATELLITE_NETWORK_INFO *network_info, UBYTE start_index)
{
    STATUS status = ERROR;
    CLIENT_NETWORK_INFO client_net_info = {{0}};
    NETWORK_CONFIG network_config = {{{0}}};
    USHORT desc_list_index = 0;

    if(f_network_search_param.scan_type == NETWORK_SEARCH_SCAN_TYPE_SINGLE)
    {
        f_network_search_param.delivery_desc_num = 1;
    }

    EPGE_DBG(("GetSatelliteDeliveryDescriptorListFromClientOtherNetwork: f_network_search_param.scan_type = %u",f_network_search_param.scan_type));

    if (TRANSPORTSTREAM_GetEntryPointType() != IP_DELIVERY_TAG)
    {
        status = CLIENT_GetClientNetworkInfo(network_info->network_config.network_id, &client_net_info);
        EPGE_DBG(("GetSatelliteDeliveryDescriptorListFromClientOtherNetwork: client_net_info.name = %s",client_net_info.network_name));
        if(status == OK)
        {
            EPGE_DBG(("GetSatelliteDeliveryDescriptorListFromClientOtherNetwork: start_index = %u, client_net_info.num_transponder = %u",start_index,client_net_info.num_transponder));
            if(start_index != (client_net_info.num_transponder-1))
            {
                for(desc_list_index = 0; ((start_index < (client_net_info.num_transponder-1 ))
                    && (desc_list_index < f_network_search_param.delivery_desc_num)
                    && (desc_list_index < EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS));
                    desc_list_index++, start_index++)
                {
                    memcpy(&(f_network_del_desc_list[desc_list_index]),
                        &((client_net_info.ts_list[start_index]).ts_delivery_descriptor),sizeof(DELIVERY_DESC));
                }
                if ((network_info->network_config.network_id > 0) && (f_network_search_param.scan_type == NETWORK_SEARCH_SCAN_TYPE_AUTO))
                {
                    status = ENGAPIStorageGetNetworkConfig(network_info->info_index,
                        &network_config);
                    if(status == OK)
                    {
                        memcpy(&(f_network_del_desc_list[desc_list_index++]),
                            &(network_config.transport_stream.ts_delivery_descriptor),sizeof(DELIVERY_DESC));
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("GetSatelliteDeliveryDescriptorListFromClientOtherNetwork [ENGAPIStorageGetNetworkConfig failed ]"));
                    }
                }
                if(desc_list_index >0)
                {
                    f_network_search_param.delivery_desc_num = desc_list_index;
                }
                else
                {
                    EPGE_DBG(("GetSatelliteDeliveryDescriptorListFromClientOtherNetwork[ desc_list_index = %d]",
                        desc_list_index ));
                    status = ERROR;
                }

                EPGE_DBG(("GetSatelliteDeliveryDescriptorListFromClientOtherNetwork: desc_list_index = %u",desc_list_index));
            }
            else
            {
                f_network_del_desc_list[0] = network_info->network_config.transport_stream.ts_delivery_descriptor;
                f_network_search_param.delivery_desc_num  = 1;
                EPGE_DBG(("GetSatelliteDeliveryDescriptorListFromClientOtherNetwork[ delivery_desc_num = %d], network_name = %s",
                    f_network_search_param.delivery_desc_num, network_info->network_config.network_name ));
                status = OK;
            }
        }
        else
        {
            EPGE_DBG(("GetSatelliteDeliveryDescriptorListFromClientOtherNetwork[ CLIENT_GetClientNetworkInfo status = %d]", status ));
        }
    }
    EPGE_DBG(("GetSatelliteDeliveryDescriptorListFromClientOtherNetwork[ status = %d ]", status ));
    return status;
}

static void SatelliteIsHometransponderActive(_in_ SERVICE_REF *service,
                        _in_ TRANSPORT_STREAM home_trns_stream, _out_ BOOLEAN *is_home_transponder_active)
{
    DELIVERY_DESC del_desc = {0};
    STATUS status = ERROR;

    EPGE_DBG(("SatelliteIsHometransponderActive"));
    del_desc.tag = SAT_DELIVERY_SYSTEM;
    EPGE_DBG(("SatelliteIsHometransponderActive[ service.service_id = %d f_network_search_param.network_type =%d f_network_search_result.new_ts_found =%d]",
        service->service_id, f_network_search_param.search_type, f_network_search_result.new_ts_found));

    if((service->service_id == 0)&& (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_HOME) &&
       (f_network_search_result.new_ts_found== TRUE))
    {
        if (((home_trns_stream.ts_delivery_descriptor.network.satellite.frequency != f_network_search_result.delivery_desc.network.satellite.frequency)||
        (home_trns_stream.ts_delivery_descriptor.network.satellite.symbol_rate != f_network_search_result.delivery_desc.network.satellite.symbol_rate)||
        (home_trns_stream.ts_delivery_descriptor.network.satellite.polarisation != f_network_search_result.delivery_desc.network.satellite.polarisation)))
        {
        	*is_home_transponder_active = TRUE;
        	f_network_search_result.new_ts_found  = FALSE;
        }
        else
        {
        	EPGE_DBG(("SatelliteIsHometransponderActive[Home TS MATCHES with scanTS ]"));
        }
    }
    else
    {
        status = ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef(service,&del_desc);

        if (status == OK)
        {
            if (((home_trns_stream.ts_delivery_descriptor.network.satellite.frequency != del_desc.network.satellite.frequency)||
            (home_trns_stream.ts_delivery_descriptor.network.satellite.symbol_rate != del_desc.network.satellite.symbol_rate)||
            (home_trns_stream.ts_delivery_descriptor.network.satellite.polarisation != del_desc.network.satellite.polarisation)))
            {
                *is_home_transponder_active = TRUE;
            }
            else
            {
    		    EPGE_DBG(("SatelliteIsHometransponderActive[Home TS MATCHES with service delivey desc ]"));
            }
        }
        else
        {
            EPGE_DBG(("SatelliteIsHometransponderActive[ status = %d]", status ));
        }
    }
}
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
static STATUS CabSetNetworkSearchConfigToCore(_in_ STATUS linkage_validation,
                        _in_ TABLE_TYPE table_type, _in_ LINKAGE_REF linkage_ref,
                        _in_ STATUS table_validation, _in_ USHORT validation_tables)
{
    NETWORK_SEARCH_CONFIG config = {0};
    USHORT bat_nit_id = 0;
    STATUS status = OK;

    EPGE_DBG(("CabSetNetworkSearchConfigToCore"));

    /* check if home ts validation should be based on linkage type */
    if (OK == linkage_validation)
    {
        if(f_network_search_param.search_type == NETWORK_SEARCH_TYPE_OTHER)
        {
            switch (table_type)
            {
            case BAT:
                status = VIDEOGUARD_GetBouquetID(&bat_nit_id);
                break;
            case NIT:
                status = ENGAPIStorageGetNetworkId(&bat_nit_id);
                break;
            default:
                break;
            }

            if (status == OK)
            {
                status = SetTableConfigToCore (table_type, bat_nit_id, linkage_ref.linkage_type);
            }
        }
    }
    /* OR check if home ts validation should be based on table type. If more than one table need to be
       validated then call APISetNetworkSearchConfiguration for each table type*/
    else if (OK == table_validation)
    {
        if(f_network_search_param.search_type == NETWORK_SEARCH_TYPE_HOME)
        {
            EPGE_DBG(("CabSetNetworkSearchConfigToCore: validation_tables = [0x%x] ", validation_tables));
            if ((validation_tables & STEP_SCAN_SELECT_TABLE_NIT) == STEP_SCAN_SELECT_TABLE_NIT)
            {
                if(OK == ENGAPIStorageGetNetworkId(&bat_nit_id))
                {
                    status = SetTableConfigToCore (NIT, bat_nit_id, INVALID_LINKAGE_TYPE);
                    EPGE_DBG(("CabSetNetworkSearchConfigToCore: configured search param for n/w id = [0x%x] status = [0x%x]", bat_nit_id, status));
                }
                else
                {
                    EPGE_DBG(("CabSetNetworkSearchConfigToCore: ENGAPIStorageGetNetworkId failed !!!"));
                }
            }
            if ((validation_tables & STEP_SCAN_SELECT_TABLE_BAT) == STEP_SCAN_SELECT_TABLE_BAT)
            {
                if(OK == VIDEOGUARD_GetBouquetID(&bat_nit_id))
                {
                    status = SetTableConfigToCore (BAT, bat_nit_id, INVALID_LINKAGE_TYPE);
                    EPGE_DBG(("CabSetNetworkSearchConfigToCore: configured search param for bouqet id = [0x%x] status = [0x%x]", bat_nit_id, status));
                }
                else
                {
                    EPGE_DBG(("CabSetNetworkSearchConfigToCore: VIDEOGUARD_GetBouquetID failed !!!"));
                }
            }
        }
    }

    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));

    /* Table to schedule tables while scanning for Cable Projects
      |---------------------------------------------------------------|
      | Scan Type       |        TC/Sarkar Express   |  KBW / OCN
      |---------------------------------------------------------------|
      | Home TS Scan  |  BAT + NIT + SDTA  |  SDTA | NIT  |
      |---------------------------------------------------------------|
      | Service Scan    |  BAT + NIT + SDTA  |  SDTA | NIT  |
      |---------------------------------------------------------------|
      HomeTs is decided thru NIT in KBW and OCN Project
      but thru BAT in TC. It is decided through NIT & BAT in Sarkar express .
      Also, NO SI TABLE shall be scheduled, if none of LinkageDescriptorInfo
      and HomeTSScanValidationTables are defined for a project.(Ex:TrueVision)*/

    config.tag = STEP_SCAN_TABLES_TAG;
    if ((linkage_validation == ERROR) && (table_validation == ERROR))
    {
        config.type.step_scan_tables = STEP_SCAN_SELECT_TABLE_NONE;
    }
    else if ((table_type == BAT) || ((validation_tables & STEP_SCAN_SELECT_TABLE_BAT) == STEP_SCAN_SELECT_TABLE_BAT))
    {
        config.type.step_scan_tables = (STEP_SCAN_SELECT_TABLE_SDTA |
            STEP_SCAN_SELECT_TABLE_NIT | STEP_SCAN_SELECT_TABLE_BAT);
    }
    else
    {
        config.type.step_scan_tables = (STEP_SCAN_SELECT_TABLE_SDTA |
            STEP_SCAN_SELECT_TABLE_NIT);
    }

#ifdef FEATURE_SARFT_SUPPORT
    if(f_network_search_param.search_source == NETWORK_SEARCH_SOURCE_APP)
    {
        APIEnableBouquet(0);
        config.type.step_scan_tables = (STEP_SCAN_SELECT_TABLE_NIT | STEP_SCAN_SELECT_TABLE_BAT );
    }
    else
    {
        config.type.step_scan_tables = STEP_SCAN_SELECT_TABLE_SDTA;
    }
#endif

    status = APISetNetworkSearchConfiguration(&config);
    EPGE_DBG(("CabSetNetworkSearchConfigToCore status[%d]",status));
    return status;
}

/*TODO-- refator the logic with the service list creation*/
/*get the other network delivery descriptor from the client*/
static STATUS GetCableDeliveryDescriptorListFromClientOtherNetwork(
    PRESET_CABLE_NETWORK_INFO *network_info, UBYTE start_index)
{
    STATUS status = ERROR;
    CLIENT_NETWORK_INFO 	client_net_info = {{0}};
    USHORT desc_list_index = 0;

    EPGE_DBG(("GetCableDeliveryDescriptorListFromClientOtherNetwork[ f_network_search_param.scan_type = %d]",
        f_network_search_param.scan_type ));
    if(f_network_search_param.scan_type == NETWORK_SEARCH_SCAN_TYPE_SINGLE)
    {
        f_network_search_param.delivery_desc_num = 1;
    }

    if (TRANSPORTSTREAM_GetEntryPointType() != IP_DELIVERY_TAG)
    {
        status = CLIENT_GetClientNetworkInfo(network_info->network_config.network_id, &client_net_info);
        if(status == OK)
        {
            if(start_index !=(client_net_info.num_transponder-1))
            {
                for(desc_list_index = 0; ((start_index < (client_net_info.num_transponder-1 ))
                    && (desc_list_index < f_network_search_param.delivery_desc_num)
                    && (desc_list_index < EPGE_NETWORKSEARCH_MAX_TRANSPORT_STREAMS));
                    desc_list_index++, start_index++)
                {
                    memcpy(&(f_network_del_desc_list[desc_list_index]),
                        &((client_net_info.ts_list[start_index]).ts_delivery_descriptor),sizeof(DELIVERY_DESC));
                }
                if(desc_list_index > 0)
                {
                    f_network_search_param.delivery_desc_num = desc_list_index;
                }
                else
                {
                    status = ERROR;
                    EPGE_DBG(("GetCableDeliveryDescriptorListFromClientOtherNetwork[ status = %d desc_list_index =%d]",
                        status,desc_list_index));
                }
            }
            else
            {
                f_network_del_desc_list[0] = network_info->network_config.transport_stream.ts_delivery_descriptor;
                f_network_search_param.delivery_desc_num  = 1;
                EPGE_DBG(("GetCableDeliveryDescriptorListFromClientOtherNetwork[delivery_desc_num = %d]",
                    f_network_search_param.delivery_desc_num ));
                status       = OK;
            }
        }
        else
        {
        EPGE_DBG(("GetCableDeliveryDescriptorListFromClientOtherNetwork[ CLIENT_GetClientNetworkInfo status = %d]", status ));
        }
    }
    EPGE_DBG(("GetCableDeliveryDescriptorListFromClientOtherNetwork[ status = %d]", status ));
    return status;
}

static void CableIsHometransponderActive(_in_ SERVICE_REF *service,
                        _in_ TRANSPORT_STREAM home_trns_stream, _out_ BOOLEAN *is_home_transponder_active)
{
    DELIVERY_DESC del_desc = {0};
    STATUS status = ERROR;

    EPGE_DBG(("CableIsHometransponderActive"));

    del_desc.tag = CABLE_DELIVERY_SYSTEM;
    if((service->service_id == 0) && (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_HOME)
    	&& (f_network_search_result.new_ts_found == TRUE))
    {
        if (((home_trns_stream.ts_delivery_descriptor.network.cable.frequency == f_network_search_result.delivery_desc.network.cable.frequency)||
        (home_trns_stream.ts_delivery_descriptor.network.cable.symbol_rate == f_network_search_result.delivery_desc.network.cable.symbol_rate)||
        (home_trns_stream.ts_delivery_descriptor.network.cable.modulation == f_network_search_result.delivery_desc.network.cable.modulation)))
        {
            *is_home_transponder_active = TRUE;
            f_network_search_result.new_ts_found	= FALSE;
        }
        else
        {
            EPGE_DBG(("CableIsHometransponderActive[Home TS MATCHES with scanTS ]"));
        }
    }
    else
    {
        status = ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef(service,&del_desc);
        if (status == OK)
        {
            if (((home_trns_stream.ts_delivery_descriptor.network.cable.frequency == del_desc.network.cable.frequency)||
            (home_trns_stream.ts_delivery_descriptor.network.cable.symbol_rate == del_desc.network.cable.symbol_rate)||
            (home_trns_stream.ts_delivery_descriptor.network.cable.modulation == del_desc.network.cable.modulation)))
            {
                *is_home_transponder_active = TRUE;
            }
            else
            {
                EPGE_DBG(("CableIsHometransponderActive[Home TS MATCHES with service delivey desc ]"));
            }
        }
        else
        {
            EPGE_DBG(("CableIsHometransponderActive[ status = %d]", status ));
        }
    }
}
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
static void BuildTerrestrialDeliveryDescriptor(_in_ USHORT desc_list_index)
{
    EPGE_DBG(("BuildTerrestrialDeliveryDescriptor : processing %d delivery index\n", desc_list_index));
    if(f_network_search_param.tag_to_scan != f_network_del_desc_list[desc_list_index].tag)
    {
        CopyDeliveryDescriptor(f_network_search_param.tag_to_scan, desc_list_index);
    }
     /*For Terrestrial 2 scanning Engine should always send auto PLP ID to the CORE
     irrespective of what is stored in NVRAM*/
    else if(f_network_del_desc_list[desc_list_index].tag == T2_TERRESTRIAL_DELIVERY_TAG)
    {
        f_network_del_desc_list[desc_list_index].network.t2_terrestrial.plp_id = DVBT2_PLP_ID_UNKNOWN;
    }
}

static STATUS TerSetNetworkSearchConfigToCore(void)
{
    NETWORK_SEARCH_CONFIG config = {0};
    USHORT bat_nit_id = 0;
    STATUS status = OK;

    EPGE_DBG(("TerSetNetworkSearchConfigToCore"));

    config.tag = STEP_SCAN_TYPE_TAG;
    switch(f_network_search_param.tag_to_scan)
    {
        case TERRESTRIAL_DELIVERY_TAG:
            config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T;
            break;
        case T2_TERRESTRIAL_DELIVERY_TAG:
            config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T2;
            break;
        default:
            break;
    }
    status = APISetNetworkSearchConfiguration(&config);

    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));

    if (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_HOME)
    {
        bat_nit_id = CLIENT_GetPrimaryBroadcasterNetworkId();
        status = SetTableConfigToCore (NIT, bat_nit_id, INVALID_LINKAGE_TYPE);
        memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));

        config.tag = STEP_SCAN_TABLES_TAG;
        config.type.step_scan_tables = (STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT);
        status |= APISetNetworkSearchConfiguration(&config);
    }
    else if (f_network_search_param.search_type == NETWORK_SEARCH_TYPE_OTHER)
    {
        config.tag = STEP_SCAN_TABLES_TAG;
        config.type.step_scan_tables = STEP_SCAN_SELECT_TABLE_SDTA;
        status = APISetNetworkSearchConfiguration(&config);
    }

    EPGE_DBG(("TerSetNetworkSearchConfigToCore status[%d]",status));
    return status;
}

static UBYTE GetTagToScanFromScanMode(void)
{
    TERRESTRIAL_SCAN_PREFERENCE ter_network_preference = f_network_search_param.ter_network_preference;
    UBYTE tag_to_scan = TERRESTRIAL_DELIVERY_TAG;

    if(f_network_search_param.is_primary == TRUE)
    {
        tag_to_scan = ( (ter_network_preference == DVB_T2_T) || (ter_network_preference == DVB_T2) ) ?
            (T2_TERRESTRIAL_DELIVERY_TAG) : (TERRESTRIAL_DELIVERY_TAG);
    }
    else
    {
        tag_to_scan = (ter_network_preference == DVB_T2_T) ?
            (TERRESTRIAL_DELIVERY_TAG) : (T2_TERRESTRIAL_DELIVERY_TAG);
    }
    EPGE_DBG(("GetTagToScanFromScanMode returns tag = %d", tag_to_scan));
    return tag_to_scan;
}

static STATUS ProcessTerrestrialSearchStop(_out_ SCAN_RESULT *result)
{
    STATUS            status           = ERROR;
    USHORT            ts_index         = 0;
    USHORT            ts_stored_index  = 0;
    TRANSPORT_STREAM  transport_stream = {{0}};
    ULONG             front_end_type   = INVALID_FRONTEND;
    BOOLEAN           is_tag_changed   = FALSE;

    EPGE_DBG(("ProcessTerrestrialSearchStop"));
    if (f_ter_home_ts_found == TRUE)
    {
        EPGE_DBG(("ProcessTerrestrialSearchStop: Home Network Found so processing stop, scan_type = %d",
            f_network_search_param.scan_type));
        ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);

        switch (f_network_search_param.scan_type)
        {
            case NETWORK_SEARCH_SCAN_TYPE_SINGLE:
                /* For non editable entry points Manual scan is performed */
                if((f_network_search_param.home_network_index < EPGE_NV_MAX_ENTRY_POINTS) &&
                    (CLIENT_AutoUpdateDefaultEntryPointIndex() == TRUE))
                {
                    ENGAPIStorageSetStartupEntryPointIndex(f_network_search_param.home_network_index,
                        front_end_type);
                }
                status = GetIndexOfDeliveryDescriptor(&(f_network_search_result.delivery_desc), front_end_type,
                    &ts_stored_index, &is_tag_changed);
                if((status != OK) || (ts_stored_index != f_network_search_param.home_network_index) ||
                    (is_tag_changed == TRUE))
                {
                    status = STORAGE_SetDeliveryDescriptor(f_network_search_param.home_network_index,
                        &(f_network_search_result.delivery_desc));
                }
                break;

            case NETWORK_SEARCH_SCAN_TYPE_AUTO:
                if((CLIENT_AutoUpdateDefaultEntryPointIndex() == TRUE) &&
                    (OK == GetIndexOfDeliveryDescriptor(&(f_network_search_result.delivery_desc), front_end_type,
                        &ts_stored_index, NULL)))
                {
                    ENGAPIStorageGetStartupEntryPointIndex(&ts_index, front_end_type);
                    if (ts_index != ts_stored_index)
                    {
                        ENGAPIStorageSetStartupEntryPointIndex(ts_stored_index, front_end_type);
                    }
                    /*Store the delivery descriptor*/
                    status = STORAGE_SetDeliveryDescriptor(ts_stored_index, &(f_network_search_result.delivery_desc));

                }
                break;

            default:
                break;
        }
        if( (CLIENT_IsAutoScanOnStartupEnabled() == TRUE) &&
            (f_network_search_param.on_reboot == TRUE) )
        {
            memcpy(&(transport_stream.ts_delivery_descriptor), &(f_network_search_result.delivery_desc), sizeof(DELIVERY_DESC));
            ENGAPITransportStreamTuneToTransportStream(TUNER_0, &transport_stream);
        }
    }
    else
    {
        /* Secondary scan is to be performed for a terrestrial network only if:
        1. terrestrial network preference says secondary scan reqd AND
        2. home TS is not yet found AND
        3. current scan is a primary terrestrial scan
        4. User has not stopped the priamry scan
        */
        if((f_network_search_param.is_primary == TRUE) && (f_search_state != NETWORK_SEARCH_STATE_NONE) &&
            ((f_network_search_param.ter_network_preference == DVB_T_T2) ||
            (f_network_search_param.ter_network_preference == DVB_T2_T)))
        {
            EPGE_DBG(("ProcessTerrestrialSearchStop: Home Network not found so starting secondary scan"));
            f_network_search_param.is_primary = FALSE;

            status = NetworkSearch_StartSearch(&f_network_search_param, &f_network_search_param.network_info,
                f_network_search_param.start_index, FALSE, f_network_search_param.on_reboot);

            if(status == OK)
            {
                result->notify_app = FALSE;
            }
        }
    }
    EPGE_DBG(("ProcessTerrestrialSearchStop returns, status = %d", status));
    return status;
}

static STATUS CopyDeliveryDescriptor(_in_ UBYTE tag_to_scan, _in_ USHORT desc_list_index)
{
    DELIVERY_DESC delivery_desc = f_network_del_desc_list[desc_list_index];

    if(tag_to_scan == T2_TERRESTRIAL_DELIVERY_TAG)
    {
        f_network_del_desc_list[desc_list_index].tag = T2_TERRESTRIAL_DELIVERY_TAG;

        f_network_del_desc_list[desc_list_index].network.t2_terrestrial.frequency =
            delivery_desc.network.terrestrial.frequency;

        f_network_del_desc_list[desc_list_index].network.t2_terrestrial.bandwidth =
            delivery_desc.network.terrestrial.bandwidth;

        f_network_del_desc_list[desc_list_index].network.t2_terrestrial.plp_id                    = DVBT2_PLP_ID_UNKNOWN;

        f_network_del_desc_list[desc_list_index].network.t2_terrestrial.siso_miso               = DVB_IO_AUTO;

        f_network_del_desc_list[desc_list_index].network.t2_terrestrial.guard_interval        = DVB_GUARD_AUTO;

        f_network_del_desc_list[desc_list_index].network.t2_terrestrial.transmission_mode = DVB_TRANSMISSION_MODE_AUTO;

        f_network_del_desc_list[desc_list_index].network.t2_terrestrial.other_frequency_flag =
            delivery_desc.network.terrestrial.other_frequency_flag;
    }
    else
    {
        f_network_del_desc_list[desc_list_index].tag = TERRESTRIAL_DELIVERY_TAG;

        f_network_del_desc_list[desc_list_index].network.terrestrial.frequency =
            delivery_desc.network.t2_terrestrial.frequency;

        f_network_del_desc_list[desc_list_index].network.terrestrial.bandwidth =
            delivery_desc.network.t2_terrestrial.bandwidth;

        f_network_del_desc_list[desc_list_index].network.terrestrial.hierarchy_info        = DVB_HIERARCHY_AUTO;

        f_network_del_desc_list[desc_list_index].network.terrestrial.constellation           = DVB_CONST_AUTO;

        f_network_del_desc_list[desc_list_index].network.terrestrial.guard_interval        = DVB_GUARD_AUTO;

        f_network_del_desc_list[desc_list_index].network.terrestrial.transmission_mode = DVB_TRANSMISSION_MODE_AUTO;

        f_network_del_desc_list[desc_list_index].network.terrestrial.code_rate_lo          = DVB_FEC_INNER_AUTO;

        f_network_del_desc_list[desc_list_index].network.terrestrial.code_rate_hi          = DVB_FEC_INNER_AUTO;

        f_network_del_desc_list[desc_list_index].network.terrestrial.other_frequency_flag =
            delivery_desc.network.t2_terrestrial.other_frequency_flag;
    }
    return OK;

}

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
static STATUS SetSearchConfigurationForATSC(void)
{
    STATUS status                   = ERROR;
    NETWORK_SEARCH_CONFIG config    = {0};

    config.tag = STEP_SCAN_TABLES_TAG;
    config.type.step_scan_tables = STEP_SCAN_SELECT_TABLE_TVCT;
    status = APISetNetworkSearchConfiguration(&config);

    return status;
}
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */
#endif /* FEATURE_TERRESTRIAL_SUPPORT */


#ifdef FEATURE_SARFT_SUPPORT
static STATUS ProcessNewNITFound(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    STATUS status = ERROR;
    PL_NEW_NIT_SUB_TABLE *pl = (PL_NEW_NIT_SUB_TABLE *)payload;

    if (!pl)
    {
        EPGE_DBG(("ProcessNewNITFound [status = %d]", status));
        return status;
    }

    f_search_state = NETWORK_SEARCH_STATE_NIT_ACQUIRED;
    f_network_search_result.original_network_id = pl->network_id;

    result->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    result->locator.loc.srv_ref.original_network_id = pl->network_id;
    result->locator.loc.srv_ref.transport_stream_id = 0;
    result->locator.loc.srv_ref.service_id = 0;

    EPGE_DBG(("ProcessNewNITFound[ Network ID:%d]",pl->network_id));
    if (f_network_search_param.search_source == NETWORK_SEARCH_SOURCE_APP)
    {
        f_network_search_context.scan_state = NETWORK_SEARCH_SCAN_STATE_DISCOVERY;
        result->notify_app = FALSE;
        f_network_search_context.nit_acquired = TRUE;
        if(f_network_search_context.bat_acquired & BAT_FINISHED)
        {
            APIAbortNetworkSearch();
            DisableEventProcessing();
        }
    }
    else if (f_network_search_context.scan_state == NETWORK_SEARCH_SCAN_STATE_NONE)
    {
        f_search_state = NETWORK_SEARCH_STATE_NONE;
        DisableEventProcessing();
        NotifyToApp(&result->locator, NETWORK_SEARCH_STATE_CHANNEL_SCAN_FINISH);
    }

    status = OK;

    EPGE_DBG(("ProcessNewNITFound [status = %d]", status));
    return status;
}

static STATUS ProcessNewBATFound(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    STATUS status = OK;

    result->notify_app = FALSE;
    f_search_state = NETWORK_SEARCH_STATE_BAT_ACQUIRED;
    f_network_search_context.bat_acquired |= BAT_ACQUIRED;

    EPGE_DBG(("ProcessNewBATFound [status = %d]", status));
    return status;
}

static STATUS ProcessNetworkSearchBATFinished(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    STATUS status = OK;

    f_search_state = NETWORK_SEARCH_STATE_BAT_FINISHED;
    result->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    result->notify_app = FALSE;
    f_network_search_context.bat_acquired |= BAT_FINISHED;

    if(f_network_search_context.nit_acquired == TRUE)
    {
        APIAbortNetworkSearch();
        DisableEventProcessing();
    }
    EPGE_DBG(("ProcessNetworkSearchBATFinished [status = %d]", status));
    return status;
}

static STATUS ProcessNewSDTFound(_in_ void *payload, _out_ SCAN_RESULT *result)
{
    STATUS status = OK;
    PL_NEW_SDT_SUB_TABLE *pl = (PL_NEW_SDT_SUB_TABLE *)payload;

    f_search_state = NETWORK_SEARCH_STATE_CHANNEL_SCAN_SUCCESS;
    f_network_search_result.original_network_id = pl->original_network_id;
    f_network_search_result.transport_stream_id = pl->transport_stream_id;

    result->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    result->locator.loc.srv_ref.original_network_id = pl->original_network_id;
    result->locator.loc.srv_ref.transport_stream_id = pl->transport_stream_id;

    EPGE_DBG(("ProcessNewSDTFound[ Original Network ID:%d, Transport Stream ID:%d ]",
        pl->original_network_id, pl->transport_stream_id));

    result->notify_app = FALSE;
    if(f_network_search_context.scan_state == NETWORK_SEARCH_SCAN_STATE_SCAN)
    {
        f_search_state = NETWORK_SEARCH_STATE_CHANNEL_SCAN_SUCCESS;
        result->notify_app = TRUE;
    }

    EPGE_DBG(("ProcessNewSDTFound [status = %d]", status));
    return status;
}

static STATUS ScanSDT(void)
{
    STATUS                  status              = ERROR;
    NETWORK_INFO            network_info        = {0};
    NETWORK_SEARCH_PARAM    search_param        = {0};
    USHORT                  ts_source_idx       = 0;
    USHORT                  dd_index            = 0;
    ULONG                   delivery_desc_count = 0;
    UBYTE                   delivery_desc_no    = 0;
    UBYTE                   idx                 = 0;

    EPGE_DBG(("ScanSDT network_id=%d", f_network_search_result.original_network_id));

    status = APIGetNumberOfDeliveryDescriptors
        (f_network_search_result.original_network_id, CABLE_DELIVERY_TAG, &delivery_desc_count);

    EPGE_DBG(("ScanSDT: delivery_desc_count=%d status=%d",delivery_desc_count,status));
    if((status == OK) && (delivery_desc_count > 0))
    {
        search_param.delivery_descriptor_list = (DELIVERY_DESC *) APIMalloc(sizeof(DELIVERY_DESC) * delivery_desc_count);
        if(search_param.delivery_descriptor_list == NULL)
        {
            EPGE_DBG(("ScanSDT: Unable to allocat Memory error... status = %d", status));
            status = ERROR;
        }
        else
        {
            EPGE_DBG(("ScanSDT: Address of delivery_descriptor_list=%lu",
                search_param.delivery_descriptor_list));
            for (idx = 0; idx < delivery_desc_count; idx++)
            {
                search_param.delivery_descriptor_list[idx].tag = CABLE_DELIVERY_TAG;
            }
            delivery_desc_no = (UBYTE)delivery_desc_count;
            status = APIGetDeliveryDescriptors(f_network_search_result.original_network_id, search_param.delivery_descriptor_list,&delivery_desc_no);
            if(status == OK)
            {

                for (dd_index = 0; dd_index < delivery_desc_no; dd_index++)
                {
                    EPGE_DBG(("ScanSDT: frequency=%d symbol_rate=%d modulation=%d FEC_inner=%d FEC_outer=%d",
                        search_param.delivery_descriptor_list[dd_index].network.cable.frequency,
                        search_param.delivery_descriptor_list[dd_index].network.cable.symbol_rate,
                        search_param.delivery_descriptor_list[dd_index].network.cable.modulation,
                        search_param.delivery_descriptor_list[dd_index].network.cable.FEC_inner,
                        search_param.delivery_descriptor_list[dd_index].network.cable.FEC_outer));
                }

                search_param.delivery_desc_num = delivery_desc_no;

                search_param.ts_sources[ts_source_idx] = TS_SOURCE_APPLICATION;
                ts_source_idx++;

                /*Fill the reamaining unused TS sources in the array as invalid*/
                while (ts_source_idx < TS_SOURCE_MAX)
                {
                    search_param.ts_sources[ts_source_idx] = TS_SOURCE_INVALID;
                    ts_source_idx++;
                }
                EPGE_DBG(("ScanSDT: delivery_desc_num=%d ts_sources=%d",
                    search_param.delivery_desc_num,
                    search_param.ts_sources[0]));
            }

            search_param.network_info_type = NETWORK_TYPE_CABLE;
            network_info.network_info_type = search_param.network_info_type;
            search_param.search_type = NETWORK_SEARCH_TYPE_OTHER;
            search_param.scan_mode = NETWORK_SEARCH_SCAN_MODE_ALL;
            search_param.search_source = NETWORK_SEARCH_SOURCE_NIT;
            search_param.start_ts_index = 0;
            search_param.scan_type = NETWORK_SEARCH_SCAN_TYPE_AUTO;
            search_param.stop_scan_on_ts_found = TRUE;
            EPGE_DBG(("ScanSDT: network_info_type=%d search_type=%d scan_mode=%d search_source=%d \
                start_ts_index=%d scan_type=%d", network_info.network_info_type, search_param.search_type,
                search_param.scan_mode, search_param.search_source, search_param.start_ts_index, search_param.scan_type));
            f_network_search_context.scan_state = NETWORK_SEARCH_SCAN_STATE_SCAN;

            ENGAPINetworkSearchStartSearch( &search_param, &network_info, search_param.start_ts_index, FALSE);

            if(search_param.delivery_descriptor_list)
            {
                APIFree(search_param.delivery_descriptor_list);
                search_param.delivery_descriptor_list = NULL;
            }
        }
    }
    EPGE_DBG(("ScanSDT: status[%d]", status ));

    return status;
}

static void ProcessSarftSearchStop(_out_ SCAN_RESULT *result)
{
    TRANSPORT_STREAM            transport_stream        = {{0}};

    EPGE_DBG(("ProcessSarftSearchStop: Search Stopped f_search_state[%d]",f_search_state));

    if (f_search_state != NETWORK_SEARCH_STATE_NONE)
    {
        result->notify_app = FALSE;
        f_search_state = NETWORK_SEARCH_STATE_STOP;

        if (f_network_search_context.scan_state == NETWORK_SEARCH_SCAN_STATE_SCAN)
        {
            f_network_search_context.scan_state = NETWORK_SEARCH_SCAN_STATE_NONE;
            /* APIManualTune after Scan is completed */
            EPGE_DBG(("ProcessSearchStop: Tag [%d] Freq [%d] Sym [%d] Mod [%d] FEC_in_out [%d: %d]",
                f_network_search_delivery_desc.tag, f_network_search_delivery_desc.network.cable.frequency,
                f_network_search_delivery_desc.network.cable.symbol_rate,
                f_network_search_delivery_desc.network.cable.modulation,
                f_network_search_delivery_desc.network.cable.FEC_inner,
                f_network_search_delivery_desc.network.cable.FEC_outer));
            memcpy(&(transport_stream.ts_delivery_descriptor),
                                &(f_network_search_delivery_desc), sizeof(DELIVERY_DESC));

            ENGAPITransportStreamTuneToTransportStream(TUNER_0, &transport_stream);

            //NotifyToApp(&result->locator, NETWORK_SEARCH_STATE_CHANNEL_SCAN_FINISH);
        }
        else
        {
            if (f_network_search_context.ts_found == FALSE)
            {
                EPGE_DBG(("ProcessSearchStop:NETWORK_SEARCH_STATE_TS_NOT_FOUND"));
                NotifyToApp(&result->locator, NETWORK_SEARCH_STATE_TS_NOT_FOUND);
            }
            else
            {
                if (f_network_search_context.nit_acquired == FALSE)
                {
                    NotifyToApp(&result->locator, NETWORK_SEARCH_STATE_NIT_NOT_ACQUIRED);
                }
                else if (!(f_network_search_context.bat_acquired & BAT_ACQUIRED))
                {
                    NotifyToApp(&result->locator, NETWORK_SEARCH_STATE_BAT_NOT_ACQUIRED);
                }
                else //if((f_network_search_context.bat_acquired & BAT_FINISHED))
                {
                    /*Set For SDT Search*/
                    NotifyToApp(&result->locator, NETWORK_SEARCH_STATE_NIT_ACQUIRED);
                    ScanSDT();
                }
            }
        }
    }
    else
    {
        EPGE_DBG(("ProcessSarftSearchStop: User Stopped"));
        f_network_search_context.scan_state = NETWORK_SEARCH_SCAN_STATE_NONE;
    }

    f_network_search_context.bat_acquired = BAT_ACQUIRED_NONE;
    f_network_search_context.nit_acquired = FALSE;
    f_network_search_context.ts_found = FALSE;
}
#endif /* End #ifdef FEATURE_SARFT_SUPPORT */

STATUS  NetworkSearch_ProcessDCSSSearchStop()
{
     STATUS   status      = ERROR;
#ifdef FEATURE_DCSS_REPROGRAMMING

    TRANSPORT_STREAM            transport_stream        = {{0}};
    TRANSPORT_STREAM    home_trns_stream    = {{0}};
    USHORT               ts_index   = 0;
    ULONG front_end_type = INVALID_FRONTEND;
    errno_t err_status = EINVAL;

    EPGE_DBG(("NetworkSearch_ProcessDCSSSearchStop: Search Stopped"));

    status = ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
    if (status != ERROR)
     {
          status =  ENGAPIStorageGetStartupEntryPointIndex(&ts_index, front_end_type);
          if (status != ERROR)
           {
                status =  ENGAPIStorageGetTransportStream (ts_index,
                (TRANSPORT_STREAM*) &home_trns_stream, front_end_type);
                if (status != ERROR)
                 {
                     EPGE_DBG(("NetworkSearch_ProcessDCSSSearchStop: Freq [%d] Sym [%d] Mod [%d] FEC_in_out [%d: %d]",\
                                home_trns_stream.ts_delivery_descriptor.network.satellite.frequency,\
                                home_trns_stream.ts_delivery_descriptor.network.satellite.symbol_rate,\
                                home_trns_stream.ts_delivery_descriptor.network.satellite.modulation,\
                                home_trns_stream.ts_delivery_descriptor.network.satellite.FEC_inner));

#ifdef SAFEC_LIB_SUPPORT
                     err_status = memcpy_s(&(transport_stream),sizeof(TRANSPORT_STREAM),\
                                &(home_trns_stream), sizeof(TRANSPORT_STREAM));
#else /* ! SAFEC_LIB_SUPPORT */
                    memcpy(&(transport_stream),\
                             &(home_trns_stream), sizeof(TRANSPORT_STREAM));
                    err_status = EOK;
#endif /* SAFEC_LIB_SUPPORT */
                     if( err_status == EOK)
                     {
                         /* APIManualTune after Scan is completed */
                         status = ENGAPITransportStreamTuneToTransportStream(TUNER_0, &transport_stream);
                         if (status != ERROR)
                         {
                             EPGE_DBG(("NetworkSearch_ProcessDCSSSearchStop: Tune Success\n"));
                         }
                         else
                         {
                             EPGE_ERROR_DBG(("ERROR: NetworkSearch_ProcessDCSSSearchStop: Tune Failed"));
                         }
                     }
                     else
                     {
                         EPGE_ERROR_DBG(("ERROR:NetworkSearch_ProcessDCSSSearchStop  memcpy_s: Failed"));
                     }
                 }
                 else
                 {
                     EPGE_ERROR_DBG(("ERROR: NetworkSearch_ProcessDCSSSearchStop ENGAPIStorageGetTransportStream: Failed"));
                 }
            }
            else
            {
               EPGE_ERROR_DBG(("ERROR: NetworkSearch_ProcessDCSSSearchStop : ENGAPIStorageGetStartupEntryPointIndex: Failed"));
            }
      }
      else
      {
         EPGE_ERROR_DBG(("ERROR: NetworkSearch_ProcessDCSSSearchStop : ENGAPITransportStreamGetPrimaryFrontEndType: Failed"));
      }
#endif /* End #ifdef #ifdef FEATURE_DCSS_REPROGRAMMING */
return status;
}

static STATUS RegisterMemoryForScanning(void)
{
    STATUS                      status = ERROR;
    NETWORK_SEARCH_CONFIG       config = {0};
    SERV_LIST_BUFFER_INFO       serv_list_buff_info = {0};
    USHORT                      ch_info_size = 0;

#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
        ch_info_size = sizeof(CHANNEL_INFO);
#else
        ch_info_size = sizeof(CHANNEL_INFO_EX);
#endif

    if (f_serv_list_buff == NULL)
    {
        f_serv_list_buff = APIMalloc(ch_info_size * MAX_NUMBER_OF_SERVICES_PER_TS);
    }

    if (f_serv_list_buff != NULL)
    {
        memset(f_serv_list_buff , 0, (ch_info_size * MAX_NUMBER_OF_SERVICES_PER_TS));
        serv_list_buff_info.buff_ptr = f_serv_list_buff;
        serv_list_buff_info.buff_size = ch_info_size * MAX_NUMBER_OF_SERVICES_PER_TS;

        config.tag = STEP_SCAN_SERV_LIST_BUFF_TAG;
        config.type.serv_list_buff_info = &serv_list_buff_info;

        status = APISetNetworkSearchConfiguration(&config);
    }

    if (status != OK)
        ReleaseServiceListBuffer();

    return status;
}

static void ReleaseServiceListBuffer()
{
    SERV_LIST_BUFFER_INFO       serv_list_buff_info = {0};
    NETWORK_SEARCH_CONFIG       config = {0};

    if (f_serv_list_buff != NULL)
    {
        config.tag = STEP_SCAN_SERV_LIST_BUFF_TAG;
        config.type.serv_list_buff_info = &serv_list_buff_info;

        APISetNetworkSearchConfiguration(&config);
        APIFree(f_serv_list_buff);
        f_serv_list_buff = NULL;
    }
}

/* set invalid. On next iteration Mapping is done. */
static void MoveNextSatIdx(void)
{
    f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_diseq = (UBYTE)INVALID_INDEX;
    f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_lnb = (UBYTE)INVALID_INDEX;
}

/* API to check, Is all LNB config are same */
static BOOLEAN IsSameLnbConfig(void)
{
    LNB_CONFIG_EX cur_lnb_config    = {0};
    LNB_CONFIG_EX prev_lnb_config   = {0};
    UBYTE count = 0;

    if (OK == CLIENT_GetClientLnbConfigByIndex(count, &prev_lnb_config))
    {
        for (count = 1; count < EPGE_NV_MAX_NETWORK_INFO; count++)
        {
            if (OK == CLIENT_GetClientLnbConfigByIndex(count, &cur_lnb_config))
            {
                if ((prev_lnb_config.lo1 != cur_lnb_config.lo1) ||
                    (prev_lnb_config.lo2 != cur_lnb_config.lo2) ||
                    (prev_lnb_config.sw_point != cur_lnb_config.sw_point) ||
                    (prev_lnb_config.invert != cur_lnb_config.invert) ||
                    (prev_lnb_config.polarisation_mode != cur_lnb_config.polarisation_mode))
                {
                    return FALSE;
                }
            }
        }
    }

    EPGE_DBG(("IsSameLnbConfig TRUE"));
    return TRUE;
}

/* Get next unused valuable idx */
static STATUS GetNextLnbIdx(_in_ NETWORK_MAPPING_INFO *nw_mapping, _in_out_ UBYTE *lnb_idx)
{
    STATUS status               = OK;
    UBYTE count                 = 0;
    UBYTE lnb                   = *lnb_idx;

    lnb = (lnb < (nw_mapping->network.sat_nw_info.no_of_lnb - 1)) ? lnb + 1 : 0;

    while (count < nw_mapping->network.sat_nw_info.no_of_lnb)
    {
        /* Is already used */
        if ((0 != f_multi_nw_search.network_info[count].network.satellite_network_info.network_config.network_id) &&
            (lnb == f_multi_nw_search.network_info[count].network.satellite_network_info.info_index))
        {
            lnb = (lnb < (nw_mapping->network.sat_nw_info.no_of_lnb - 1)) ? lnb + 1 : 0;
            count = 0;  /* Loop again */

            /* break; avoid Wraparound/Infinite loop */
            if (0 == lnb)
            {
                status = ERROR;
                break;
            }
        }
        else
        {
            count++;
        }
    }

    if ((OK == status) && (lnb != *lnb_idx))
    {
        *lnb_idx = lnb;
    }
    else
    {
        status = ERROR; /* Avoid providing same data */
    }

    EPGE_DBG(("GetNextLnbIdx status[%d] lnb[%d] lnb_idx[%d]", status, lnb, *lnb_idx));
    return status;
}

/* Get next unused valuable idx */
static STATUS GetNextDiseqIdx(_in_ NETWORK_MAPPING_INFO *nw_mapping, _in_out_ UBYTE *diseq_idx)
{
    STATUS status               = OK;
    UBYTE count                 = 0;
    UBYTE diseq                 = *diseq_idx;

    diseq = (diseq < (nw_mapping->network.sat_nw_info.no_of_diseq - 1)) ? diseq + 1 : 0;

    while (count < nw_mapping->network.sat_nw_info.no_of_diseq)
    {
        /* Is already used */
        if ((0 != f_multi_nw_search.network_info[count].network.satellite_network_info.network_config.network_id) &&
            (diseq == f_multi_nw_search.network_info[count].network.satellite_network_info.diseqc_mode))
        {
            diseq = (diseq < (nw_mapping->network.sat_nw_info.no_of_diseq - 1)) ? diseq + 1 : 0;
            count = 0;  /* Loop again */

            /* break; avoid Wraparound/Infinite loop */
            if (diseq == 0)
            {
                status = ERROR;
                break;
            }
        }
        else
        {
            count++;
        }
    }

    if ((OK == status) && (diseq != *diseq_idx))
    {
        *diseq_idx = diseq;
    }
    else
    {
        status = ERROR; /* Avoid providing same data */
    }

    EPGE_DBG(("GetNextDiseqIdx status[%d] diseq[%d] diseq_idx[%d]",status, diseq, *diseq_idx));
    return status;
}

static STATUS SetDefaultSearchParams(_in_ NETWORK_SEARCH_PARAM *search_param)
{
    STATUS status              = ERROR;
    USHORT ts_source_idx       = 0;

    if (NULL != search_param)
    {
        search_param->ts_sources[ts_source_idx] = TS_SOURCE_APPLICATION;
        ts_source_idx++;

        /*Fill the reamaining unused TS sources in the array as invalid*/
        while (ts_source_idx < TS_SOURCE_MAX)
        {
            search_param->ts_sources[ts_source_idx] = TS_SOURCE_INVALID;
            ts_source_idx++;
        }

        search_param->search_type = NETWORK_SEARCH_TYPE_OTHER;
        search_param->scan_mode = NETWORK_SEARCH_SCAN_MODE_ALL;
        search_param->search_source = NETWORK_SEARCH_SOURCE_APP;
        search_param->scan_type = NETWORK_SEARCH_SCAN_TYPE_AUTO;
        search_param->start_ts_index = 0;
        search_param->delivery_desc_num  = 0;
        search_param->is_primary = TRUE;
        status = OK;
    }
    return status;
}

static STATUS UpdateNewSignalDetectedInfo(void)
{
    STATUS status               = OK;
    UBYTE count                 = 0;
    NETWORK_INFO network_info   = {0};

    if (NETWORK_TYPE_SATELLITE == f_multi_nw_search.nw_mapping.network_info_type)
    {
        /* Get free slot */
        for (count = 0; count < EPGE_NV_MAX_NETWORK_INFO; count++)
        {
            /* Is already used */
            if (0 == f_multi_nw_search.network_info[count].network.satellite_network_info.network_config.network_id)
            {
                /* Fetch NW info */
                status = ENGAPIOnSimGetClientNetworkConfigByIndex(f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_sat,
                                                                &network_info.network.satellite_network_info.network_config);
                status |= CLIENT_GetClientLnbConfigByIndex(f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_lnb,
                                                                &network_info.network.satellite_network_info.lnb_config);
                status |= CLIENT_GetClientDiseqCModeByIndex(f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_diseq,
                                                                &network_info.network.satellite_network_info.diseqc_mode);
                if (OK == status)
                {
                    network_info.network.satellite_network_info.num_of_ts = network_info.network.satellite_network_info.network_config.num_network_ts;
                    network_info.network.satellite_network_info.info_index = f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_lnb;
#ifdef SAFEC_LIB_SUPPORT
                    memcpy_s(&(f_multi_nw_search.network_info[count]), sizeof(NETWORK_INFO), &network_info, sizeof(NETWORK_INFO));
#else /* ! SAFEC_LIB_SUPPORT */
                    memcpy(&(f_multi_nw_search.network_info[count]), &network_info, sizeof(NETWORK_INFO));
#endif /* SAFEC_LIB_SUPPORT */
                }
                else
                {
#ifdef SAFEC_LIB_SUPPORT
                    memset_s(&(f_multi_nw_search.network_info[count]), sizeof(NETWORK_INFO), 0, sizeof(NETWORK_INFO));
#else /* ! SAFEC_LIB_SUPPORT */
                    memset(&(f_multi_nw_search.network_info[count]), 0, sizeof(NETWORK_INFO));
#endif /* SAFEC_LIB_SUPPORT */
                }
                PrintNetworkInformation(&(f_multi_nw_search.network_info[count]), NULL, 1);
                break;
            }
        }
    }
    return status;
}

/* Map Per SAT -> Per LNB -> Per Diseq */
static STATUS ProcessNextSatelliteMapping(_out_ SCAN_RESULT *result)
{
    STATUS                  status              = ERROR;
    NETWORK_SEARCH_PARAM    search_param        = {0};
    NETWORK_INFO            network_info        = {0};
    NETWORK_MAPPING_INFO    nw_mapping          = {0};
    UBYTE                   is_mapping_req      = FALSE;

    do
    {
        if (OK != CLIENT_GetNetworkMappingInfo(&nw_mapping))
        {
            break;  /* Nothing configured */
        }

        /* First time */
        if (FALSE == f_multi_nw_search.is_satellite_mapping)
        {
#ifdef SAFEC_LIB_SUPPORT
            memset_s(&f_multi_nw_search, sizeof(MULTI_NW_SEARCH_INFO), 0, sizeof(MULTI_NW_SEARCH_INFO));
#else /* ! SAFEC_LIB_SUPPORT */
            memset(&f_multi_nw_search, 0, sizeof(MULTI_NW_SEARCH_INFO));
#endif /* SAFEC_LIB_SUPPORT */
            f_multi_nw_search.is_in_progress = TRUE;
            f_multi_nw_search.is_satellite_mapping = TRUE;
            is_mapping_req = TRUE;
            break;
        }

        if ((f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_diseq < (nw_mapping.network.sat_nw_info.no_of_diseq - 1)) &&
            (OK == GetNextDiseqIdx(&nw_mapping, &f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_diseq)))
        {
            is_mapping_req = TRUE;
        }
        else if ((FALSE == IsSameLnbConfig()) &&
                 (f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_lnb < (nw_mapping.network.sat_nw_info.no_of_lnb - 1)) &&
                 (OK == GetNextLnbIdx(&nw_mapping, &f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_lnb)))
        {
            f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_diseq = (UBYTE)INVALID_INDEX;
            status = GetNextDiseqIdx(&nw_mapping, &f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_diseq);
            if (OK == status)
            {
                is_mapping_req = TRUE;
            }
        }
        else if (f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_sat < (nw_mapping.network.sat_nw_info.no_of_sat - 1))
        {
            MoveNextSatIdx();
            f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_sat++;
            status = GetNextDiseqIdx(&nw_mapping, &f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_diseq);
            status |= GetNextLnbIdx(&nw_mapping, &f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_lnb);
            if (OK == status)
            {
                is_mapping_req = TRUE;
            }
        }
    } while(FALSE);

    if ((TRUE == is_mapping_req) && (FALSE == f_multi_nw_search.is_aborted_by_epg))
    {
        /* Fetch NW info */
        status = ENGAPIOnSimGetClientNetworkConfigByIndex(f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_sat,
                                                        &network_info.network.satellite_network_info.network_config);
        status |= CLIENT_GetClientLnbConfigByIndex(f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_lnb,
                                                        &network_info.network.satellite_network_info.lnb_config);
        status |= CLIENT_GetClientDiseqCModeByIndex(f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_diseq,
                                                        &network_info.network.satellite_network_info.diseqc_mode);

        if (OK == status)
        {
            network_info.network.satellite_network_info.num_of_ts = network_info.network.satellite_network_info.network_config.num_network_ts;
            network_info.network.satellite_network_info.info_index = f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_lnb;

            /* mandate to set LNB core at index 0 to avoid duplicate */
            status = STORAGE_API_SetLNBConfigEx( 0,
                        &network_info.network.satellite_network_info.lnb_config,
                        network_info.network.satellite_network_info.network_config.transport_stream.ts_delivery_descriptor.network.satellite.orbital_position,
                        network_info.network.satellite_network_info.network_config.transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag,
                        network_info.network.satellite_network_info.diseqc_mode, 0);

            if ((OK == status) && (OK == SetDefaultSearchParams(&search_param)))
            {
                if (NULL != result)
                {
                    result->notify_app = FALSE;
                }
                f_search_state = NETWORK_SEARCH_STATE_STOP;
                search_param.delivery_desc_num = nw_mapping.network.sat_nw_info.no_of_tp;
                status = NetworkSearch_StartSearch(&search_param, &network_info, 0, FALSE, FALSE);
            }
        }
        EPGE_DBG(("ProcessNextSatelliteMapping status[%d] sat[%d] tp[%d] lnb[%d] diseq[%d]", status,
            f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_sat,
            f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_tp,
            f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_lnb,
            f_multi_nw_search.nw_mapping.network.sat_nw_info.no_of_diseq));
    }
    else
    {
        EPGE_DBG(("ProcessNextSatelliteMapping Reset and notify APP "));
        f_multi_nw_search.is_in_progress = FALSE;
        f_multi_nw_search.is_satellite_mapping = FALSE;
        if (OK == ENGAPIStorageGetNetworkInfo(0, &network_info))
        {
            ENGAPIStorageSetNetworkInfo(0, &network_info);
        }
    }
    return status;
}

