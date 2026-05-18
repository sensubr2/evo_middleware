/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_batdb.c
 *  \brief BAT database.
 *
 *  BAT database is maintained here.
 *
 *  \author Franklin Suvi J
 *  \see sdbm.h
 *
 *  $$Author: Franklin Suvi J $
 */


/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apievent.h"
#include "apirtc.h"
#include "apigui.h"
#include "ucos.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "locator.h"

#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "sdbm_util.h"
#include "sdbm.h"
#include "sdbm_common.h"
#include "sdbm_init.h"
#include "sdbm_helpers.h"
#include "sdbm_skchdb.h"
#include "sdbm_batdb.h"
#include "sdbm_favdb.h"
#include "sdbm_onsdb.h"
#include "sdbm_config.h"
#include "sdbm_debug.h"
#include "sdbm_core.h"
#include "sdbmadapter.h"
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "setypes.h"
#include "sequery.h"
#endif /*FEATURE_ONEWAY_RECOMMENDATIONS*/

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#ifdef FEATURE_EPG_COLOURING
/*Max length of CA association descriptor*/
#define MAX_CA_ASSC_DESC_LENGTH   256
#endif
/* pseudo channel info */
#define SERV_NULL_PSEUDO (0xffffu)
/* bat info retriew flag */
#define SHORT_BAT_ENTRY (FALSE)
#define LONG_BAT_ENTRY (TRUE)
#define SERV_IN_NEW_BAT (0x08)
/*  defines for service enabled */
#define SERV_EIT_TABLE1_LOADED (0x01)
#define SERV_EIT_TABLE2_LOADED (0x02)
#define NIT_OTHER_NETWORK_ID (0xFFF0)
#define INVALID_ALTERNATE_INDEX (0xffffu)
#define PRIV_DESCRIPTOR (0x00006001)
#define MAX_NUM_EPG_SERVICE_INFO_BYTES (1)
#define INVALID_REF_ID 0xffffu
#define INVALID_INDEX (0xFFFF) /* Used for removing the empty index while sorting based on genre order */
#define MAX_SERVICE_NAME_LEN      (255)
#define CA_DESCRIPTOR_TAG (0xEB)
#define SKIP_CHANNEL_TIMER_DELAY (20000) /* 20 sec */

/*******************************************************************************
 *                            Typedef enumerations                            *
 ******************************************************************************/

typedef enum _SERVICE_PSEUDO_CHANNEL_ITERATOR
{
    SERVICE_PSEUDO_CHANNEL_ITERATOR_PREV = 0,
    SERVICE_PSEUDO_CHANNEL_ITERATOR_CURR = 1,
    SERVICE_PSEUDO_CHANNEL_ITERATOR_NEXT = 2
} SERVICE_PSEUDO_CHANNEL_ITERATOR;

#ifdef FEATURE_HYBRID_SERVICE_LIST
/* Enumerations for bouquet type */
typedef enum _BOUQUET_TYPE
{
    BOUQUET_TYPE_SAT = 1,
    BOUQUET_TYPE_IP = 2
} BOUQUET_TYPE;

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

/* Enumerations for Service access criteria type */
typedef enum _DVB_SERVICE_ACCESS_CRITERIA_TYPE
{
    DVB_SERVICE_ACCESS_CRITERIA_TYPE_ENABLE  = 1,
    DVB_SERVICE_ACCESS_CRITERIA_TYPE_DISABLE = 2
}DVB_SERVICE_ACCESS_CRITERIA_TYPE;

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/
typedef enum _BAT_SERVICE_STATUS
{
    BAT_SERVICE_STATUS_NOT_FOUND = 0,
    BAT_SERVICE_STATUS_FOUND,
    BAT_SERVICE_STATUS_SKIPPED
} BAT_SERVICE_STATUS;

typedef struct _BAT_SERVICE_INFO
{
    SERVICE_CHANNEL_NUM pseudo_ch;
    SERVICE_REF serv_ref;
    SERVICE_TYPE serv_type;
    SERV_INFO serv_info;
    UBYTE serv_status;
    USHORT serv_user_info;
    HYBRID_SERVICE_INFO hybrid_serv_info;
    BAT_SERVICE_STATUS bat_service_status;
    ULONG serv_auth_mask;
} BAT_SERVICE_INFO;

typedef struct _BAT_SERVICE_SHADOW_INFO
{
    BAT_SERVICE_INFO *bat_shadow_address;
    BOOLEAN in_progress;
    USHORT num_services_in_bat;
    USHORT num_sat_services_in_bat;
    USHORT num_ip_services_in_bat;
} BAT_SERVICE_SHADOW_INFO;

/*******************************************************************************
 *                            Global Variables                                 *
 ******************************************************************************/
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
extern SDBM_ServiceCAStatusCLBKFUNC g_sdbm_service_castatus_clbk;
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
extern SDBM_ServiceAsRCValidationCLBKFUNC g_sdbm_service_owr_rc_clbk;
#endif
/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/

#ifdef FEATURE_EPG_COLOURING

static DVB_SERVICE_INFO_EXTN f_serv_info_extn[EPGE_DVBSIM_MAX_NUM_SERVICES];

#endif /* FEATURE_EPG_COLOURING */

/* List of static global variables used for bat processing and shadow buffer */
static USHORT f_sdbm_num_services_in_bat = 0;
static BAT_SERVICE_INFO f_sdbm_bat_service_info[EPGE_DVBSIM_MAX_NUM_SERVICES];
static UNAUTHORIZE_NIT_TABLE_STATUS f_sdbm_nit_authorization_status = {0};
static BOOLEAN f_sdbm_bat_acquired = FALSE;
/* Uset to find BAT update on reboot */
static BOOLEAN f_is_bat_update_received_on_bootup  = FALSE;
/* It holds the shadow memory address of the service info list*/
static BAT_SERVICE_SHADOW_INFO f_bat_service_shadow_info = {NULL, FALSE, 0 , 0, 0};
/* It is used to map between shadow address and base base address */
static BAT_SERVICE_INFO *const f_bat_service_info = f_sdbm_bat_service_info;
static PL_APP_NEW_BAT_SUB_TABLE f_previous_bat_payload = {0};
/* It holds the RAM cached value of network id */
static USHORT f_sdbm_nit_table_network_id = 0;
/* It indicates the current table enquiry status */
static BOOLEAN f_sdbm_bat_commence_flag = FALSE;
static BOOLEAN f_sdbm_nit_commence_flag = FALSE;
static BOOLEAN f_sdbm_sdt_commence_flag = FALSE;

static const SERVICE_REF NULL_SERVICE = {INVALID_REF_ID, INVALID_REF_ID, INVALID_REF_ID};

static const HYBRID_SERVICE_INFO NULL_HYB_SERVICE = {0xff, SERVICE_DEL_SUB_TYPE_UNKNOWN, 0xff,0xffff};

/*Variable hold the info that whether bat service info needs to be flush or not.*/
static BOOLEAN f_is_bat_info_needs_to_flush = FALSE;

#ifdef FEATURE_HYBRID_SERVICE_LIST
/* holds the information of num of sat services */
static USHORT f_sdbm_num_sat_services_in_bat = 0;
/* holds the information of num of ip services */
static USHORT f_sdbm_num_ip_services_in_bat = 0;

#endif /* FEATURE_HYBRID_SERVICE_LIST */

static BOOLEAN f_is_channel_skipped = FALSE;
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
static ULONG f_skip_channel_standby_timer_id = INVALID_TIMER_ID;
static BOOLEAN f_skip_channels_list_ready = FALSE;
static ULONG f_skip_channels_filter_mask = 0;
#endif

#if (defined FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS && defined FEATURE_CHANNEL_SUBSCRIPTION)
    ULONG f_channel_serv_auth_mask = 0;
#endif
/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/

static void PopulateFilteredBATServiceList (SDBM_FILTERED_LIST *filtered_list,
        EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *criteria);
static STATUS getServiceGenreInfo (SERVICE_REF svc_ref,
        DVB_SERVICE_GENRE_INFO *svc_genre_info);
static STATUS GetServiceProviderFromCore (LOCATOR *serv_loc, UBYTE *serv_provider,
        USHORT *length);
static STATUS GetServiceTilteFromCore (LOCATOR *serv_loc, UBYTE *serv_title,
        USHORT *length);
static STATUS ScheduleInfoEnable (BAT_SERVICE_INFO *bat_service, BOOLEAN enable);
static void PopulateFavouriteList(SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array);
static void SortFavouriteServiceList(USHORT fav_size, FAV_SERVICE *fav_service_array);
/*Method compares the delivery_type_mask with delivery type of BAT service and if it finds then
it returns TRUE else FALSE*/
static BOOLEAN ProcessDeliveryType(UBYTE delivery_type, ULONG delivery_type_mask);
static BOOLEAN ProcessFavouriteGrouping (USHORT service_index, FAV_SERVICE *fav_service_array);
static BOOLEAN ProcessNetworkType (USHORT service_index,  ULONG network_type_mask);
static BOOLEAN ProcessServiceType (USHORT service_index,  ULONG service_type_mask);
static BOOLEAN ProcessDataBroadcastServiceType (USHORT service_index,  ULONG service_type_mask);
/* GetServiceTypeFromCore: calls appropriate functions for either NIT, BAT or SDT */
static STATUS GetServiceTypeFromCore (LOCATOR *serv_loc, SERVICE_TYPE *service_type,
        TABLE_TYPE table,  USHORT bouquet_id);
static  STATUS GetPseudoChannelFromCore (LOCATOR *serv_loc,  SERVICE_CHANNEL_NUM *channel_num,
        SERVICE_PSEUDO_CHANNEL_ITERATOR reteriew_dir, USHORT bouquet_id,  TABLE_TYPE table);
/* Note : This function should be called after CommenceSITableEnquiry(_in_ TABLE_TYPE table) */
static STATUS GetServiceRefFromCore (SERVICE_TYPE service_type,
    USHORT counter, LOCATOR *serv_loc, TABLE_TYPE table, USHORT bouquet_id);
static void GetBatEntry (BOOLEAN long_bat_entry, USHORT bat_index,
    USHORT bouquet_id, BAT_SERVICE_INFO *entry, TABLE_TYPE si_table);
static STATUS EnableBatServiceData (PL_APP_NEW_BAT_SUB_TABLE *bat_table, TABLE_TYPE si_table);

/* Table enquiry */
static STATUS CommenceSITableEnquiry (TABLE_TYPE table);
static  STATUS FinishSITableEnquiry (TABLE_TYPE table);
/* Get the info from core when bat table fails to reteriew it */
static STATUS GetNumServicesFromCore (SERVICE_TYPE service_type,
     USHORT *num_services, TABLE_TYPE table, USHORT bouquet_id);
static BOOLEAN ProcessEPGInfo (SERVICE_REF service_ref, ULONG epg_info_bits);
static BOOLEAN ProcessSearch (UBYTE* srv_title, USHORT srv_length,
        UBYTE (*string)[MAX_STRING_NAME_LEN], USHORT string_search_criteria);
static BOOLEAN ProcessSearchString (SERVICE_REF *service_ref, EPG_SERVICE_LIST_FILTER *filter);
static void InitServiceInfoGlobals(void);

#ifdef FEATURE_HYBRID_SERVICE_LIST

/*Method to get the intilization data before starting the BAT list preparation*/
static void GetBatInitializationData(USHORT bouquet_id, USHORT *start_index,
        USHORT *end_index, USHORT *max_num_services,
        BOUQUET_TYPE *bouquet_type, USHORT *old_num_services);
/*Method updates hybrid_serv_info in the bat table if the service is hybrid*/
static void UpdateHybridServiceInfo (USHORT bat_index);
/*Method to get IP service sub list type i.e., whether the service is ABR, MULTICAST, etc*/
static SERVICE_DEL_SUB_TYPE GetIPServiceSubType(USHORT counter);
/*Method populates the hybrid service info in BAT service data array and
returns the number of hyb services value as well*/
static void PopulateHybridServiceInfo(BOUQUET_TYPE bouquet_type,
        USHORT counter, BAT_SERVICE_INFO *bat_info,
        USHORT *no_of_hyb_services);
/*Method returns a boolean value indicating whether or not the service is available in SATELITE
 or IP tables (based on start and end index).and also it returns the index(BAT service data array)
value where the pseudo_ch exist*/
static BOOLEAN CheckIfPseudoChannelNoIsInBatTable (USHORT pseudo_ch,
        USHORT start_index, USHORT end_index, USHORT *srv_index);
/*Method returns max number of services based on service type.
If the service delivery_type is DELIVERY_TYPE_IP then it returns f_sdbm_num_ip_services_in_bat
else f_sdbm_num_sat_services_in_bat */
static USHORT GetMaxNumServices(USHORT srv_index);
/*Method returns true if the service available at bat_index in BAT array is hybrid
service else it returns false.*/
static  BOOLEAN IsHybridService (USHORT bat_index, BAT_SERVICE_INFO *bat_service_info);
/*Method updates  the alternet index of the hybrid service.
First it gets the alternate index value of the service available at bat_index
in BATarray and then it changes the alternate index position or value of the
service available at alternate_index with the bat_index*/
static void UpdateAlternetIndex(USHORT bat_index);

/*Get the invalid pseudo number*/
static void GetInvalidPseudoChannelNumber( BOUQUET_TYPE bouquet_type,
        SERVICE_CHANNEL_NUM *pseudo_ch);
static STATUS EnableScheduleInfo(_in_ USHORT bouquet_id);
/* Method to get the bouquet type based on FE's and boquet ID. */
static STATUS GetBouquetType(USHORT bouquet_id, BOUQUET_TYPE *bouquet_type);
/* Method to get the Bouquet Offset for Hybrid. */
static USHORT GetBouquetOffsetForHybrid(void);
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

/*Method gets a service reference, and returns a boolean value indicating whether or not
the service is in the table(based on start and end index).and it returns the index
(BAT service data array) as well for the requested service referance.*/
static BOOLEAN CheckIfServiceRefInRange(  LOCATOR *serv_loc,
        USHORT start_index,  USHORT end_index,  USHORT *srv_index);
static STATUS FindIntersectionOfBATAndStoredServices(SDBM_CLIENT_HANDLE handle);
static void UpdateBatServiceInfo(PL_APP_NEW_BAT_SUB_TABLE *app_bat_payload);
/*Method tells whether service belongs to broadcaster network or not*/
static BOOLEAN IsBroadcasterNetworkService(_in_ USHORT given_nw_id);
/*Method tells whether EIT needs to be scheduled for the service or not */
static BOOLEAN IsEITScheduleAllowedForFTAInBouquet(_in_ SERVICE_REF *serv_ref);
/*Method tells whether EIT needs to be scheduled for HEVC service or not */
static BOOLEAN IsEITScheduleAllowedForHEVCService(SERVICE_TYPE serv_type);
/* Method to remove the empty locations from the ordered genre service list */
static void SortBasedOnGenreOrder(USHORT *cache_index,USHORT end_index);

#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
static void GetMostViewedServiceList(_in_ EPG_SERVICE_LIST_FILTER *filter, 
    _in_ LIST_SORT_CRITERIA *criteria, _in_out_ SDBM_FILTERED_LIST *filtered_list);
#endif /*FEATURE_ONEWAY_RECOMMENDATIONS*/

/*********** List of methods used for managing the shadow memory***************/
static STATUS CopyAndDestroyShadowMemory(void);
static BAT_SERVICE_INFO* CreateShadowMemory(void);
static STATUS CopyShadowDBToBaseDB(void);
static STATUS DestroyShadowMemory(void);
static STATUS InitShadowMemory(void);
static STATUS UpdateBatServiceInfoOnBootup(SDBM_CLIENT_HANDLE handle,
    PL_APP_NEW_BAT_SUB_TABLE *bat_payload);
static void UpdateShadowInfo(void);
static void UpdateBaseInfo(void);
static STATUS HandleBATUpdated(SDBM_CLIENT_HANDLE handle,
    PL_APP_NEW_BAT_SUB_TABLE *previous_bat_status);
static void RemoveDvbCharacter(_in_ UBYTE* str, _out_ UBYTE* clean_name, _out_ USHORT *removed_dvb_prefix_cnt);


#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
static void  DeFragmentBATServiceList(_in_ USHORT start_skip_index);
#endif

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
static void SkipChannelStandbyTimerExpiryCallback(_in_ ULONG timer_id, _in_ TAG user_data);
static void StartSkipChannelStandbyTimer(void);
#endif

static void CheckIfServiceIdIsInDb(_in_ USHORT service_id,
    _out_ BOOLEAN *ch_found, _out_ USHORT *bat_index);

/**** List of DEBUG FUNCTIONS are used to print the bat conetnt******/
#ifdef SDBM_ENABLE_BAT_INFO_DBG
static void PrintBatInfo(void);
static void PrintShadowInfo(void);
static void PrintInfo(BAT_SERVICE_INFO* bat_table);
#endif
static BOOLEAN ProcessMatchTransponderServices(SERVICE_REF *service_ref, 
        EPG_SERVICE_LIST_FILTER *filter);

/*******************************************************************************
 *                          Public Function Definitions                        *
 ******************************************************************************/

void SDBMBATDB_InitGlobals (void)
{
    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMBATDB_InitGlobals",
        "Entry"));

    /* Initialize the sdbm service data base */
    InitServiceInfoGlobals();

    /* Initialize the sdbm config globals*/
    SDBMCONFIG_InitGlobals();

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMBATDB_InitGlobals",
        "Exit"));
}

USHORT SDBMBATDB_GetNumOfServices (void)
{
    return f_sdbm_num_services_in_bat;
}

BOOLEAN SDBMBATDB_IsBATHandlingInProgress(void)
{
    return f_bat_service_shadow_info.in_progress;
}

STATUS SDBMBATDB_CreateFilteredList (SDBM_FILTERED_LIST *filtered_list,
        EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *criteria)
{
    STATUS  status                  = OK;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_CreateFilteredList", "Entry"));

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
    if (CLIENT_IsSkipChannelByAuthStatusFromMasterSource() == TRUE)
    {
        if(f_skip_channels_filter_mask == filter->filter_mask)
        {
            if((filter->filter_mask & DVB_SERVICE_FILTER_EXCLUSION_MASK) ||
                (filter->filter_mask & DVB_SERVICE_FILTER_MASK_SUBSCRIPTION_FLAG))
            {
                if(f_skip_channels_list_ready == TRUE)
                {
                    filter->filter_mask &= ~DVB_SERVICE_FILTER_EXCLUSION_MASK;
                    filter->filter_mask &= ~DVB_SERVICE_FILTER_MASK_SUBSCRIPTION_FLAG;
                }
                else
                {
                    f_skip_channels_filter_mask = filter->filter_mask;
                    f_skip_channels_list_ready = TRUE;
                }
            }
        }
        else
        {
            f_skip_channels_filter_mask = filter->filter_mask;
            f_skip_channels_list_ready = TRUE;
        }
    }
    else if(filter->filter_mask & DVB_SERVICE_FILTER_MASK_SUBSCRIPTION_FLAG)
    {
        f_skip_channels_filter_mask = filter->filter_mask;
    }
#endif

    PopulateFilteredBATServiceList (filtered_list, filter, criteria);

    SDBM_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_CreateFilteredList", "Exit"));

    return status;
}

STATUS SDBMBATDB_GetAssociatedDeliveryType( SERVICE_REF *service_ref, UBYTE *delivery_type )
{
    STATUS status = ERROR;
    USHORT count = 0;
    BAT_SERVICE_INFO *bat_table_entry = NULL ;
    bat_table_entry = f_sdbm_bat_service_info;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_GetAssociatedDeliveryType", "Entry"));

    for( count = 0; count < f_sdbm_num_services_in_bat; count++ )
    {
        if((service_ref->original_network_id == bat_table_entry[count].serv_ref.original_network_id) &&
           (service_ref->transport_stream_id == bat_table_entry[count].serv_ref.transport_stream_id) &&
           (service_ref->service_id == bat_table_entry[count].serv_ref.service_id))
        {

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
            if (bat_table_entry[count].hybrid_serv_info.delivery_type_mask == HYBRID_SERVICE)
            {
                status = APIGetAssociatedDeliveryType(&bat_table_entry[count].serv_ref,
                            bat_table_entry[count].hybrid_serv_info.delivery_type_mask,
                            delivery_type);

                if (status != OK)
                {
                    SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "APIGetAssociatedDeliveryType:", "failed"));
                }
            }
            else
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */
            {
                /* Since the delivery_type_mask is not HYBRID_SERVICE, the delivery_type
                   value which is already updated as part of delivery descriptors population
                   as part of NIT/BAT update is returned*/
                *delivery_type = bat_table_entry[count].hybrid_serv_info.delivery_type;
                status = OK;
            }
        }
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_GetAssociatedDeliveryType", "Exit status= %d",status));

    return status;
}

STATUS SDBMBATDB_PopulateServiceDeliveryDescriptorTag( void )
{
    STATUS status = ERROR ;

#ifndef FEATURE_HYBRID_SERVICE_LIST
/* In case of FEATURE_HYBRID_SERVICE_LIST, Delivery Tag & Mask will be updated during
EnableBatServiceData() -> PopulateHybridServiceInfo()*/

    USHORT count = 0;
    TRANSPORT_REF transport_ref = {0};
#ifndef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
    SERVICE_DEL_SUB_TYPE del_sub_type;
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */
    BAT_SERVICE_INFO *bat_table_entry = NULL ;

    bat_table_entry = f_sdbm_bat_service_info;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_PopulateServiceDeliveryDescriptorTag", "Entry"));

    for( count = 0; count < f_sdbm_num_services_in_bat; count++ )
    {
        transport_ref.original_network_id = bat_table_entry[count].serv_ref .original_network_id ;
        transport_ref.transport_stream_id = bat_table_entry[count].serv_ref .transport_stream_id ;
        transport_ref.valid = TRUE ;

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
        if (OK == APIGetDeliveryDescriptorTagsByServiceRef(&bat_table_entry[count].serv_ref,
                &bat_table_entry[count].hybrid_serv_info.delivery_type_mask))
        {
            status = APIGetAssociatedDeliveryType(&bat_table_entry[count].serv_ref,
                        bat_table_entry[count].hybrid_serv_info.delivery_type_mask,
                        &bat_table_entry[count].hybrid_serv_info.delivery_type);
        }
#else
        if ( OK == APIGetDeliveryDescriptorTagByTransportRef( &transport_ref, &(bat_table_entry[count].hybrid_serv_info.delivery_type)))
        {
            bat_table_entry[count].hybrid_serv_info.delivery_type_mask = (UBYTE)
            SDBMHELPERS_GetServiceDeliveryType( bat_table_entry[count].hybrid_serv_info.delivery_type );
            bat_table_entry[count].hybrid_serv_info.delivery_type =(UBYTE)
            SDBMHELPERS_GetServiceDeliveryType( bat_table_entry[count].hybrid_serv_info.delivery_type );
            if(bat_table_entry[count].hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP)
            {
               if(OK == APIGetServiceDeliverySubType(&(bat_table_entry[count].serv_ref),&del_sub_type))
               {
                    bat_table_entry[count].hybrid_serv_info.delivery_sub_type = del_sub_type;
               }
               else
               {
                    /*If service not found then consider the service to be of unkown type*/
                    bat_table_entry[count].hybrid_serv_info.delivery_sub_type = SERVICE_DEL_SUB_TYPE_UNKNOWN;
               }
            }
            else
            {
                bat_table_entry[count].hybrid_serv_info.delivery_sub_type = SERVICE_DEL_SUB_TYPE_UNKNOWN;
            }
            status = OK ;
        }
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */
    }
#endif

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_PopulateServiceDeliveryDescriptorTag", "Exit status= %d",status));

    return status ;
}

STATUS SDBMBATDB_GetEPGServiceInfoByIndex (EPG_SERVICE_INFO *serv_info,
        USHORT serv_index)
{
    BAT_SERVICE_INFO *bat_serv_info = NULL;
    /*CQ ULive00964402[ Blocking DCA to any service that is unavailable to EPG]
      To fix this for BAT services,making service available flag
      always TRUE*/
    /*Considering BAT service is available always if it is mentioned in BAT*/
    BOOLEAN    is_srv_available = TRUE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " SDBMBATDB_GetEPGServiceInfoByIndex ", "Entry"));

    bat_serv_info = &f_sdbm_bat_service_info[serv_index];

    serv_info->serv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    serv_info->serv_locator.loc.srv_ref = bat_serv_info->serv_ref;
    serv_info->serv_locator.extra_info.cache_info.cache_type =
        LOCATOR_CACHE_TYPE_DVB_SI;
    serv_info->serv_locator.extra_info.cache_info.cache_index = serv_index;
    serv_info->pseudo_ch = bat_serv_info->pseudo_ch;
    serv_info->actual_channel_num = bat_serv_info->pseudo_ch;
    serv_info->serv_type = bat_serv_info->serv_type;
    serv_info->serv_user_info = bat_serv_info->serv_user_info;
    serv_info->serv_user_info |= (is_srv_available <<
        BIT_USED_FOR_SRV_AVAILABLE_IN_SRV_USER_INFO);

    serv_info->hybrid_serv_info = bat_serv_info->hybrid_serv_info;
#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
    if (bat_serv_info->hybrid_serv_info.delivery_type_mask == HYBRID_SERVICE)
    {
    /* For the project this feature is enable .Delivery type will be changed to secondary delivery Type.
    If the Signal loss will happen on Primary delivery Type. Hence it need to read the delivery type dynamicaly from core */
        if (APIGetAssociatedDeliveryType(&bat_serv_info->serv_ref,
                    bat_serv_info->hybrid_serv_info.delivery_type_mask,
                    &serv_info->hybrid_serv_info.delivery_type) != OK)
        {
            SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "APIGetAssociatedDeliveryType:", "failed"));
        }
    }
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */
    getServiceGenreInfo(serv_info->serv_locator.loc.srv_ref,
        &serv_info->service_genre);
    APIServiceInfo((const SERVICE_REF*)&(serv_info->serv_locator.loc.srv_ref),
        &(serv_info->serv_info));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_GetEPGServiceInfoByIndex", "Exit"));

    return OK;
}

void SDBMBATDB_ResetUserInfo (ULONG reset_bit_mask)
{
    USHORT bat_index = 0;
    USHORT end_index = f_sdbm_num_services_in_bat;

#ifdef FEATURE_HYBRID_SERVICE_LIST

    STATUS status = ERROR;

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " SDBMBATDB_ResetUserInfo ", "Entry"));

    for(bat_index =0; bat_index < end_index; bat_index++)
    {

#ifdef FEATURE_HYBRID_SERVICE_LIST

        status = SDBMBATDB_GetStartAndEndIndex(&bat_index, &end_index);

        if (status != OK)
        {
            break;
        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/
        /* to reset the specific user info - blocked / fav /
            profile service - based on reset_bit_mask */
        f_sdbm_bat_service_info[bat_index].serv_user_info &= reset_bit_mask;
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_ResetUserInfo", "Exit"));
}

void SDBMBATDB_UpdateUserInfo (USHORT user_mask, USHORT bat_index)
{
    USHORT end_index = f_sdbm_num_services_in_bat;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " SDBMBATDB_UpdateUserInfo ", "Entry"));

#ifdef FEATURE_HYBRID_SERVICE_LIST
    if (f_sdbm_num_ip_services_in_bat > 0)
    {
        end_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES + f_sdbm_num_ip_services_in_bat;
    }
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

    if (bat_index < end_index)
    {
        f_sdbm_bat_service_info[bat_index].serv_user_info |= user_mask;
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "DVBSIM_UpdateProfileServiceInfo:", "Invalid parameters"
            " - bat_index = %d and user_mask = 0x%x ", bat_index, user_mask));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_UpdateUserInfo", "Exit"));
}

STATUS SDBMBATDB_GetServiceLocatorByIndex (LOCATOR *service_locator,
        USHORT index_value)
{
    BAT_SERVICE_INFO *bat_serv_info = NULL;

    bat_serv_info = &f_sdbm_bat_service_info[index_value];
    service_locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
    service_locator->loc.srv_ref = bat_serv_info->serv_ref;
    service_locator->extra_info.cache_info.cache_type =
        LOCATOR_CACHE_TYPE_DVB_SI;
    service_locator->extra_info.cache_info.cache_index = index_value;
    service_locator->origin_type = ORIGIN_TYPE_LOCAL;

    return OK;
}

void SDBMBATDB_InitialiseBlockedInfoInDb (BOOLEAN flush)
{
    STATUS status = ERROR;
    USHORT service_count  = 0;
    BOOLEAN channel_found  = FALSE;
    USHORT bat_index = 0;
    NVRAM_BLOCKED_CHANNEL blocked_list[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_InitialiseBlockedInfoInBATList ", "Entry"));

    status = STORAGE_API_GetBlockedChannelList(blocked_list);

    if(status == OK)
    {
        if(flush == TRUE)
        {
            SDBMBATDB_ResetUserInfo(USER_INFO_BLOCKED_RESET_MASK);
        }

        for(service_count = 0; service_count < EPGE_NV_MAX_BLOCKED_SERVICES;
            service_count++)
        {
            if(blocked_list[service_count].pseudo_channel  !=
                ILLEGAL_CHANNEL_NUMBER)
            {
                SDBMBATDB_CheckIfPseudoChIsInDb (
                    blocked_list[service_count].pseudo_channel,&channel_found,
                    &bat_index, FALSE);

                if(channel_found == TRUE)
                {
                    f_sdbm_bat_service_info[bat_index].serv_user_info |=
                        USER_INFO_BLOCKED_MASK;
                }
            }
        }
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_InitialiseBlockedInfoInBATList", "Exit status= %d",status));
}

void SDBMBATDB_InitialiseFavouriteInfoInDb (BOOLEAN flush)
{
    STATUS status = ERROR;
    BOOLEAN channel_found = FALSE;
    USHORT service_count = 0;
    USHORT bat_index = 0;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_InitialiseFavouriteInfoInDb ", "Entry"));

    status = STORAGE_API_GetFavoriteList(favourite_list);

    if (OK == status)
    {
        if(flush == TRUE)
        {
            SDBMBATDB_ResetUserInfo(USER_INFO_FAV_RESET_MASK);
        }

        for(service_count = 0; service_count < EPGE_NV_MAX_FAV_SERVICES;
            service_count++)
        {
            if(favourite_list[service_count].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
            {
                SDBMBATDB_CheckIfPseudoChIsInDb(favourite_list[service_count].pseudo_ch,
                    &channel_found, &bat_index, FALSE);

                if(channel_found == TRUE)
                {
                    switch(favourite_list[service_count].user_id)
                    {
                        case 0:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_FAV_ID_0_MASK;
                            break;

                        case 1:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_FAV_ID_1_MASK;
                            break;

                        case 2:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_FAV_ID_2_MASK;
                            break;

                        case 3:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_FAV_ID_3_MASK;
                            break;

                        case 4:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_FAV_ID_4_MASK;
                            break;

                        case ALL_USER_ID:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_FAV_ID_ALL_MASK;
                            break;

                    default:
                        break;
                    }
                }
            }
        }
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_InitialiseFavouriteInfoInDb:",
            "STORAGE_API_GetFavoriteList failed"));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_InitialiseFavouriteInfoInDb" , "Exit status= %d",status));
}

#ifdef FEATURE_SKIPPED_SERVICE
void SDBMBATDB_InitialiseSkippedInfoInDb (BOOLEAN flush)
{
    STATUS status = ERROR;
    BOOLEAN channel_found = FALSE;
    USHORT service_count = 0;
    USHORT bat_index = 0;
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;
    SKIPPED_CHANNEL skipped_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SKIPPED_SERVICES)] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_InitialiseSkippedInfoInDb ", "Entry"));

    status = STORAGE_API_GetSkippedChannelList(skipped_list);

    if (OK == status)
    {
        if(flush == TRUE)
        {
            SDBMBATDB_ResetUserInfo(USER_INFO_SKIPPED_RESET_MASK);
        }

        for(service_count = 0; service_count < max_skipped_services; service_count++)
        {
            if(skipped_list[service_count].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
            {
                SDBMBATDB_CheckIfPseudoChIsInDb(skipped_list[service_count].pseudo_ch,
                    &channel_found, &bat_index, FALSE);

                if(channel_found == TRUE)
                {
                    switch(skipped_list[service_count].user_id)
                    {
                        case 0:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_SKIP_ID_0_MASK;
                            break;

                        case 1:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_SKIP_ID_1_MASK;
                            break;

                        case 2:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_SKIP_ID_2_MASK;
                            break;

                        case 3:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_SKIP_ID_3_MASK;
                            break;

                        case 4:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_SKIP_ID_4_MASK;
                            break;

                        case ALL_USER_ID:
                            f_sdbm_bat_service_info[bat_index].serv_user_info |=
                                USER_INFO_SKIP_ID_ALL_MASK;
                            break;

                    default:
                        break;
                    }
                }
            }
        }
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_InitialiseSkippedInfoInDb:",
            "STORAGE_API_GetSkippedList failed"));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_InitialiseSkippedInfoInDb" , "Exit status= %d",status));
}
#endif /* FEATURE_SKIPPED_SERVICE */

STATUS SDBMBATDB_FindNearestChannelNumber (SERVICE_CHANNEL_NUM chan_num,
        SERVICE_CHANNEL_NUM *bat_chan_num, BOOLEAN *ch_found)
{
    USHORT bat_index = 0 ;
    STATUS status = ERROR ;
    SERVICE_CHANNEL_NUM last_bat_chan = ILLEGAL_CHANNEL_NUMBER;
    USHORT end_index = f_sdbm_num_services_in_bat;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_FindNearestChannelNumber", "Entry"));

    if (f_sdbm_num_services_in_bat > 0 )
    {
#ifdef FEATURE_HYBRID_SERVICE_LIST
        if (f_sdbm_num_ip_services_in_bat > 0)
        {
            end_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES + f_sdbm_num_ip_services_in_bat;
        }
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

        last_bat_chan = f_sdbm_bat_service_info[(end_index - 1)].pseudo_ch ;

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_FindNearestChannelNumber:",
            "chan_num = %u, last_bat_serv = %u",chan_num, last_bat_chan));

        if(chan_num < last_bat_chan )
        {
            SDBMBATDB_CheckIfPseudoChIsInDb (chan_num, ch_found, &bat_index, TRUE);

            if(*ch_found == TRUE)
            {
                *bat_chan_num = f_sdbm_bat_service_info[bat_index].pseudo_ch ;
            }
        }
        else
        {
            *bat_chan_num = last_bat_chan ;
        }

        status = OK;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_FindNearestChannelNumber:", "bat_chan_num= %u",
        *bat_chan_num));
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_FindNearestChannelNumber", "Exit status = %u",status ));

    return status;

}

STATUS SDBMBATDB_CheckIfPseudoChIsInDb (USHORT pseudo_ch, BOOLEAN *ch_found,
        USHORT *bat_index, BOOLEAN find_nearest_serv)
{
    USHORT counter = 0;
    STATUS status = ERROR;
    USHORT previous_index = 0;
    USHORT end_index = f_sdbm_num_services_in_bat;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_CheckIfPseudoChIsInDb ", "Entry"));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_CheckIfPseudoChIsInDb:", "pseudo_ch = %u, "
        "f_sdbm_num_services_in_bat = %u, find_nearest_serv = %u",
        pseudo_ch, f_sdbm_num_services_in_bat,find_nearest_serv));

    if ((ch_found != NULL) && (bat_index != NULL))
    {
        /*  Initialise return values */
        *ch_found = FALSE;

        for (counter = 0; ((counter < end_index) && (*ch_found != TRUE)); counter++)
        {

#ifdef FEATURE_HYBRID_SERVICE_LIST

            status = SDBMBATDB_GetStartAndEndIndex(&counter, &end_index);

            if (status != OK)
            {
                break;
            }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/
            if(f_sdbm_bat_service_info[counter].bat_service_status == BAT_SERVICE_STATUS_FOUND)
            {
                if((find_nearest_serv == TRUE) && (pseudo_ch < f_sdbm_bat_service_info[counter].pseudo_ch))
                    break;

                if (pseudo_ch == f_sdbm_bat_service_info[counter].pseudo_ch) /*  found the channel? */
                {
                    *ch_found = TRUE;
                    *bat_index = counter;
                }
                previous_index = counter;
            }
        }

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_CheckIfPseudoChIsInDb:", "*ch_found = %u",*ch_found));

        /* If channel number does not exist & find_nearest_serv is TRUE, find
        a nearest channel number within the BAT . If channel number lies in
        middle , smaller number will be returned.
        Ex : Input chan_num is 45 and between 40 and 50 is empty.
        Nearest channel number selected will be 45 */
        if((find_nearest_serv == TRUE) && (*ch_found != TRUE))
        {
            if(counter < end_index)
            {
                /* If difference is same, select service with smaller channel
                                    number, else smallest among previous & next*/
                *bat_index = (SDBMUTIL_GetAbsoluteDifference(pseudo_ch ,
                    f_sdbm_bat_service_info[previous_index].pseudo_ch ) <=
                    SDBMUTIL_GetAbsoluteDifference(f_sdbm_bat_service_info[counter].pseudo_ch ,
                        pseudo_ch))? previous_index : counter ;
            }
            else
            {
                *bat_index = previous_index;
            }

            if(end_index > 0 )
                *ch_found = TRUE;
        }

        status = OK;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_CheckIfPseudoChIsInDb:", "*bat_index = %u,"
        "Nearets pseudo_ch = %u",*bat_index, f_sdbm_bat_service_info[*bat_index].pseudo_ch));
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_CheckIfPseudoChIsInDb ", "Exit"));

    return status;
}

STATUS SDBMBATDB_GetDvbServiceInfoByIndex (DVB_SERVICE_INFO *serv_info, USHORT srv_index)
{
    STATUS status = ERROR;
    USHORT max_num_srv = f_sdbm_num_services_in_bat;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_GetDvbServiceInfoByIndex ", "Entry"));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_GetDvbServiceInfoByIndex:", "srv_index[%d]", srv_index));

#ifdef FEATURE_HYBRID_SERVICE_LIST
    if (IsHybridService(srv_index, f_sdbm_bat_service_info) &&
        (f_sdbm_bat_service_info[srv_index].hybrid_serv_info.delivery_type
        == SERVICE_DELIVERY_TYPE_IP))
    {
        srv_index = f_sdbm_bat_service_info[srv_index].hybrid_serv_info.alternate_index;

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_GetDvbServiceInfoByIndex:", "new service index [%d]",
            srv_index));
    }

    max_num_srv = GetMaxNumServices(srv_index);
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

    if (srv_index < max_num_srv)
    {
        serv_info->pseudo_ch = f_sdbm_bat_service_info[srv_index].pseudo_ch;
        serv_info->serv_ref  = f_sdbm_bat_service_info[srv_index].serv_ref;
        serv_info->serv_type = f_sdbm_bat_service_info[srv_index].serv_type;

    /*  Get the Service Genre from SDT */
    /*  CQ- 648612: Need not handle return status of this API in the same
        status variable. */
        getServiceGenreInfo (serv_info->serv_ref, &serv_info->service_genre);
        APIServiceInfo ((const SERVICE_REF *)&(serv_info->serv_ref),
            &(serv_info->serv_info));

        status = OK;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_GetDvbServiceInfoByIndex:", "status= %d",status));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_GetDvbServiceInfoByIndex", "Exit"));

    return status;
}

STATUS SDBMBATDB_GetDvbServiceInfoByLocator (DVB_SERVICE_INFO *serv_info,
        LOCATOR *serv_loc, BOOLEAN *is_sdt_info_available)
{
    STATUS status = ERROR;
    STATUS service_status = ERROR;
    BOOLEAN ch_found = FALSE;
    USHORT srv_index = 0;
    USHORT card_bouquet_id = 0;

    SDBMBATDB_IsServiceRefIsInDb (serv_loc, &ch_found, &srv_index);

    if (ch_found == TRUE)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_GetDvbServiceInfoByLocator:",
            "DVBService info found in cache."));

        serv_info->pseudo_ch = f_sdbm_bat_service_info[srv_index].pseudo_ch;
        serv_info->serv_ref = f_sdbm_bat_service_info[srv_index].serv_ref;
        serv_info->serv_type = f_sdbm_bat_service_info[srv_index].serv_type;
        status = OK;
    }
    else
    {
        card_bouquet_id = SDBMCONFIG_GetBouquetId();

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_GetDvbServiceInfoByLocator:",
            "DVBService info not found in cache, Query to Core."));

        status = GetServiceTypeFromCore (serv_loc, &(serv_info->serv_type), NIT,
            card_bouquet_id);

#ifdef FEATURE_HYBRID_SERVICE_LIST

        if (status != OK)
        {
            status = GetServiceTypeFromCore (serv_loc, &(serv_info->serv_type),
                NIT,(card_bouquet_id + GetBouquetOffsetForHybrid ()));
        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

        status |= GetPseudoChannelFromCore (serv_loc, &(serv_info->pseudo_ch),
            SERVICE_PSEUDO_CHANNEL_ITERATOR_CURR, 0, NIT);

        serv_info->serv_ref = serv_loc->loc.srv_ref;
    }

    if(status == OK)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_GetDvbServiceInfoByLocator:",
            "Service Info Found, Get the Service Genre from SDT."));

        /* Get the Service Genre from SDT*/
        /*  CQ- 648612: Need not handle return status of this API in the same
            status variable.*/
        getServiceGenreInfo(serv_info->serv_ref, &serv_info->service_genre);
        service_status = APIServiceInfo((const SERVICE_REF *)&((serv_loc->loc).srv_ref),
            &(serv_info->serv_info));
        if (OK == service_status)
        {
            *is_sdt_info_available = TRUE;
        }
        else
        {
            *is_sdt_info_available = FALSE;
        }
    }

    return status;
}

STATUS SDBMBATDB_GetDVBServiceExtendedInfoByLocator (
        EXTENDED_DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc)
{
    STATUS status = ERROR;
    USHORT size = 0;

    if (serv_info->provider != NULL)
    {
        size = serv_info->provider_length;
        status = GetServiceProviderFromCore (serv_loc, serv_info->provider,
                            &size);
        serv_info->provider_length = (UBYTE) size;
    }

    if (serv_info->title != NULL)
    {
        size = serv_info->title_length;
        status = GetServiceTilteFromCore (serv_loc, serv_info->title,
                            &size);
        serv_info->title_length = (UBYTE)size;
    }

    return status;
}

STATUS SDBMBATDB_DisableAllEITScheduleInfo (void)
{
    STATUS status = OK ;
    USHORT counter = 0;
    BAT_SERVICE_INFO *bat_service = f_sdbm_bat_service_info;
    USHORT end_index = f_sdbm_num_services_in_bat;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_DisableAllEITScheduleInfo ", "Entry"));

    for(counter = 0; counter < end_index; counter++)
    {

#ifdef FEATURE_HYBRID_SERVICE_LIST

        status = SDBMBATDB_GetStartAndEndIndex(&counter, &end_index);

        if (status != OK)
        {
            break;
        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

        if (((bat_service + counter)->serv_ref.original_network_id != 0) ||
            ((bat_service + counter)->serv_ref.service_id != 0) ||
            ((bat_service + counter)->serv_ref.transport_stream_id != 0))
        {
            (bat_service+counter)->serv_status &= ~SERV_EIT_ENABLED;
        }

    }

    APIDisableAllEitServices(EIT_SCHED);
    APIDisableAllEitServices(EIT_REF);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_DisableAllEITScheduleInfo ", "Exit"));

    return status;
}

STATUS SDBMBATDB_EnableAllEITScheduleInfo (void)
{
    STATUS status = ERROR;
    USHORT counter = 0;
    BAT_SERVICE_INFO *bat_service = f_sdbm_bat_service_info;
    USHORT end_index = f_sdbm_num_services_in_bat;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_EnableAllEITScheduleInfo ", "Entry"));

    status = APICommenceScheduleOrder(); /*  speeds up channel access */

    if(status == OK)
    {
        for (counter = 0; counter < end_index; counter++)
        {

#ifdef FEATURE_HYBRID_SERVICE_LIST

        status = SDBMBATDB_GetStartAndEndIndex (&counter, &end_index);

        if (status != OK)
        {
            break;
        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/
#ifdef ENABLE_SKEVT_B_SCHEDULE
        if ((bat_service + counter)->serv_type != SRVC_TYPE_BROADCASTER_DOWNLOAD)
#endif /*ENABLE_SKEVT_B_SCHEDULE*/
        {
            ScheduleInfoEnable((bat_service + counter), TRUE);
        }
        }

        APIFinishScheduleOrder();
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_EnableAllEITScheduleInfo:", "Return status = %u",status));
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_EnableAllEITScheduleInfo ", "Exit"));

    return status;
}

BOOLEAN SDBMBATDB_IsServiceAvailable (USHORT pseudo_ch)
{
    BOOLEAN found = FALSE;
    USHORT bat_index = 0;
    USHORT end_index = f_sdbm_num_services_in_bat;

#ifdef FEATURE_HYBRID_SERVICE_LIST

    STATUS status = ERROR;

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

    for (bat_index = 0; bat_index < end_index; bat_index++)
    {

#ifdef FEATURE_HYBRID_SERVICE_LIST

        status = SDBMBATDB_GetStartAndEndIndex(&bat_index, &end_index);

        if (status != OK)
        {
            break;
        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

        if (f_sdbm_bat_service_info[bat_index].pseudo_ch == pseudo_ch)
        {
            found = TRUE;
            break;
        }
    }

    return found;
}

STATUS SDBMBATDB_GetFirstBroadcasterNetworkService (LOCATOR *serv_loc,
        SERVICE_TYPE svc_type)
{
    STATUS status = ERROR;
    USHORT svc_index = 0;
    ULONG  svc_type_mask = SERV_TYPE_MASK_UNKNOWN;
    USHORT end_index = f_sdbm_num_services_in_bat;

    for (svc_index = 0; svc_index < end_index; svc_index++)
    {

#ifdef FEATURE_HYBRID_SERVICE_LIST

        status = SDBMBATDB_GetStartAndEndIndex(&svc_index, &end_index);

        if (status != OK)
        {
            break;
        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

        svc_type_mask = SDBMHELPERS_ServTypeMaskFromServType (
            f_sdbm_bat_service_info[svc_index].serv_type);

        if ((svc_type & svc_type_mask) == svc_type_mask)
        {
            serv_loc->extra_info.cache_info.cache_type =
                LOCATOR_CACHE_TYPE_DVB_SI;
            serv_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
            serv_loc->loc.srv_ref = f_sdbm_bat_service_info[svc_index].serv_ref;
            status = OK;
            break;
        }
    }

    return status;
}

/*
 * SDBMBATDB_IsServiceRefIsInDb: gets a service reference, & returns a boolean
 * value indicating whether or not the service is in the table.
 * If requested, will return the index (in the BAT service data array) of the channel.
 * If index not wanted, set *index to NULL.
 */
STATUS SDBMBATDB_IsServiceRefIsInDb (LOCATOR *serv_loc, BOOLEAN *ch_found,
        USHORT *srv_index)
{
    USHORT counter = 0;
    USHORT end_index = f_sdbm_num_services_in_bat;

#ifdef FEATURE_HYBRID_SERVICE_LIST

    STATUS status = ERROR;

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

    /*  initialise return values */
    *ch_found = FALSE;

    for (counter = 0; counter < end_index; counter++)
    {

#ifdef FEATURE_HYBRID_SERVICE_LIST

        status = SDBMBATDB_GetStartAndEndIndex(&counter, &end_index);
        if (status != OK)
        {
            break;
        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/
        if(f_sdbm_bat_service_info[counter].bat_service_status == BAT_SERVICE_STATUS_FOUND)
        {
            if (SDBMUTIL_CompareDVBServiceRef(&(serv_loc->loc.srv_ref),
                &(f_sdbm_bat_service_info[counter].serv_ref)))
            {
                *ch_found = TRUE;
                *srv_index = counter;
                break;
            }
        }
    }

    return OK;
}

STATUS SDBMBATDB_CreateLocatorList (SDBM_CLIENT_HANDLE handle, DVB_SERVICE_LIST *locator_list,
        DVB_SERVICE_FILTER *filter)
{
    STATUS status = OK;
    USHORT serv_index = 0;
    BOOLEAN add_to_svc_list = FALSE;
    USHORT end_index = f_sdbm_num_services_in_bat;
    BOOLEAN is_first_radio_service  = TRUE;
    DVB_SERVICE_FILTER *svc_filter = NULL;
    DVB_SERVICE_FILTER_MASK svc_filter_mask = DVB_SERVICE_FILTER_MASK_NONE ;
    DVB_SERVICE_REF *svc_ref = NULL;
    BOOLEAN is_list_init = FALSE;
    FAV_SERVICE fav_service_array[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    locator_list->serv_ref_list_size = 0;
    svc_filter = filter;
    svc_filter_mask = svc_filter->filter_mask;

    /* Creating service list from the BAT services */
    for (serv_index = 0; serv_index < end_index; serv_index++)
    {

#ifdef FEATURE_HYBRID_SERVICE_LIST

        status = SDBMBATDB_GetStartAndEndIndex(&serv_index, &end_index);
        if (status != OK)
        {
            break;
        }
        else if ((serv_index >= EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES)
            && (IsHybridService(serv_index, f_sdbm_bat_service_info) == TRUE))
        {
            /*  if counter position is in IP logical table and the service is
                hybrid service then no need to add that service in the list,
                as the other part of that service is already added
            (SAT service) into the list*/
            continue;
        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

        add_to_svc_list = TRUE;

        if(add_to_svc_list == TRUE)
        {
            if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_START_CHANNEL) ==
             DVB_SERVICE_FILTER_MASK_START_CHANNEL)
            {
                add_to_svc_list = SDBMHELPERS_ProcessStartChannelNumber(
                    (ULONG)(f_sdbm_bat_service_info[serv_index].pseudo_ch),
                    svc_filter->start_chan_num);
            }
        }

        if(add_to_svc_list == TRUE)
        {
            if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_END_CHANNEL) ==
             DVB_SERVICE_FILTER_MASK_END_CHANNEL)
            {
                add_to_svc_list = SDBMHELPERS_ProcessEndChannelNumber(
                    (ULONG)(f_sdbm_bat_service_info[serv_index].pseudo_ch),
                    svc_filter->end_chan_num);
            }
        }

        if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_NETWORK_TYPE) ==
            DVB_SERVICE_FILTER_MASK_NETWORK_TYPE)
        {
            add_to_svc_list = ProcessNetworkType(serv_index,
                svc_filter->net_type_mask);
        }

        if (add_to_svc_list == TRUE)
        {
            if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_TYPE) ==
                DVB_SERVICE_FILTER_MASK_SERVICE_TYPE )
            {
                add_to_svc_list = ProcessServiceType(serv_index,
                    svc_filter->serv_type_mask);
            }
        }

        if (add_to_svc_list == TRUE)
        {
            if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_CA_TYPE) ==
                DVB_SERVICE_FILTER_MASK_CA_TYPE)
            {
                add_to_svc_list =  SDBMHELPERS_ProcessServiceCAType(svc_filter->ca_type_mask,
                    f_bat_service_info[serv_index].serv_info.free_ca_mode);
            }
        }

        if (add_to_svc_list == TRUE)
        {
            if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY) ==
                DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY)
            {
                if(0 != svc_filter->service_genre_info.genre_list[0])
                {
                    add_to_svc_list = SDBMHELPERS_ProcessServiceGenre(
                        f_sdbm_bat_service_info[serv_index].serv_ref,
                        &(svc_filter->service_genre_info));
                }
            }
        }

        if (add_to_svc_list == TRUE)
        {
            if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_RADIO_GROUP) ==
             DVB_SERVICE_FILTER_MASK_RADIO_GROUP )
            {
                add_to_svc_list = SDBM_ProcessRadioGrouping(
                    f_sdbm_bat_service_info[serv_index].serv_type,
                    &is_first_radio_service);
            }
        }

        if (add_to_svc_list == TRUE)
        {
            if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_FAVOURITE_GROUP) ==
             DVB_SERVICE_FILTER_MASK_FAVOURITE_GROUP )
            {
                if(is_list_init == FALSE)
                {
                    PopulateFavouriteList(handle, fav_service_array);
                    is_list_init = TRUE;
                }
                add_to_svc_list = ProcessFavouriteGrouping(serv_index,
                    fav_service_array);
            }
        }

        if (add_to_svc_list == TRUE)
        {
            if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE) ==
                DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
            {
                add_to_svc_list = ProcessDeliveryType(
                    f_sdbm_bat_service_info[serv_index].hybrid_serv_info.delivery_type,
                    svc_filter->delivery_type_mask);
            }
        }

        if (add_to_svc_list == TRUE)
        {
            if((svc_filter_mask
                     & DVB_SERVICE_FILTER_MASK_BROADCASTER_DOWNLOAD_CHANNELS)
                     == DVB_SERVICE_FILTER_MASK_BROADCASTER_DOWNLOAD_CHANNELS)
            {
                add_to_svc_list = ProcessDataBroadcastServiceType(serv_index,
                                                    svc_filter->serv_type_mask);
            }
        }

        if (add_to_svc_list == TRUE)
        {
            if (BAT_SERVICE_STATUS_FOUND == f_sdbm_bat_service_info[serv_index].bat_service_status)
            {
                svc_ref = &(locator_list->serv_ref_list[
                    locator_list->serv_ref_list_size]);
                locator_list->serv_ref_list_size++;
                svc_ref->serv_ref = f_sdbm_bat_service_info[serv_index].serv_ref;

                svc_ref->index = serv_index + 1 ;
            }
        }
    }

    return status;
}

STATUS SDBMBATDB_GetDvbServiceInfoByByActualChannelNumber (
        DVB_SERVICE_INFO *serv_info, SERVICE_CHANNEL_NUM chan_num,
        BOOLEAN find_nearest_serv)
{
    STATUS status = ERROR;
    USHORT srv_index = 0;
    BOOLEAN ch_found = FALSE;

    if (serv_info != NULL)
    {
        SDBMBATDB_CheckIfPseudoChIsInDb(chan_num, &ch_found, &srv_index,
            find_nearest_serv);

        if (ch_found == TRUE)
        {
            serv_info->pseudo_ch = f_sdbm_bat_service_info[srv_index].pseudo_ch;
            serv_info->serv_ref = f_sdbm_bat_service_info[srv_index].serv_ref;
            serv_info->serv_type = f_sdbm_bat_service_info[srv_index].serv_type;
            status = OK;
        }
        else
        {
            status = APIPseudoChToServiceRef(chan_num, &(serv_info->serv_ref),
                NIT);
            status |= APIServiceType(&(serv_info->serv_ref),
                &(serv_info->serv_type));
        }

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_GetDvbServiceInfoByByActualChannelNumber:",
            "pseudo_ch = %u, service_id = %u ",
            serv_info->pseudo_ch,serv_info->serv_ref.service_id));
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMBATDB_GetDvbServiceInfoByByActualChannelNumber:", "NULL serv_info"));
    }

    return status;
}

STATUS SDBMBATDB_GetLocatorByDVBServiceId (_in_ USHORT service_id,
        _out_ LOCATOR *service_locator)
{
    STATUS status = ERROR;
    USHORT srv_index = 0;
    BOOLEAN ch_found = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBATDB_GetLocatorByDVBServiceId ", "Entry"));

    if (service_locator != NULL)
    {
        CheckIfServiceIdIsInDb(service_id, &ch_found, &srv_index);

        if (ch_found == TRUE)
        {
            status = SDBMBATDB_GetServiceLocatorByIndex(service_locator, srv_index);
        }
    }
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBATDB_GetLocatorByDVBServiceId:",
                "status = %d, srv_index = %d", status, srv_index));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBATDB_GetLocatorByDVBServiceId ", "Exit"));
    return status;
}

STATUS SDBMBATDB_ClearServices (void)
{
    f_sdbm_num_services_in_bat = 0;

    return OK;
}

STATUS  SDBMBATDB_ProcessEitRef (LOCATOR *serv_loc)
{
    BOOLEAN available = FALSE;
    USHORT  serv_index = 0;

    SDBMBATDB_IsServiceRefIsInDb(serv_loc, &available, &serv_index);

    if (available)
    {
        if (f_sdbm_bat_service_info[serv_index].serv_status & SERV_EIT_ENABLED)
        {
            f_sdbm_bat_service_info[serv_index].serv_status |= SERV_EIT_TABLE1_LOADED;
        }
    }

    return OK;
}

STATUS  SDBMBATDB_ProcessEitSch (LOCATOR *serv_loc, EIT_SCHED_DAYS num_sch_days)
{
    BOOLEAN available = FALSE;
    USHORT  serv_index = 0;

    SDBMBATDB_IsServiceRefIsInDb(serv_loc, &available, &serv_index);

    if (available)
    {
        if (f_sdbm_bat_service_info[serv_index].serv_status & SERV_EIT_ENABLED)
        {
            if (num_sch_days == DAYS_0_3 )
            {
                f_sdbm_bat_service_info[serv_index].serv_status |= SERV_EIT_TABLE1_LOADED;
            }
            else if (num_sch_days == DAYS_4_7 )
            {
                f_sdbm_bat_service_info[serv_index].serv_status |= SERV_EIT_TABLE2_LOADED;
            }
        }
    }

    return OK;
}

UBYTE SDBMBATDB_GetServiceStatusByIndex (USHORT serv_index)
{
    return f_sdbm_bat_service_info[serv_index].serv_status;
}

void SDBMBATDB_GetNITAuthorizationStatus (UNAUTHORIZE_NIT_TABLE_STATUS* nit_status)
{
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_GetNITAuthorizationStatus:", "NIT authorization_status[%d]",
        f_sdbm_nit_authorization_status.nit_authorization_status));

    nit_status->nit_authorization_status =
        f_sdbm_nit_authorization_status.nit_authorization_status;
    nit_status->unauthorized_nit_payload =
        f_sdbm_nit_authorization_status.unauthorized_nit_payload;
}

STATUS SDBMBATDB_DisableEITScheduleInfo(_in_ UBYTE delivery_tag)
{
    STATUS status = ERROR;
    USHORT counter = 0;
    USHORT start_index = 0;
    USHORT end_index = f_sdbm_num_services_in_bat;
    BAT_SERVICE_INFO *bat_service = f_sdbm_bat_service_info;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_DisableEITScheduleInfo:", "delivery_tag[%d]", delivery_tag));

#ifdef FEATURE_HYBRID_SERVICE_LIST
    if (delivery_tag == SATELLITE_DELIVERY_TAG)
    {
        start_index = 0;
        end_index = f_sdbm_num_sat_services_in_bat;
    }
    else if (delivery_tag == IP_DELIVERY_TAG)
    {
        start_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES;
        end_index = start_index + f_sdbm_num_ip_services_in_bat;
    }
#endif /* FEATURE_HYBRID_SERVICE_LIST*/

    for(counter = start_index; counter < end_index; counter++)
    {
        (bat_service+counter)->serv_status &= ~SERV_EIT_ENABLED;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_DisableEITScheduleInfo:", " "));

    return status;
}

#ifdef FEATURE_HYBRID_SERVICE_LIST

/*Method returns the start index and end_index of IP logical BAT table(BAT service data array)
if FEATURE_HYBRID_SERVICE_LIST is defined. And also it returns STATUS error when start &
end index values are same i.e. when the IP logical BAT table doesn't contain any IP services.*/
STATUS SDBMBATDB_GetStartAndEndIndex(USHORT *start_index, USHORT *end_index)
{
    STATUS status = OK;

    if ((start_index != NULL) && (end_index != NULL))
    {
        /*This condition is for case when there is no SAT service then loop should go on for IP
        services i.e. when start index reaches to f_num_sat_services_in_bat then loop should go
        on for for rest of the services (for IP).*/
        if (*start_index == f_sdbm_num_sat_services_in_bat)
        {
            /*Assign the counter value to the first elememt of the IP logical table*/
            *start_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES;
            /*Assign the end_index value to the num of ip services value*/
            *end_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES
                + f_sdbm_num_ip_services_in_bat;
            /*This condition is for case when there is no IP service then loop should be break. as
            all the sat services are already processed.*/
            if (*start_index == *end_index)
            {
                status = ERROR;
            }
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"SDBMBATDB_GetStartAndEndIndex",
                "returned :start_index[%d] end_index[%d] status[%d]",
                *start_index, *end_index, status));
        }
        /*This condition is for case when counter is already reached on last index i.e. all the sat
       service processed expect the last one. So this contion will make loop to run one more time
       and then above condition will handle whether the loop has to go on or not (based on ip
       services availablity)*/
        else if ((*start_index +1  == f_sdbm_num_sat_services_in_bat) &&
            (f_sdbm_num_ip_services_in_bat > 0))
        {
            *end_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES  + f_sdbm_num_ip_services_in_bat;
        }
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"SDBMBATDB_GetStartAndEndIndex",
            "one of the in out param is NULL"));
    }

    return status;
}

#endif /* FEATURE_HYBRID_SERVICE_LIST*/


#ifdef FEATURE_EPG_COLOURING

STATUS SDBMBATDB_GetServiceInfoExtn(DVB_SERVICE_INFO_EXTN *service_info_extn,
        USHORT service_id)
{
    STATUS status = ERROR;
    USHORT svc_index = 0;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_GetServiceInfoExtn:", " "));

    for(svc_index = 0; svc_index < EPGE_DVBSIM_MAX_NUM_SERVICES; svc_index++)
    {
        /* find that matching bit from f_region_data_block
           and return in service_info_extn */
        if(service_id == f_serv_info_extn[svc_index].service_id)
        {
            service_info_extn->service_id = f_serv_info_extn[svc_index].service_id;
            service_info_extn->ca_desc_bits = f_serv_info_extn[svc_index].ca_desc_bits;
            service_info_extn->service_enabled = f_serv_info_extn[svc_index].service_enabled;
            status = OK;
            break;
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_GetServiceInfoExtn:",
        "status = %d",status));

    return status;
}

STATUS SDBMBATDB_UpdateServiceEnabledData(void)
{
    TABLE_TYPE table_id = SDT;
    STATUS status = ERROR;
    DESC_INPUT_DATA desc_input = {0};
    UBYTE info_buffer[MAX_CA_ASSC_DESC_LENGTH] = {0};
    USHORT info_buffer_length = MAX_CA_ASSC_DESC_LENGTH;
    USHORT tmp_byte_pos = 0;
    USHORT tmp_bit_pos = 0;
    USHORT svc_index = 0;
    USHORT byte_count = 0;
    UBYTE bit_loop_length = 0;
    USHORT svc_enable_bit_pos = 0;
    USHORT end_index = f_sdbm_num_services_in_bat;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_UpdateServiceEnabledData:", " "));

    for (svc_index = 0; svc_index < end_index; svc_index++)
    {

#ifdef FEATURE_HYBRID_SERVICE_LIST

        status = SDBMBATDB_GetStartAndEndIndex(&svc_index, &end_index);
        if (status != OK)
        {
            break;
        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

        f_serv_info_extn[svc_index].service_id =
            f_sdbm_bat_service_info[svc_index].serv_ref.service_id;
        f_serv_info_extn[svc_index].service_enabled = TRUE;

        desc_input.type.service_ref = &(f_sdbm_bat_service_info[svc_index].serv_ref);
        desc_input.tag              = LOCATOR_TYPE_DVB_SERVICE;
        info_buffer_length          = MAX_CA_ASSC_DESC_LENGTH;

        status = APIGetDescriptor(CA_DESCRIPTOR_TAG, table_id, (ULONG)PRIV_DESCRIPTOR,
                                  desc_input, info_buffer, &info_buffer_length);

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_UpdateServiceEnabledData:", "APIGetDescriptor() for Desc Tag " \
            "CA_DESCRIPTOR_TAG in SDT returned status [%d], and info_buffer_length [%d] ",
            status, info_buffer_length));

        if (OK == status)
        {
            /* Mask 0x1F is hardcoded, as it is just used for parsing. */
            bit_loop_length = (info_buffer[0] & 0x1F);

            if (bit_loop_length >= info_buffer_length)
            {
               bit_loop_length = info_buffer_length - 1;
            }
            if (bit_loop_length % 2)
            {
               bit_loop_length--;

                SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "SDBMBATDB_UpdateServiceEnabledData:",
                    "ERROR: H/E Error: bit_loop_length is an Odd number."));
            }

            for (byte_count = 0; byte_count < bit_loop_length; byte_count += 2)
            {
                svc_enable_bit_pos = (((info_buffer[byte_count+1] & 0x03) << 8) |
                    (info_buffer[byte_count+2]));

                /*  CA Association Descriptor holds svc_enable_bit_pos in 10 bits.
                    But, currently only 255 bits are used from area B of Smartcard. */
                tmp_byte_pos = svc_enable_bit_pos / 8;
                tmp_bit_pos = svc_enable_bit_pos % 8;

                f_serv_info_extn[svc_index].service_enabled =
                    ((SDBMCONFIG_GetByteFromRegionDataBlock(tmp_byte_pos) >>
                        tmp_bit_pos) & 0x01);

                if (f_serv_info_extn[svc_index].service_enabled)
                {
                    /* TO DO: ca_desc_bits has to be updated to USHORT.*/
                    f_serv_info_extn[svc_index].ca_desc_bits = (UBYTE)svc_enable_bit_pos;
                    break;
                }
            }
        }
        else
        {
            SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "SDBMBATDB_UpdateServiceEnabledData:",
                "ERROR:SDBMBATDB_UpdateServiceEnabledData: APIGetDescriptor() "));
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_UpdateServiceEnabledData:", "returned with status [%d]", status));

    return status;
}

#endif /* FEATURE_EPG_COLOURING */

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
STATUS SDBMBATDB_IsSeviceSkipped(_in_ SERVICE_REF *serv_ref, _out_ BOOLEAN *is_skipped)
{
	STATUS status = ERROR;
	DESC_INPUT_DATA desc_input = {0};
	UBYTE info_buffer[MAX_CA_ASSC_DESC_LENGTH] = {0};
	USHORT info_buffer_length = MAX_CA_ASSC_DESC_LENGTH;
	USHORT tmp_byte_pos = 0;
	USHORT tmp_bit_pos = 0;
	USHORT byte_count = 0;
	UBYTE bit_loop_length = 0;
	USHORT serv_skip_bit_pos = 0;

	desc_input.type.service_ref = serv_ref;
	desc_input.tag		      = LOCATOR_TYPE_DVB_SERVICE;
	info_buffer_length		      = MAX_CA_ASSC_DESC_LENGTH;

	status = APIGetDescriptor(CA_DESCRIPTOR_TAG, SDT, (ULONG)PRIV_DESCRIPTOR,
								 desc_input, info_buffer, &info_buffer_length);

	SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
		   "SDBMBATDB_IsSeviceSkipped:", "APIGetDescriptor() for Desc Tag " \
		   "CA_DESCRIPTOR_TAG in SDT returned status [%d], and info_buffer_length [%d] ",
		   status, info_buffer_length));

	*is_skipped = FALSE;
	if (OK == status)
	{
		/* Mask 0x1F is hardcoded, as it is just used for parsing. */
		bit_loop_length = (info_buffer[0] & 0x1F);
		if (bit_loop_length >= info_buffer_length)
		{
	     		bit_loop_length = info_buffer_length - 1;
		}
		if (bit_loop_length % 2)
		{
	   		bit_loop_length--;
	 		SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
	            		"SDBMBATDB_IsSeviceSkipped:",
	            		"ERROR: H/E Error: bit_loop_length is an Odd number."));
		}

		for (byte_count = 0; byte_count < bit_loop_length; byte_count += 2)
		{
			serv_skip_bit_pos = (((info_buffer[byte_count+1] & 0x03) << NUM_OF_BITS_IN_BYTE) |
	            				(info_buffer[byte_count+2]));

	        	/*  CA Association Descriptor holds serv_skip_bit_pos in 16 bits.
	            		But, currently only 255 bits are used from personal area of Smartcard. */
	        	tmp_byte_pos = serv_skip_bit_pos / NUM_OF_BITS_IN_BYTE;
	        	tmp_bit_pos = serv_skip_bit_pos % NUM_OF_BITS_IN_BYTE;	
			
	        	*is_skipped = ((SDBMCONFIG_GetByteFromRegionDataBlock(tmp_byte_pos) >> tmp_bit_pos) & 0x01);

	        	if (TRUE == *is_skipped)
	        	{
	           		break;
	        	}
	    	}
	}
	else
	{
	    SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
	        "SDBMBATDB_IsSeviceSkipped:",
	        "ERROR:APIGetDescriptor() "));
	}
	SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
		   "SDBMBATDB_IsSeviceSkipped:", "returned with status [%d]", status));
	return status;
}

void SDBMBATDB_UpdateSkipChannelList(void)
{
	USHORT  bat_index   = 0;
	USHORT  start_skip_index     = 0;
	SERVICE_REF serv_ref;    
	BOOLEAN is_skip_channel = FALSE;
	BOOLEAN is_start_skip_index_updated = FALSE;

	SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_UpdateSkipChannelList:", " "));

	if (TRUE == SDBMCONFIG_IsCachedRegionBlockDataValid())
	{
		while (bat_index <  f_sdbm_num_services_in_bat)
		{
		     serv_ref = f_sdbm_bat_service_info[bat_index].serv_ref;
		     SDBMBATDB_IsSeviceSkipped(&serv_ref,&is_skip_channel); 

		     if (TRUE == is_skip_channel)
		     {
		     	    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
	            			"SDBMBATDB_UpdateSkipChannelList:", "Channel [%d] is skipped ", serv_ref.service_id));
		 	/* Reset the SKip Services in BAT */
		 	    memset((void*)&f_sdbm_bat_service_info[bat_index], 0, sizeof(BAT_SERVICE_INFO));
		      /* Initialise the pseudo channel num with SERV_NULL_PSEUDO */
			    f_sdbm_bat_service_info[bat_index].pseudo_ch = SERV_NULL_PSEUDO;
	                 f_sdbm_bat_service_info[bat_index].serv_ref = NULL_SERVICE;
				
			    if (FALSE == is_start_skip_index_updated)
			    {
			        start_skip_index = bat_index;
			        is_start_skip_index_updated = TRUE;
			    }		
		      }
		      bat_index++;
		 }

		/* If the flag is TRUE, it indicates that atleast one service is skipped and reshuffling of the Service List is required */
		 if (TRUE == is_start_skip_index_updated)
		 {
		      DeFragmentBATServiceList(start_skip_index);	
		 }
	}
	else
	{
		SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        		"SDBMBATDB_UpdateSkipChannelList:", " Nothing in the Region Block cache to update the Skip Channel List"));
	}
		
}

void SDBMBATDB_TriggerBATUpdate(void* payload)
{
	PL_APP_NEW_BAT_SUB_TABLE app_bat_payload = {0};
	BOOLEAN notify = FALSE;

	SDBMBATDB_ProcessNewBAT(payload, &app_bat_payload, &notify);
	/* This flag is forcefully set to changed as the master list might be 
	   same as cached list initially which would get updated with Skip Channels later */
	app_bat_payload.is_bat_changed = TRUE;

	if (TRUE == notify)
	{
		SDBMEVENT_NotifySIUpdate(EV_NEW_BAT_SUB_TABLE, &app_bat_payload);
	}
}
#endif

void SDBMBATDB_HandleSkipChannelUpdate (BOOLEAN is_notify)
{
    USHORT bat_index = 0;

    for (bat_index = 0; bat_index < f_sdbm_num_services_in_bat; bat_index++)
    {
        if(f_bat_service_info[bat_index].bat_service_status == BAT_SERVICE_STATUS_SKIPPED)
        {
            f_bat_service_info[bat_index].bat_service_status = BAT_SERVICE_STATUS_FOUND;
        }
        f_bat_service_info[bat_index].serv_auth_mask = 0;
    }
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
    f_skip_channels_list_ready = FALSE;
    f_skip_channels_filter_mask = 0;
#endif
    if(is_notify == TRUE)
    {
        SDBMBATDB_EnableAllEITScheduleInfo();
        SDBMINIT_NotifyClient(INVALID_SDBM_CLIENT_HANDLE, EVENT_SDBM_SKIP_CHANNEL_UPDATED, NULL);
    }
}

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
static void SkipChannelStandbyTimerExpiryCallback(_in_ ULONG timer_id, _in_ TAG user_data)
{
    OPERATING_MODES current_mode = NORMAL_MODE;
    if (f_skip_channel_standby_timer_id == timer_id)
    {
       f_skip_channel_standby_timer_id = INVALID_TIMER_ID;
       APIGetSTBOperatingMode(&current_mode);

        if (current_mode == STANDBY_MODE)
        {
           SDBMHELPERS_ResetSkipChannelLinkageListCache();
           SDBMBATDB_HandleSkipChannelUpdate(TRUE);
        }
     }
}
static void StartSkipChannelStandbyTimer(void)
{
    if (f_skip_channel_standby_timer_id != INVALID_TIMER_ID)
    {
       APIClearTimerCallback(f_skip_channel_standby_timer_id);
    }
    APISetTimerCallback(SKIP_CHANNEL_TIMER_DELAY, NULL, SkipChannelStandbyTimerExpiryCallback,&f_skip_channel_standby_timer_id);
}

void SDBMBATDB_UpdateSkipChannelsBySubscriptionStatus(SDBM_SKIP_CH_UPDATE_REASON reason)
{
    BOOLEAN is_update = FALSE;
    BOOLEAN is_notify = TRUE;

    if(f_skip_channels_filter_mask & DVB_SERVICE_FILTER_MASK_SUBSCRIPTION_FLAG)
    {
        if(reason == SDBM_SKIP_CH_UPDATE_REASON_SUBSCRIPTION_DATA_CHANGE)
        {
            is_update = TRUE;
        }
    }
    if(f_skip_channels_filter_mask & DVB_SERVICE_FILTER_EXCLUSION_MASK)
    {
        if(reason == SDBM_SKIP_CH_UPDATE_REASON_ALL_SDT)
        {
            SDBMHELPERS_ResetSkipChannelLinkageListCache();
        } 

        if(reason == SDBM_SKIP_CH_UPDATE_REASON_STANDBY)
        {
            StartSkipChannelStandbyTimer();
        }
        else
        {
            is_update = TRUE;
        }
    }

    if(reason == SDBM_SKIP_CH_UPDATE_REASON_CARD_BIT_CHANGE)
    {
        SDBMHELPERS_ResetSkipChannelLinkageListCache();
        is_update = TRUE;
    }

    if(reason == SDBM_SKIP_CH_UPDATE_REASON_BAT_UPDATE)
    {
        SDBMHELPERS_ResetSkipChannelLinkageListCache();
        is_update = TRUE;
        is_notify = FALSE;
    }

    if(is_update == TRUE)
    {
        SDBMBATDB_HandleSkipChannelUpdate(is_notify);
    }
}
#endif
STATUS SDBMBATDB_ProcessNITSignFailed (void *payload,
        PL_APP_NEW_NIT_SUB_TABLE *app_nit_payload, BOOLEAN *notify)
{
    STATUS status = OK;
    PL_NEW_NIT_SUB_TABLE *nit_table  = NULL;

    if (payload == NULL )
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_ProcessNITSignFailed:", "Invalid payload"));
        return ERROR;
    }

    if (CLIENT_IsSignedNITEnable())
    {
        nit_table = (PL_NEW_NIT_SUB_TABLE *)payload;

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_ProcessNITSignFailed:", "EV_NIT_SUB_TABLE_SIGN_FAILED[%d]",
                nit_table->network_id));

        f_sdbm_nit_authorization_status.nit_authorization_status =
            UNAUTHORIZED_SI_TABLE;
        f_sdbm_nit_authorization_status.unauthorized_nit_payload.network_id =
            nit_table->network_id;

        /* Notify NIT status to client */
        app_nit_payload->network_id = nit_table->network_id;
        *notify = TRUE;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_ProcessNITSignFailed:", "status[%d]",status));

    return status;
}

STATUS SDBMBATDB_ProcessNewBAT (void* payload,
        PL_APP_NEW_BAT_SUB_TABLE *app_bat_payload, BOOLEAN *notify)
{
    STATUS status = OK;
    USHORT bouquet_id = 0;
    PL_NEW_BAT_SUB_TABLE* bat_payload = NULL;
    BOOLEAN table_load_status = FALSE;

    if (payload == NULL )
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_ProcessNewBAT:", "Invalid payload"));

        return ERROR;
    }

    bat_payload = (PL_NEW_BAT_SUB_TABLE*)payload;
    bouquet_id = SDBMCONFIG_GetBouquetId();

    if ((CLIENT_IsOpenBATFilteringEnabled() == TRUE) && (bouquet_id != bat_payload->bouquet_id))
    {
        SDBM_API_SetConfigParams(SDBM_COMMIT_PARAMS_BOUQUET_ID, (void *)(&bat_payload->bouquet_id));
        bouquet_id = bat_payload->bouquet_id;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewBAT:",
        "bouquet_id[%d]",bouquet_id));

#ifdef WIN32 /*For simulator */
    bat_payload->bouquet_id = bouquet_id;
#endif

#ifdef FEATURE_HYBRID_SERVICE_LIST
    if ((bat_payload->bouquet_id == bouquet_id) ||
        (bat_payload->bouquet_id == bouquet_id  +
        (GetBouquetOffsetForHybrid())))
#else
    if (bat_payload->bouquet_id == bouquet_id)
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
    {
        /* Check the table processing is enabled*/
        if (SDBMCONFIG_IsTableProcessingAllowed() == TRUE)
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBATDB_ProcessNewBAT:",
                "EV_NEW_BAT_SUB_TABLE Process NEW BAT Talbe"));

            if ((CLIENT_IsSignedNITEnable() == FALSE) ||
                (f_sdbm_nit_authorization_status.nit_authorization_status ==
                 AUTHORIZED_SI_TABLE))
            {
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "SDBMBATDB_ProcessNewBAT:", "authorized nit has collected"));
                table_load_status = TRUE;
                SDBMCONFIG_SetSITableLoadStatus(TRUE, SDBM_SI_TABLE_INDEX_BAT);
            }
            else if (CLIENT_IsSignedNITEnable() == TRUE)
            {
                /*
                * when "NIT authorization status" set as invalid,
                * if STB receive the new bat sub table notification,
                * we should not build the service list at this moment.
                * But have to rebuild the service list when the
                * "nit_authorization_status" flag become as valid. */
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "SDBMBATDB_ProcessNewBAT:", "authorized nit was not collected"));

                f_sdbm_bat_acquired = TRUE;
            }

            if (TRUE == table_load_status)
            {
                if (TRUE == f_is_bat_info_needs_to_flush)
                {
                    /* We should avoid shadow copy processing for this use case. So it is required
                    to set f_is_bat_update_received_on_bootup with FALSE. */
                    f_is_bat_update_received_on_bootup = FALSE;

                    /*Reseting the cache which decides whether BAT needs to be fulsh or not*/
                    f_is_bat_info_needs_to_flush = FALSE;

                    /* Clearing the cache (bat service array) */
                    InitServiceInfoGlobals();
                }

                app_bat_payload->bouquet_id = bat_payload->bouquet_id;
                status = EnableBatServiceData(app_bat_payload, BAT);

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "SDBMBATDB_ProcessNewBAT:", "status[%d]", status));

                if (status == OK)
                {
                    *notify = TRUE;
                    /* Update the bat service info during bat update */
                    UpdateBatServiceInfo(app_bat_payload);
                }
                else
                {
                    SDBMCONFIG_SetSITableLoadStatus(FALSE, SDBM_SI_TABLE_INDEX_BAT);
                }
            }
        }
        else
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewBAT:",
                "New Table processing is locked"));
        }
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewBAT:",
            "Invalid bouquetid[%d]",bat_payload->bouquet_id));

        status = ERROR;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewBAT:",
        "status[%d]",status));

    return status;
}

STATUS SDBMBATDB_ProcessNewNIT (void *payload,
        PL_APP_NEW_NIT_SUB_TABLE *app_nit_payload, BOOLEAN *notify)
{
    STATUS status = ERROR;
    PL_NEW_NIT_SUB_TABLE *nit_payload = {0};
    USHORT network_id = 0;
    USHORT test_network_id = 0;
    USHORT *broadcaster_network_ids = NULL;
    UBYTE no_of_network_ids = 0;
    UBYTE count = 0;

    if (payload == NULL )
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewNIT:",
            "Invalid payload"));

        return ERROR;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewNIT:",
        "EV_NEW_SDT_SUB_TABLE:EV_NEW_NIT_SUB_TABLE "));

    nit_payload = (PL_NEW_NIT_SUB_TABLE*)payload;

    network_id = SDBMCONFIG_GetNetworkId();
    status = CLIENT_GetTestNetworkId(&test_network_id);

    if ((status == OK) && (nit_payload->network_id == test_network_id))
    {
        /* Since the NIT is matching with the test Network the
         * broadcaster NIT stored in NVRAM should be changed to
         * test network ID which is done in apptask */
        if (network_id != test_network_id)
        {
            network_id = test_network_id;
        }

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewNIT:",
            "test_network_id [%d]",network_id));
    }
    else if (OK == CLIENT_GetBroadcasterNetworkIdList(&broadcaster_network_ids, &no_of_network_ids))
    {
        for (count = 0; count < no_of_network_ids; count++)
        {
            if (broadcaster_network_ids[count] == nit_payload->network_id)
            {
                /*
                 * ULive00954926 - Since the NIT is matching with the Broadcaster NIT,
                 * the Test Network Id stored in NVRAM should be changed to Broadcaster
                 * Network Id.
                 */
                if (network_id != broadcaster_network_ids[count])
                {
                    network_id = broadcaster_network_ids[count];
                	break;
            	}
        		SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewNIT:",
            		"broadcaster_network_id [%d]",network_id));
    		}
        }
    }

#ifdef WIN32
    nit_payload->network_id = network_id;
#endif

    if ((nit_payload->network_id == network_id || network_id == 0) &&
        (nit_payload->network_id != NIT_OTHER_NETWORK_ID))
    {
        if ((SDBMCONFIG_IsTableProcessingAllowed() == TRUE) &&
            (CLIENT_IsSignedNITEnable() == TRUE))
        {
                f_sdbm_nit_authorization_status.nit_authorization_status
                    = AUTHORIZED_SI_TABLE;
                if ((f_sdbm_bat_acquired == TRUE) && (CLIENT_IsOpenBATFilteringEnabled() == FALSE))
                {
                    app_nit_payload->enable_bouquet = TRUE;
                    f_sdbm_bat_acquired = FALSE;
                }
        }

        app_nit_payload->network_id = network_id;
        f_sdbm_nit_table_network_id = network_id;
        *notify = TRUE;
        status = OK;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewNIT:",
        "status[%d]",status));

    return status;
}

STATUS SDBMBATDB_ProcessNewSDT (void* payload,
        PL_APP_NEW_SDT_SUB_TABLE *app_sdt_payload, BOOLEAN *notify)
{
	STATUS status = OK;
	PL_NEW_SDT_SUB_TABLE *sdt_table = NULL;

#ifdef SDT_ONLY_ACCESS
	PL_APP_NEW_BAT_SUB_TABLE* bat_table = &app_sdt_payload->sdt_only_payload;
#endif /*SDT_ONLY_ACCESS*/

	if (payload == NULL )
	{
	    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewSDT:",
	        "Invalid payload"));
	    return ERROR;
	}

	SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewSDT:",
	    " EV_NEW_SDT_SUB_TABLE "));

	sdt_table = (PL_NEW_SDT_SUB_TABLE *)payload;

	if (SDBMCONFIG_IsTableProcessingAllowed() == TRUE)
	{

#ifdef SDT_ONLY_ACCESS
		bat_table->bouquet_id = SDBMCONFIG_GetBouquetId();
		/*In case of the hybrid box, call is made only once that's
		with card bouquet id*/
		status = EnableBatServiceData(bat_table, SDT);
		if (status == OK)
		{
		    UpdateBatServiceInfo(bat_table);
		}
#endif

#ifdef FEATURE_EPG_COLOURING

		SDBMBATDB_UpdateServiceEnabledData();
#endif
        	app_sdt_payload->original_network_id = sdt_table->original_network_id;
        	app_sdt_payload->transport_stream_id = sdt_table->transport_stream_id;
        	app_sdt_payload->is_sdta = sdt_table->is_sdta;
		*notify = TRUE;

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
		SDBMBATDB_UpdateSkipChannelList();
#endif

	}

SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewSDT:",
    "status [%d]",status));

return status;
}

STATUS SDBMBATDB_ProcessNewEITREF (void* payload,
        PL_APP_NEW_EIT_REF_SUB_TABLE *app_eitref_payload,
        BOOLEAN *notify)
{
    STATUS status = OK;
    USHORT serv_index = 0;
    BOOLEAN enabled = FALSE;
    LOCATOR serv_loc = {0};
    PL_NEW_EIT_REF_SUB_TABLE *ref_table  = NULL;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewEITREF:",
        "EV_NEW_EIT_REF_SUB_TABLE"));

    if (payload == NULL )
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewEITREF:",
            "Invalid payload"));

        return ERROR;
    }

    if(SDBMCONFIG_IsTableProcessingAllowed() == TRUE)
    {
        ref_table = (PL_NEW_EIT_REF_SUB_TABLE *)payload;
        serv_loc.loc.srv_ref = ref_table->service;

        SDBMBATDB_IsServiceRefIsInDb(&serv_loc, &enabled, &serv_index);

        if (enabled)
        {
            if (f_sdbm_bat_service_info[serv_index].serv_status & SERV_EIT_ENABLED)
            {
                f_sdbm_bat_service_info[serv_index].serv_status |= SERV_EIT_TABLE1_LOADED;
            }
        }

        app_eitref_payload->service = ref_table->service;
        *notify = TRUE;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewEITREF:",
        "status [%d]",status));

    return status;
}

STATUS SDBMBATDB_ProcessNewEITSCH (void* payload,
        PL_APP_NEW_EIT_SCH_SUB_TABLE *app_eitsch_payload,
        BOOLEAN *notify)
{
    STATUS status = OK;
    USHORT  serv_index = 0;
    BOOLEAN enabled = FALSE;
    LOCATOR serv_loc = {0};
    EIT_SCHED_DAYS num_sch_days = DAYS_0_3;
    PL_NEW_EIT_SCH_SUB_TABLE *sch_table  = NULL;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewEITSCH:",
        "EV_NEW_EIT_SCH_SUB_TABLE"));

    if (payload == NULL )
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewEITSCH:",
            "Invalid payload"));

        return ERROR;
    }

    if (SDBMCONFIG_IsTableProcessingAllowed() == TRUE)
    {
        sch_table = (PL_NEW_EIT_SCH_SUB_TABLE *)payload;
        serv_loc.loc.srv_ref = sch_table->service;
        num_sch_days = sch_table->days;

        SDBMBATDB_IsServiceRefIsInDb(&serv_loc, &enabled, &serv_index);

        if (enabled)
        {
            if (f_sdbm_bat_service_info[serv_index].serv_status & SERV_EIT_ENABLED)
            {
                if (num_sch_days == DAYS_0_3 )
                {
                    f_sdbm_bat_service_info[serv_index].serv_status |= SERV_EIT_TABLE1_LOADED;
                }
                else if (num_sch_days == DAYS_4_7 )
                {
                    f_sdbm_bat_service_info[serv_index].serv_status |= SERV_EIT_TABLE2_LOADED;
                }
            }
        }

        /** Event Notify to all clients **/
        app_eitsch_payload->days = sch_table->days;
        app_eitsch_payload->service = sch_table->service;
        *notify = TRUE;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewEITSCH:",
        "status[%d]", status));

    return status;
}

STATUS SDBMBATDB_SyncSITableProcess(SDBM_CLIENT_HANDLE handle, ULONG table_id,
    BOOLEAN is_sync_required)
{
    STATUS status = ERROR;
#ifdef SDT_ONLY_ACCESS
    PL_APP_NEW_SDT_SUB_TABLE app_sdt_payload = {{0}};
#endif /* SDT_ONLY_ACCESS */

    switch (table_id)
    {
        case SDBM_SI_TABLE_INDEX_SDT:
        {

#ifdef SDT_ONLY_ACCESS
            if (is_sync_required == TRUE)
            {
                status = CopyAndDestroyShadowMemory();
                status |= HandleBATUpdated(handle, &f_previous_bat_payload);
                memcpy((void*)&app_sdt_payload.sdt_only_payload, (void*)&f_previous_bat_payload,
                        sizeof(PL_APP_NEW_BAT_SUB_TABLE));
                /* Notify to all client */
                status |= SDBMINIT_NotifyClient(handle,
                    EVENT_SDBM_SDT_UPDATED, (void*)&app_sdt_payload);
            }
            else
            {
                /* If sync is false, post processing of si table will not be done
                only shadow buffer will be freed */
                status = DestroyShadowMemory();
            }

#endif /* SDT_ONLY_ACCESS */
            break;
        }
        case SDBM_SI_TABLE_INDEX_BAT:
        {
            if (is_sync_required == TRUE)
            {
                status = CopyAndDestroyShadowMemory();
                status |= HandleBATUpdated(handle, &f_previous_bat_payload);
                /* Notify to all client */
                status |= SDBMINIT_NotifyClient(handle,
                    EVENT_SDBM_BAT_UPDATED, (void*)&f_previous_bat_payload);

            }
            else
            {
                /* If sync is false, post processing of si table will not be done
                only shadow buffer will be freed */
                status = DestroyShadowMemory();
            }

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "HandleBATUpdated: ", "status[%d]", status));
            break;
        }
        default:
            break;
    }

#ifdef SDBM_ENABLE_BAT_INFO_DBG
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "\n After HandleBATProcessed:", "Bat info"));
    PrintBatInfo();
#endif /*SDBM_ENABLE_BAT_INFO_DBG*/

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_UpdateSITableProcess:",
        "status[%d]", status));

    return status;
}

BOOLEAN SDBMBATDB_ProcessService ( SERVICE_REF *service_ref,
                        SERVICE_TYPE service_type,
                        SERVICE_CHANNEL_NUM pseudo_ch,
                        EPG_SERVICE_LIST_FILTER *filter,
                        BOOLEAN *is_first_radio_service,
                        LIST_SORT_CRITERIA *criteria,
                        USHORT *genre_order)
{
    BOOLEAN add_to_filtered_list = TRUE ;
    USHORT hidden_ch = 0 ;
    STATUS status = ERROR ;
    ULONG svc_type_mask = SERV_TYPE_MASK_UNKNOWN ;
    DVB_SERVICE_FILTER_MASK svc_filter_mask = DVB_SERVICE_FILTER_MASK_NONE ;
    USHORT nw_id_indx = 0;
    BOOLEAN is_home_ts = FALSE;
    LOCATOR srv_loc = {0};
    BOOLEAN ch_found = FALSE;
    USHORT srv_index = 0;
    SERV_INFO serv_info = {0};
    BOOLEAN is_rc = FALSE;
    USHORT exclusionCriteriMask = EXCLUSION_FILTER_MASK_USER_LIST_NO;
#ifdef FEATURE_EPG_COLOURING
    DVB_SERVICE_INFO_EXTN  service_info_extn    = { 0 };
#endif /*FEATURE_EPG_COLOURING */

    svc_filter_mask = filter->filter_mask;

    if(add_to_filtered_list == TRUE)
    {
        if((svc_filter_mask & DVB_SERVICE_FILTER_EXCLUSION_MASK) ==
            DVB_SERVICE_FILTER_EXCLUSION_MASK)
        {
             add_to_filtered_list = SDBMHELPERS_ProcessExclusionCriteria (
                *service_ref,pseudo_ch,&(filter->service_exclusion_crieteria));
             exclusionCriteriMask = filter->service_exclusion_crieteria.exclusionCriteriMask;
             if((add_to_filtered_list == FALSE) &&
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
                (((exclusionCriteriMask & EXCLUSION_FILTER_MASK_AUTHORIZED_SIMULCAST_SERVICE) == EXCLUSION_FILTER_MASK_AUTHORIZED_SIMULCAST_SERVICE) ||
#endif
                ((exclusionCriteriMask & EXCLUSION_FILTER_MASK_TRANSPORTSTREAM) == EXCLUSION_FILTER_MASK_TRANSPORTSTREAM))
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
                )
#endif
             {
                 f_is_channel_skipped = TRUE;
             }

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBATDB_ProcessService: ",
                " service_exclusion_crieteria is_add_to_list[%d]",
                add_to_filtered_list));
        }
    }

    if(add_to_filtered_list == TRUE)
    {
        if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_START_CHANNEL) ==
         DVB_SERVICE_FILTER_MASK_START_CHANNEL)
        {
            add_to_filtered_list = SDBMHELPERS_ProcessStartChannelNumber (
                (ULONG)(pseudo_ch),filter->start_chan_num);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBATDB_ProcessService: ",
                "DVBSIM_ProcessStartChannelNumber: is_add_to_list[%d]",
                add_to_filtered_list));
        }
    }

    if(add_to_filtered_list == TRUE)
    {
        if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_END_CHANNEL) ==
         DVB_SERVICE_FILTER_MASK_END_CHANNEL)
        {
            add_to_filtered_list = SDBMHELPERS_ProcessEndChannelNumber (
                (ULONG)(pseudo_ch),filter->end_chan_num);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBATDB_ProcessService: ",
                "DVBSIM_ProcessEndChannelNumber: is_add_to_list[%d]",
                add_to_filtered_list));
        }
    }
    if(add_to_filtered_list == TRUE)
    {
        if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_EPG_INFO ) ==
        DVB_SERVICE_FILTER_MASK_EPG_INFO )
        {
            add_to_filtered_list = ProcessEPGInfo(*service_ref, filter->epg_info_bits);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBATDB_ProcessService: ", "ProcessEPGInfo: is_add_to_list[%d]",
            add_to_filtered_list));
        }
    }
    if(add_to_filtered_list == TRUE)
    {
        if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_TYPE) ==
            DVB_SERVICE_FILTER_MASK_SERVICE_TYPE )
        {
            svc_type_mask = SDBMHELPERS_ServTypeMaskFromServType(service_type);
            if((filter->serv_type_mask & svc_type_mask) != svc_type_mask)
            {
                add_to_filtered_list    = FALSE;

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "SDBMBATDB_ProcessService: ",
                    "SDBMHELPERS_ServTypeMaskFromServType: is_add_to_list[%d]",
                    add_to_filtered_list));
            }
        }
    }
    if(add_to_filtered_list == TRUE)
    {
        if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_CA_TYPE) ==
            DVB_SERVICE_FILTER_MASK_CA_TYPE)
        {
            /* Get the Free CA Mode of the service from SDT */
            status = APIServiceInfo((const SERVICE_REF *)service_ref, &serv_info);
            if (status == OK)
            {
                add_to_filtered_list = SDBMHELPERS_ProcessServiceCAType(filter->ca_type_mask, serv_info.free_ca_mode);
            }

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBATDB_ProcessService: ",
                "SDBMHELPERS_ProcessServiceCAType:Free CA Mode is %d, is_add_to_list[%d]",serv_info.free_ca_mode,
                add_to_filtered_list));
        }
    }

    if(add_to_filtered_list == TRUE)
    {
        if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY) ==
            DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY)
        {
            if(0 != filter->service_genre_info.genre_list[0])
            {
                if (criteria->type == LIST_SORT_TYPE_GENRE)
                {
                    add_to_filtered_list = SDBMHELPERS_ProcessServiceGenreOrder (
                        *service_ref, &(filter->service_genre_info),genre_order);

                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "SDBMBATDB_ProcessService: ",
                        "SDBMHELPERS_ProcessServiceGenre: is_add_to_list[%d]",
                        add_to_filtered_list));
                }
                else
                {
                    add_to_filtered_list = SDBMHELPERS_ProcessServiceGenre (
                        *service_ref, &(filter->service_genre_info));

                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "SDBMBATDB_ProcessService: ",
                        "SDBMHELPERS_ProcessServiceGenre: is_add_to_list[%d]",
                        add_to_filtered_list));
                }
            }
        }
    }

    if(add_to_filtered_list == TRUE)
    {
        if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_RADIO_GROUP) ==
            DVB_SERVICE_FILTER_MASK_RADIO_GROUP)
        {
            add_to_filtered_list = SDBMHELPERS_ProcessRadioGrouping (
                service_type,is_first_radio_service);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBATDB_ProcessService: ",
                "SDBMHELPERS_ProcessRadioGrouping: is_add_to_list[%d]",
                add_to_filtered_list));
        }
    }

    if (add_to_filtered_list == TRUE)
    {
        if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_EIT_INFO) ==
            DVB_SERVICE_FILTER_MASK_EIT_INFO)
        {
            /* Get the Service Info from SDT */
            status = APIServiceInfo((const SERVICE_REF *)service_ref, &serv_info);
            if (status == OK)
            {
                add_to_filtered_list = SDBMHELPERS_ProcessEITInfo (filter->eit_info, &serv_info);

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "SDBMBATDB_ProcessService: ",
                    "SDBMHELPERS_ProcessEITInfo: is_add_to_list[%d]",
                    add_to_filtered_list));
            }
            else
            {
                /* Filter out the serivce incase of ERROR */
                add_to_filtered_list = FALSE;

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "SDBMBATDB_ProcessService: ",
                    "this service is ignored from the list as APIServiceInfo returns %u",status));
            }
        }
    }

    /* Hidden channel number should not be given to EPG */
    if (add_to_filtered_list == TRUE)
    {
        if (OK == CLIENT_GetBroadcasterHiddenLCN(&hidden_ch))
        {
            if (hidden_ch != 0 && ((pseudo_ch)> hidden_ch))
            {
                add_to_filtered_list = FALSE;

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "SDBMBATDB_ProcessService:",
                    "SDBMCONFIG_GetBroadcasterHiddenLCN: is_add_to_list[%d]",
                    add_to_filtered_list));
            }
        }
    }

    if (add_to_filtered_list == TRUE)
    {
        if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE) ==
            DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE)
        {
            /* loop through the network ids to figure out whether current service belongs to broadcaster */
            for (nw_id_indx = 0; nw_id_indx < filter->nw_id_info.nw_id_list_size; nw_id_indx++)
            {
                if (service_ref->original_network_id == filter->nw_id_info.nw_id_list[nw_id_indx])
                {
                    is_home_ts = TRUE;
                    break;
                }
            }

            if (((TRUE == is_home_ts) && (FALSE == filter->nw_id_info.include_flag)) ||
                ((FALSE == is_home_ts) && (TRUE == filter->nw_id_info.include_flag)))
            {
                add_to_filtered_list = FALSE;
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBATDB_ProcessService: ", "DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE: is_add_to_list[%d]",
                add_to_filtered_list));
            }
        }
    }

    if (add_to_filtered_list == TRUE)
    {
        if ((filter->filter_mask & DVB_SERVICE_FILTER_MASK_STRING_TYPE) ==
            DVB_SERVICE_FILTER_MASK_STRING_TYPE )
        {
            add_to_filtered_list = ProcessSearchString(service_ref,filter);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBATDB_ProcessService: ", "ProcessSearchString: is_add_to_list[%d]",
                add_to_filtered_list));
        }
    }

#ifdef FEATURE_EPG_COLOURING

    if(add_to_filtered_list == TRUE)
    {
        if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_ACCESS_CRITERIA_TYPE) ==
            DVB_SERVICE_FILTER_MASK_ACCESS_CRITERIA_TYPE)
        {
            status = SDBMBATDB_GetServiceInfoExtn( &service_info_extn, service_ref->service_id);

            if(status == OK)
            {
                if(((filter->access_criteria_type == DVB_SERVICE_ACCESS_CRITERIA_TYPE_ENABLE)
                    && (service_info_extn.service_enabled == FALSE)) ||
                   ((filter->access_criteria_type == DVB_SERVICE_ACCESS_CRITERIA_TYPE_DISABLE)
                    && (service_info_extn.service_enabled == TRUE)))
                {
                     add_to_filtered_list = FALSE;
                }
            }

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessService: ",
                "SDBMBATDB_GetServiceInfoExtn: add_to_filtered_list[%d]",add_to_filtered_list));
        }
    }

#endif /*FEATURE_EPG_COLOURING */

    if (add_to_filtered_list == TRUE)
    {
        if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
            == DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
        {
            srv_loc.loc.srv_ref = *service_ref;
            SDBMBATDB_IsServiceRefIsInDb(&srv_loc, &ch_found, &srv_index);
            if (ch_found == TRUE)
            {
                add_to_filtered_list = ProcessDeliveryType(
                    f_bat_service_info[srv_index].hybrid_serv_info.delivery_type, filter->delivery_type_mask);
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessService: ",
                "ProcessDeliveryType: add_to_filtered_list[%d]",add_to_filtered_list));
            }
        }
    }

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
    if (add_to_filtered_list == TRUE)
    {
        if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_RECOMMENDATION_CHANNELS)
            == DVB_SERVICE_FILTER_MASK_RECOMMENDATION_CHANNELS)
        {
            if (g_sdbm_service_owr_rc_clbk != NULL)
            {
                is_rc = g_sdbm_service_owr_rc_clbk(service_ref);
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessService: ",
                "is_rc[%d]",is_rc));
            }
        }
    }
#endif

#if (defined FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS && defined FEATURE_CHANNEL_SUBSCRIPTION)
    if (add_to_filtered_list == TRUE)
    {
        if ((svc_filter_mask & DVB_SERVICE_FILTER_MASK_SUBSCRIPTION_FLAG)
            == DVB_SERVICE_FILTER_MASK_SUBSCRIPTION_FLAG)
        {
            if (g_sdbm_service_castatus_clbk != NULL)
            {
                srv_loc.loc.srv_ref = *service_ref;
                /*if current channels serv auth mask is not update, callback and update else use cached value
                as it is a costly call*/
                if(f_channel_serv_auth_mask == 0)
                {
                    f_channel_serv_auth_mask = g_sdbm_service_castatus_clbk(&srv_loc);
                }
                /* Get the subscription status */
                if(is_rc == FALSE)
                {
                    if ( (f_channel_serv_auth_mask & filter->service_subscription_flags) == f_channel_serv_auth_mask)
                    {
                        add_to_filtered_list = TRUE;
                    }
                    else
                    {
                        add_to_filtered_list = FALSE;
                        f_is_channel_skipped = TRUE;
                    }
                }
                else /*is_rc = TRUE is only if this is a recommendation channel, so serv auth status is overridden*/
                {
                    add_to_filtered_list = TRUE;
                }
            }
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessService: ",
                "is_service_subscribed: add_to_filtered_list[%d]",add_to_filtered_list));
        }
    }
#endif
    if (add_to_filtered_list == TRUE)
    {
        if((svc_filter_mask & DVB_SERVICE_FILTER_MASK_HOME_TRANSPONDER_SERVICE) ==
                DVB_SERVICE_FILTER_MASK_HOME_TRANSPONDER_SERVICE)
        {
            add_to_filtered_list = ProcessMatchTransponderServices(service_ref, filter);
        }
    }

    return add_to_filtered_list;
}

BOOLEAN SDBMBATDB_IsBatReceivedOnBootup(void)
{
    return f_is_bat_update_received_on_bootup;
}

STATUS SDBMBATDB_GetEPGServiceInfoFromServiceLocator(SDBM_CLIENT_HANDLE handle,
    LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    BOOLEAN ch_found = FALSE;
    USHORT srv_index;
    ULONG cache_type = LOCATOR_CACHE_TYPE_DVB_SI;

    if (serv_loc == NULL || serv_info == NULL)
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMBATDB_GetEPGServiceInfoFromServiceLocator: ",
            "Invalid Parameter"));
        return status;
    }

    cache_type = serv_loc->extra_info.cache_info.cache_type;

    if (cache_type == LOCATOR_CACHE_TYPE_DVB_SI && CLIENT_IsBATServicesSubsetOfOtherNetwork() == TRUE)
    {
        /* if BAT is part of other network services then we no need to access BAT module for any service info.
            It should be always from ONS */
        cache_type = serv_loc->extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
    }

    switch (cache_type)
    {
        case LOCATOR_CACHE_TYPE_DVB_SI:
            SDBMBATDB_IsServiceRefIsInDb (serv_loc, &ch_found, &srv_index);

            if (ch_found == TRUE)
            {
                status = SDBMBATDB_GetEPGServiceInfoByIndex (serv_info, srv_index);
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_GetEPGServiceInfoFromServiceLocator: ",
                    " serv_index = %d",srv_index));
            }
            else if(OTHER_NETWORK_SERVICES_STORAGE_TYPE_NONE !=
                CLIENT_GetOtherNetworkServicesStorage())
            {
                serv_loc->extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;

                SDBMONSDB_CheckIfServiceLocatorIsInTable(handle, serv_loc,
                                &srv_index, &ch_found);
                if (ch_found == TRUE)
                {
                    status = SDBMONSDB_GetEPGServiceInfoByIndex(handle, serv_info, srv_index);
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_GetEPGServiceInfoFromServiceLocator: ",
                        " serv_index = %d",srv_index));
                }
            }
            break;

        case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:

            SDBMONSDB_CheckIfServiceLocatorIsInTable(handle, serv_loc,
                            &srv_index, &ch_found);
            if (ch_found == TRUE)
            {
                status = SDBMONSDB_GetEPGServiceInfoByIndex(handle, serv_info, srv_index);
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_GetEPGServiceInfoFromServiceLocator: ",
                "status = %d, serv_index=%d",status,srv_index));
            }
            break;

        default:
            SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "SDBMBATDB_GetEPGServiceInfoFromServiceLocator: ",
                "Locator cache type does not match"));
            break;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_GetEPGServiceInfoFromServiceLocator: ",
        " return status = %d",status));
    return status;

}


STATUS SDBMBATDB_GetServiceRefList( EPG_SERVICE_LIST_FILTER *filter,
     SERVICE_REF *srv_ref, ULONG *num_of_services)
{
    STATUS status = ERROR;
    USHORT bat_index = 0;
    USHORT serv_index = 0;
    USHORT end_index = f_sdbm_num_services_in_bat;
    BOOLEAN add_to_filtered_list = TRUE;
    USHORT srv_ref_list_size = 0;
    BOOLEAN is_first_radio_service = TRUE;
    USHORT order = 0;
    LIST_SORT_CRITERIA  criteria = {0};

#ifdef FEATURE_HYBRID_SERVICE_LIST
    EPG_SERVICE_INFO service_info = {{0}};
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

     SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBATDB_GetServiceRefList:","Entry"));

    if ((filter != NULL) && (srv_ref != NULL) && (num_of_services != NULL))
    {

        for (serv_index = 0; serv_index < end_index; serv_index++)
        {
#ifdef FEATURE_HYBRID_SERVICE_LIST
            status = SDBMBATDB_GetStartAndEndIndex(&serv_index, &end_index);
            if (status != OK)
            {
                break;
            }
            bat_index = serv_index;

            SDBMBATDB_GetEPGServiceInfoByIndex(&service_info,serv_index);

            if (service_info.hybrid_serv_info.delivery_type_mask == HYBRID_SERVICE)
            {
                /*Condition to restrict IP services which are hybrid as well. Because the same
                service(SAT service) is already been processed */
                if (service_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP)
                {
                    continue;
                }
                /*Condition checks whether EIT-PF is availabe for the sevice or not.*/
                if ((f_sdbm_bat_service_info[serv_index].serv_status & SERV_EIT_TABLE1_LOADED) != SERV_EIT_TABLE1_LOADED)
                {
                    bat_index = service_info.hybrid_serv_info.alternate_index;
                }
            }
#else
            bat_index = serv_index;
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

             if (BAT_SERVICE_STATUS_FOUND == f_sdbm_bat_service_info[bat_index].bat_service_status)
            {
                add_to_filtered_list = SDBMBATDB_ProcessService(&(f_sdbm_bat_service_info[bat_index].serv_ref),
                    f_sdbm_bat_service_info[bat_index].serv_type,f_sdbm_bat_service_info[bat_index].pseudo_ch,
                    filter, &is_first_radio_service, &criteria, &order);

                if(add_to_filtered_list == TRUE)
                {
                    srv_ref[srv_ref_list_size] = f_sdbm_bat_service_info[bat_index].serv_ref;
                    srv_ref_list_size++;
                    /* If num of services requested are less than max num of services then this loop
                    can run max number of times, avoiding to not loop more than requested services */
                    if (*num_of_services == srv_ref_list_size)
                    break;
                }
            }
        }
        *num_of_services = srv_ref_list_size;
        status = OK;
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_GetServiceRefList:",
        "Invalid arguments"));
    }
    return status;
}

void SDBMBATDB_SetBATFlushInfo(BOOLEAN flush_info)
{
    f_is_bat_info_needs_to_flush = flush_info;
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_SetBATFlushInfo: ",
    "f_is_bat_info_needs_to_flush is set with %d",f_is_bat_info_needs_to_flush));
}

STATUS SDBMBATDB_GetNumServices(FRONTEND_TYPE front_end_type,
    USHORT *num_services)
{
    STATUS status = ERROR;
#ifndef FEATURE_HYBRID_SERVICE_LIST
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    UBYTE  num_of_front_end = 0;
#endif /* FEATURE_HYBRID_SERVICE_LIST */

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " SDBMBATDB_GetNumServices ", "Entry"));

    if (num_services!= NULL)
    {
#ifdef FEATURE_HYBRID_SERVICE_LIST
        if (front_end_type == IP_FRONTEND)
        {
            *num_services = f_sdbm_num_ip_services_in_bat;
        }
        else
        {
            *num_services = f_sdbm_num_sat_services_in_bat;
        }
#else
        if (OK == APIGetFrontEndTypes((FRONTEND_TYPE *)front_end_types, &num_of_front_end))
        {
            if ((1 == num_of_front_end) && (front_end_types[0] == front_end_type))
            {
                *num_services = f_sdbm_num_services_in_bat;
            }
        }
#endif /* FEATURE_HYBRID_SERVICE_LIST */
        status = OK;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_GetNumServices: ",
        " return status = %d", status));

    SDBM_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        " SDBMBATDB_GetNumServices ", "Exit"));

    return status;
}

/*******************************************************************************
 *                          Local Function Definitions                         *
 ******************************************************************************/

static BOOLEAN ProcessEPGInfo (SERVICE_REF service_ref, ULONG epg_info_bits)
{
    STATUS          status                              = ERROR;
    UBYTE           epg_info[MAX_NUM_EPG_SERVICE_INFO_BYTES]    = {0};
    BOOLEAN         service_found                       = FALSE;
    DESC_INPUT_DATA desc_input                          = {0};
    USHORT          epg_info_length                     = MAX_NUM_EPG_SERVICE_INFO_BYTES;

    desc_input.type.service_ref =&service_ref;
    desc_input.tag = (UBYTE)(LOCATE_SERVICE_REF);

    status = APIGetDescriptor(0XCC, SDT, (USHORT)PRIV_DESCRIPTOR, desc_input, epg_info, &epg_info_length);
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessEPGInfo: ", "APIGetDescriptor status = %u",status));

    if(status == OK)
    {
        /* filtering services based on EPG info bits*/
        if((epg_info_bits & epg_info[0]) == epg_info_bits)
        {
            service_found = TRUE;
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessEPGInfo: ", "Service Found"));
        }
    }
    else /*If SDT is not acquired, service will be added*/
    {
        service_found = TRUE;
      SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessEPGInfo: ", "Service Found but SDT not acquired"));
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessEPGInfo: ", "service_found = %u",service_found));
    return service_found;
}

static BOOLEAN ProcessSearch (UBYTE* srv_title, USHORT srv_length,
        UBYTE (*string)[MAX_STRING_NAME_LEN], USHORT string_search_criteria)
{
    BOOLEAN ret                                 = FALSE;
    STATUS  status                              = ERROR;
    UBYTE   list_index                          = 0;
    USHORT  search_string_len                   = 0;
    UBYTE clean_name[MAX_SERVICE_NAME_LEN]    = {0};
    UBYTE search_str[MAX_SERVICE_NAME_LEN]    = {0};
    USHORT removed_dvb_prefix_cnt = 0;

    /*ULive01956833 - Language prefix has to be removed, if present*/
    RemoveDvbCharacter(srv_title,clean_name, &removed_dvb_prefix_cnt);
    while(list_index < MAX_STRING_SEARCH)
    {
        status = APIStrLen((void*)string[list_index], &search_string_len);
        /* Exclude the NULL termination Char in the length*/
        search_string_len--;

        if (search_string_len > srv_length)
        {
            break;
        }
        /*Remove DVB prefix if any from search string */
        removed_dvb_prefix_cnt = 0;
        RemoveDvbCharacter(string[list_index], search_str, &removed_dvb_prefix_cnt);
        search_string_len -= removed_dvb_prefix_cnt;
        if (!removed_dvb_prefix_cnt) // removed_dvb_prefix_cnt = 0 means ascii input search string
        {
            /*case insensitive comparison*/
            if (START_WITH_NO_CASE == string_search_criteria || CONTAINS == string_search_criteria )
            {
                /* convert service title and search string to upper case */
                status = SDBMUTIL_ChangeCase(clean_name, LETTER_CASE_UPPER);
                status = SDBMUTIL_ChangeCase(search_str, LETTER_CASE_UPPER);
            }
            else
            {
                /* ULive01955578: This is added for listing services which starts with lower as well as upper cases.
                    When application queries for Alphabetically sorted service list with a search string,
                      1) Engine converts the application search string/character to upper case.
                      2) Engine converts the already sorted database string/character to uppercase.
                    If the comparison matches Engine will add the service to the list.
                    This will ensure that none of the services are missed (lower or upper case) during listing of the Alphabetically sorted database.
                */
                clean_name[0]  = toupper( (int) clean_name[0]);
                search_str[0]  = toupper( (int) search_str[0]);
            }
        }

        switch(string_search_criteria)
        {
            case START_WITH :
            case START_WITH_NO_CASE:
                if (0 == memcmp((void*)clean_name, (void*)search_str, search_string_len))
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessSearch: ", "\n processServiceName strings are identical.\n"));
                    ret = TRUE;
                    break;
                }
                break;

            case CONTAINS:
                if (NULL != strstr((const char*)clean_name, (const char*)search_str))
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessSearch: ", "\n processServiceName search criteria matched.\n"));
                    ret = TRUE;
                    break;
                }
                break;
                
            case END_WITH:
            default:
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessSearch: ", "search criteria not supported "));
                break;
        }       
        list_index++;
    }

    return ret;
}


static void RemoveDvbCharacter(_in_ UBYTE* str, _out_ UBYTE* clean_name, _out_ USHORT *removed_dvb_prefix_cnt)
{
    UBYTE i          = 0;
    UBYTE j          = 0;
    USHORT strlength = 0;


    APIStrLen(str,&strlength);

/* Remove the first charecter if it contains charecterset for the service name string*/
    switch(*str)
    {
        case DVB_8859_EXT_PRE :
        if(0x00 == str[1])
        {
            switch (str[2])
            {
                case 0x00:
                case 0x01:                    /*ISO/IEC 8859-1 [23] West European*/
                case DVB_8859_EXT_LATIN2_PRE: /*ISO/IEC 8859-2 [24] East European*/
                case 0x03:                    /*ISO/IEC 8859-3 [25] South European*/
                case 0x04:                    /*ISO/IEC 8859-4 [26] North and North-East*/
                case 0x05:                    /*ISO/IEC 8859-5 [27] Latin/Cyrillic*/
                case 0x06:                    /*ISO/IEC 8859-6 [28] Latin/Arabic*/
                str++;
                str++;
                strlength-=2;
                *removed_dvb_prefix_cnt = 2;
                break;
                default:
                break;
            }
        }
        case 0: /* ANSI string - no DVB prefix */
        case DVB_CYRILLIC_PRE :
        case DVB_ARABIC_PRE :
        case DVB_GREEK_PRE :
        case DVB_HEBREW_PRE :
        case DVB_LATIN5_PRE :
        case DVB_LATIN7_PRE:
        case DVB_LATIN9_PRE:
        case DVB_GB2312_PRE :
        case NDS_REVERSED_HEBREW :
        case DVB_UNICODE_PRE :/*Currently not handle Since There is no requirement for this  */
        str++;
        *removed_dvb_prefix_cnt = 1;
        break;
        default :break;
    }
    strlength--;
    /* Remove the Single Emphasis Charecter from the string */
    while (i < strlength)
    {
        if ((str[i]==DVB_EMPHASIS_ON_SB) || (str[i]==DVB_EMPHASIS_OFF_SB)
            ||(str[i]==DVB_NEW_LINE_SB) ||(str[i]=='\0'))
        {
            i++;
        }
         else
        {
            clean_name[j] = str[i];
            i++;
            j++;
        }
    }
    clean_name[j]= '\0';
}

/* Process the search staring based on the Service Filter
service_ref is used to get the service name from core*/
static BOOLEAN ProcessSearchString (SERVICE_REF *service_ref, EPG_SERVICE_LIST_FILTER *filter)
{
    STATUS                  status                      = ERROR;
    UBYTE                   serv_name[MAX_DVB_TITLE + 1]= {0};
    USHORT                  serv_length                 = MAX_DVB_TITLE;
    LOCATOR                 serv_loc                    = {0};
    BOOLEAN                 add_to_filtered_list        = FALSE;

    if (service_ref != NULL && filter != NULL )
    {
            serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            serv_loc.loc.srv_ref = *service_ref;

            status = GetServiceTilteFromCore (&serv_loc, serv_name, &serv_length);
            if (status == OK )
            {
                add_to_filtered_list = ProcessSearch(
                serv_name,
                serv_length,
                filter->search_string,
                filter->string_search_criteria);
            }
        }
    return add_to_filtered_list;
}

#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
static void GetMostViewedServiceList(_in_ EPG_SERVICE_LIST_FILTER *filter, 
    _in_ LIST_SORT_CRITERIA *criteria, _in_out_ SDBM_FILTERED_LIST *filtered_list)
{
    BOOLEAN add_to_filtered_list = TRUE;
    BOOLEAN is_first_radio_service = TRUE;
    SESTATUS se_status = SESTATUS_ERROR;
    USHORT bat_index = 0, mvc_index = 0;
    USHORT end_index = f_sdbm_num_services_in_bat;
    USHORT filtered_list_index = 0;
    USHORT start_index = 0;
    USHORT num_items = filtered_list->num_services;
    USHORT genre_order = 0;
    SE_LIST_PARAM list_param = {0};
    SE_SERVICE_RECORD *svc_list = NULL;

    list_param.list_type = FAOURITE_CHANNEL;
    list_param.sort_order = DESCENDING;
    list_param.sort_type = SE_LIST_SORT_TYPE_RANK;
    list_param.filter = NON_RADIO_CHANNELS;

    svc_list = (SE_SERVICE_RECORD *)APIMalloc(num_items * sizeof(SE_SERVICE_RECORD));

    if (NULL != svc_list)
    {
        se_status = SEQUERYAPI_GetList(&list_param, start_index, &num_items, (void*)svc_list);
        if((SESTATUS_OK == se_status) && (num_items > 0))
        {
            for (mvc_index = 0; mvc_index < num_items; mvc_index++)
            {
                for (bat_index = 0; bat_index < end_index ; bat_index++)
                {
                    if (BAT_SERVICE_STATUS_FOUND == f_sdbm_bat_service_info[bat_index].bat_service_status)
                    {
                        if((svc_list[mvc_index].serv_ref.original_network_id == f_sdbm_bat_service_info[bat_index].serv_ref.original_network_id) &&
                           (svc_list[mvc_index].serv_ref.transport_stream_id == f_sdbm_bat_service_info[bat_index].serv_ref.transport_stream_id) &&
                           (svc_list[mvc_index].serv_ref.service_id == f_sdbm_bat_service_info[bat_index].serv_ref.service_id))
                        {
                            add_to_filtered_list = SDBMBATDB_ProcessService(
                                                    &f_sdbm_bat_service_info[bat_index].serv_ref,
                                                    f_sdbm_bat_service_info[bat_index].serv_type,
                                                    f_sdbm_bat_service_info[bat_index].pseudo_ch,
                                                    filter,&is_first_radio_service,criteria,&genre_order);
                            if (TRUE == add_to_filtered_list)
                            {
                                filtered_list->cache_index[filtered_list_index++] = bat_index;
                            }
                            break; /*break bat service loop*/
                        }
                    }
                }
            }
        }
        APIFree(svc_list);
    }
    filtered_list->num_services = filtered_list_index;
}
#endif /*FEATURE_ONEWAY_RECOMMENDATIONS*/
static void PopulateFilteredBATServiceList (SDBM_FILTERED_LIST *filtered_list,
        EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *criteria)
{
    USHORT  bat_index               = 0;
    USHORT  filtered_list_index     = 0;
    BOOLEAN add_to_filtered_list    = TRUE;
    BOOLEAN is_first_radio_service  = TRUE;
    USHORT  end_index               = f_sdbm_num_services_in_bat;
    USHORT  genre_order             = 0;
    USHORT  count                   = 0;
#ifdef FEATURE_HYBRID_SERVICE_LIST
    STATUS status = ERROR;
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

    if(criteria->type == LIST_SORT_TYPE_GENRE)
    {
        memset(filtered_list->cache_index, INVALID_INDEX, filtered_list->num_services * sizeof(USHORT));
    }
    else
    {
        memset(filtered_list->cache_index, 0, filtered_list->num_services * sizeof(USHORT));
    }

    do
    {
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
        if((filter->filter_mask & DVB_SERVICE_FILTER_MASK_USER_CRITERIA) 
            == DVB_SERVICE_FILTER_MASK_USER_CRITERIA)
        {
            GetMostViewedServiceList(filter, criteria, filtered_list);
            break; /*break do while loop*/
        }
#endif /*FEATURE_ONEWAY_RECOMMENDATIONS*/
        for (bat_index = 0; bat_index < end_index &&
            filtered_list_index < filtered_list->num_services; bat_index++)
        {

#ifdef FEATURE_HYBRID_SERVICE_LIST

            status = SDBMBATDB_GetStartAndEndIndex(&bat_index, &end_index);

            if (status != OK)
            {
                break;
            }
            else if ((bat_index >= EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES)
                && (IsHybridService(bat_index, f_sdbm_bat_service_info) == TRUE))
            {
                /*  if counter position is in IP logical table and the service is
                    hybrid service then no need to process that service in the list,
                    as the other part of that service is already added
                (SAT service) into the list*/
                continue;
            }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

            if (BAT_SERVICE_STATUS_FOUND == f_sdbm_bat_service_info[bat_index].bat_service_status)
            {
#if (defined FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS && defined FEATURE_CHANNEL_SUBSCRIPTION)
                f_channel_serv_auth_mask = f_sdbm_bat_service_info[bat_index].serv_auth_mask;
#endif

                add_to_filtered_list = SDBMBATDB_ProcessService(
                    &f_sdbm_bat_service_info[bat_index].serv_ref,
                    f_sdbm_bat_service_info[bat_index].serv_type,
                    f_sdbm_bat_service_info[bat_index].pseudo_ch,
                    filter,&is_first_radio_service,criteria,&genre_order);

#if (defined FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS && defined FEATURE_CHANNEL_SUBSCRIPTION)
                f_sdbm_bat_service_info[bat_index].serv_auth_mask = f_channel_serv_auth_mask;
#endif
                if (add_to_filtered_list == TRUE)
                {
                    if(criteria->type == LIST_SORT_TYPE_GENRE)
                    {
                        filtered_list->cache_index[genre_order] = bat_index;
                        count++;
                    }
                    else
                    {
                        filtered_list->cache_index[filtered_list_index++] = bat_index;
                    }
                }
                else if ((f_is_channel_skipped == TRUE) 
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
                    && (CLIENT_IsSkipChannelByAuthStatusFromMasterSource() == TRUE)
#endif 
                    )
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "PopulateFilteredBATServiceList:", "Channel [%d] is skipped ", f_sdbm_bat_service_info[bat_index].pseudo_ch));

                    APIDisableEitService(&(f_sdbm_bat_service_info[bat_index].serv_ref), EIT_SCHED);
                    f_sdbm_bat_service_info[bat_index].bat_service_status = BAT_SERVICE_STATUS_SKIPPED;
                    f_sdbm_bat_service_info[bat_index].serv_user_info  &= USER_INFO_BLOCKED_RESET_MASK;
                    f_sdbm_bat_service_info[bat_index].serv_user_info &= USER_INFO_FAV_RESET_MASK;
                    f_sdbm_bat_service_info[bat_index].serv_status &= ~SERV_EIT_ENABLED;
                    f_is_channel_skipped = FALSE;
                }
            }
        }

        if(criteria->type == LIST_SORT_TYPE_GENRE)
        {
            if((count > 0) && (count < filtered_list->num_services))
            {
                SortBasedOnGenreOrder (filtered_list->cache_index, filtered_list->num_services);
                filtered_list->num_services = count;
            }
        }
        else
        {
            filtered_list->num_services = filtered_list_index;
        }
    }while(FALSE);
}

/* function to get genre list of the service from core.*/
/* caller should deside whether the return value of this function should be handled or not.*/

static STATUS getServiceGenreInfo (SERVICE_REF svc_ref,
        DVB_SERVICE_GENRE_INFO *svc_genre_info)
{
    STATUS              status                  = ERROR;
    EPG_INFO_FROM_SDT   genre_epg_info_from_sdt = {0};
    UBYTE               count = 0;

    status = APIGetSDTEpgInformation(svc_ref, &genre_epg_info_from_sdt);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "getServiceGenreInfo:",
        "APIGetSDTEpgInformation() status [%d], "
        "No. of genres [%d]", status, genre_epg_info_from_sdt.num_of_genres));

    for (count = 0; count < genre_epg_info_from_sdt.num_of_genres; count++)
    {
        svc_genre_info->genre_list[count] =
            genre_epg_info_from_sdt.service_genre_bytes[count];
    }

    svc_genre_info->genre_list_size = genre_epg_info_from_sdt.num_of_genres;

    return status;
}

/* GetServiceProviderFromCore: retrieve the title from core */
static STATUS GetServiceProviderFromCore (LOCATOR *serv_loc,
        UBYTE *serv_provider, USHORT *length)
{
    STATUS status              = ERROR;

    status = APIServiceProvider(&(serv_loc->loc.srv_ref), serv_provider,(UBYTE)*length);

    if(status == OK)
    {
        status = APIStrLen(serv_provider, length);
    }

    return status;
}

/* GetServiceTilteFromCore: retrieve the title from core */
static STATUS GetServiceTilteFromCore (LOCATOR *serv_loc, UBYTE *serv_title,
        USHORT *length)
{
    STATUS status              = ERROR;

    status = APIServiceName(&(serv_loc->loc.srv_ref), serv_title, (UBYTE)*length);

    if(status == OK)
    {
        status = APIStrLen(serv_title, length);
    }

    return status;
}

static STATUS ScheduleInfoEnable(BAT_SERVICE_INFO *bat_service, BOOLEAN enable)
{
    STATUS              status      = ERROR                     ;
    SERVICE_TYPE        serv_type   = SRVC_TYPE_NDS_ALL_TYPES   ;
    TABLE_TYPE          table       = EIT_SCHED                 ;
    BOOLEAN             is_schedule_eit = TRUE                  ;

    if ((bat_service->serv_status & SERV_EIT_ENABLED) != SERV_EIT_ENABLED)
    {
        table = EIT_SCHED;
        serv_type = bat_service->serv_type;

        if(serv_type == SRVC_TYPE_NVOD_REFERENCE)
        {
            table = EIT_REF;
        }

        if(enable == TRUE)
        {
            is_schedule_eit = IsEITScheduleAllowedForFTAInBouquet(&(bat_service->serv_ref));

            if (is_schedule_eit == TRUE)
            {
                is_schedule_eit = IsEITScheduleAllowedForHEVCService(serv_type);
            }

            if (is_schedule_eit == TRUE)
            {
               status = APIEnableEitService(&(bat_service->serv_ref), table);
               bat_service->serv_status = SERV_EIT_ENABLED;

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ScheduleInfoEnable:",
                    "ENABLE EIT: APIEnableEitService returns %u",status));
            }
            else
            {
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ScheduleInfoEnable:",
                    "EIT schedule NOT scheduled for service id [%u] and for service_type[%u]",
                    bat_service->serv_ref.service_id, serv_type));
            }
        }
        else
        {
            status = APIDisableEitService(&(bat_service->serv_ref), table);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ScheduleInfoEnable:",
                "ENABLE EIT: APIDisableEitService returns %u",status));
        }

    }

    return status;
}

/* Method tells whether EIT should be scheduled or not for HEVC service */
static BOOLEAN IsEITScheduleAllowedForHEVCService(SERVICE_TYPE serv_type)
{
    STATUS hevc_status = ERROR;
    BOOLEAN is_schedule_eit = TRUE;
    BOOLEAN hevc4kAllowed = FALSE;
    BOOLEAN hevcHDAllowed = FALSE;

    if ((serv_type == SRVC_TYPE_HEVC_DIGITAL_TV) ||
        (serv_type == SRVC_TYPE_HEVC_HDR_DIGITAL_TV))
    {
        hevc_status = CLIENT_IsHEVCServiceAllowed(&hevc4kAllowed, &hevcHDAllowed);
        if (hevc_status == OK)
        {
            if (((serv_type == SRVC_TYPE_HEVC_DIGITAL_TV) &&
                 (hevc4kAllowed == FALSE)) ||
                ((serv_type == SRVC_TYPE_HEVC_HDR_DIGITAL_TV) &&
                 (hevcHDAllowed == FALSE)))
            {
                is_schedule_eit = FALSE;
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsEITScheduleAllowedForHEVCService:",
                    "Not scheduling EIT for HEVC service type=0x%x 4k=%d hd=%d",
                    serv_type, hevc4kAllowed, hevcHDAllowed));
            }
        }
        else
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsEITScheduleAllowedForHEVCService:",
                "CLIENT_IsHEVCServiceAllowed failed, allowing EIT for type=0x%x",
                serv_type));
        }
    }

    return is_schedule_eit;
}

static void PopulateFavouriteList(SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array)
{
    USHORT          fav_index           = 0;
    STATUS          status              = ERROR;

    for(fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES ; fav_index++)
    {
        fav_service_array[fav_index].chanNum = ILLEGAL_CHANNEL_NUMBER;
        }

    status = SDBMFAVDB_GetServiceList (handle, fav_service_array, ALL_USER_ID,
                EPG_SERVICE_LIST_TYPE_AUTO, EPGE_NV_MAX_FAV_SERVICES);

    if(status != ERROR)
    {
        SortFavouriteServiceList(EPGE_NV_MAX_FAV_SERVICES, fav_service_array);
    }
}

static void SortFavouriteServiceList(USHORT fav_size, FAV_SERVICE *fav_service_array)
{
    USHORT fav_index1   = 0;
    USHORT fav_index2   = 0;
    USHORT temp         = 0;

    for(fav_index1 = 0; fav_index1 < fav_size - 1 ; fav_index1++)
    {
        for(fav_index2 = fav_index1+1; ((fav_index1 < EPGE_NV_MAX_FAV_SERVICES)
            && (fav_index2 < EPGE_NV_MAX_FAV_SERVICES)
                && (fav_index2 < fav_size)); fav_index2++)
        {
            if((fav_service_array[fav_index1].chanNum > fav_service_array[fav_index2].chanNum))
            {
                temp = fav_service_array[fav_index1].chanNum;
                fav_service_array[fav_index1].chanNum = fav_service_array[fav_index2].chanNum;
                fav_service_array[fav_index2].chanNum = temp;
            }
        }
    }
}

/*Method compares the delivery_type_mask with delivery type of BAT service and if it finds then
it returns TRUE else FALSE*/
static BOOLEAN ProcessDeliveryType(_in_ UBYTE delivery_type, _in_ ULONG delivery_type_mask)
{
    BOOLEAN add_to_ser_list = FALSE;

    if ((delivery_type_mask & SERVICE_DELIVERY_TYPE_TERRESTRIAL)
        == (SERVICE_DELIVERY_TYPE_TERRESTRIAL))
    {
        if (((SERVICE_DELIVERY_TYPE_TERRESTRIAL & delivery_type) == delivery_type) ||
            ((SERVICE_DELIVERY_TYPE_TERRESTRIAL2 & delivery_type) == delivery_type))
        {
            add_to_ser_list = TRUE;
        }
    }
    else if ((delivery_type_mask & delivery_type) == delivery_type)
    {
        add_to_ser_list = TRUE;
    }

    return add_to_ser_list;
}

static BOOLEAN ProcessFavouriteGrouping (USHORT service_index, FAV_SERVICE *fav_service_array)
{
    BOOLEAN     add_to_ser_list = FALSE;
    USHORT      fav_index       = 0;
    USHORT      mid_index       = 0;
    USHORT fav_list_size = EPGE_NV_MAX_FAV_SERVICES;

    for(fav_index = 0; fav_index < fav_list_size;)
    {
        mid_index = (fav_index + fav_list_size ) >> 1;

        if( f_sdbm_bat_service_info[service_index].pseudo_ch ==
            fav_service_array[mid_index].chanNum)
        {
             add_to_ser_list = TRUE;
             break;
        }
        else  if(f_sdbm_bat_service_info[service_index].pseudo_ch <
            fav_service_array[mid_index].chanNum)
        {
            fav_list_size = mid_index;
        }
        else
        {
            fav_index = mid_index + 1;
        }
    }

    return add_to_ser_list;
}

/*
 * This function TRUE if the given service index matches the given service type.
 */
static BOOLEAN ProcessServiceType (USHORT service_index, ULONG service_type_mask)
{
    BOOLEAN         ch_with_svc_type_found  = FALSE                 ;
    ULONG           svc_type_mask           = SERV_TYPE_MASK_UNKNOWN;
    /*
     * Get the Service mask type of the BAT indexed service and
     * check it with given service type mask
     */
    svc_type_mask = SDBMHELPERS_ServTypeMaskFromServType (
        f_sdbm_bat_service_info[service_index].serv_type);

    if ((svc_type_mask != SERV_TYPE_MASK_UNKNOWN) &&
        ((service_type_mask & svc_type_mask) == svc_type_mask))
    {
        ch_with_svc_type_found = TRUE;
    }

    return ch_with_svc_type_found;
}

/*
 * This function returns TRUE if the service at given index exactly matches the given
 * DataBroadcast service type. Used for filtering BDL/SCD service types.
 */
static BOOLEAN ProcessDataBroadcastServiceType (USHORT service_index, ULONG service_type_mask)
{
    BOOLEAN         ch_with_svc_type_found  = FALSE                 ;
    ULONG           svc_type_mask           = SERV_TYPE_MASK_UNKNOWN;
    /*
     * Get the Service mask type of the BAT indexed service and
     * check it with given service type mask
     */
    svc_type_mask = SDBMHELPERS_ServTypeMaskFromServType (
        f_sdbm_bat_service_info[service_index].serv_type);

    if (svc_type_mask != SERV_TYPE_MASK_UNKNOWN)
    {
        if ((service_type_mask & svc_type_mask) == svc_type_mask)
        {
            ch_with_svc_type_found = TRUE;
        }
    }

    return ch_with_svc_type_found;
}


/* This function is in dvbsim.c as well.. Can this be moved to helpers?? */
static ULONG NetworkTypeMaskFromNetworkId (USHORT network_id)
{
    ULONG       network_type_mask       = NETWORK_TYPE_MASK_UNKNOWN ;
    USHORT      broadcaster_network_id  = SDBMCONFIG_GetNetworkId ();

    /*
     * When Broadcaster Network ID defined as 0,
     * then all the services has to be considered as Broadcaster Network Service only.
     */
    if((broadcaster_network_id == network_id)||(broadcaster_network_id == 0))
    {
        network_type_mask = NETWORK_TYPE_MASK_BROADCASTER;
    }
    else if(broadcaster_network_id != 0)
    {
        network_type_mask = NETWORK_TYPE_MASK_OTHER;
    }

    return network_type_mask;
}

/*
 * This function TRUE if the given service index matches the given service network type mask.
 */
static BOOLEAN ProcessNetworkType (USHORT service_index, ULONG network_type_mask)
{
    BOOLEAN         ch_with_network_type_found  = FALSE                     ;
    ULONG           net_type_mask               = NETWORK_TYPE_MASK_UNKNOWN ;
    USHORT          network_id                  = 0;

    network_id = f_sdbm_bat_service_info[service_index].serv_ref.original_network_id;
    net_type_mask = NetworkTypeMaskFromNetworkId(network_id);

    if ((network_type_mask & net_type_mask) == net_type_mask)
    {
        ch_with_network_type_found = TRUE;
    }

    return ch_with_network_type_found;
}

/* GetServiceTypeFromCore: calls appropriate functions for either NIT, BAT or SDT */
static STATUS GetServiceTypeFromCore (LOCATOR *serv_loc,
        SERVICE_TYPE *service_type, TABLE_TYPE table, USHORT bouquet_id)
{
    STATUS status = ERROR;

    switch (table)
    {
        case BAT:
            status = APIBouquetServiceType(bouquet_id,&(serv_loc->loc.srv_ref), service_type);
            break;
        case NIT:
            status = APINetworkServiceType(&(serv_loc->loc.srv_ref), service_type);
            break;
        case SDT:
           status = APIServiceType(&(serv_loc->loc.srv_ref), service_type);
           break;
        default:
           break;
    }
    return status;
}

/* GetPseudoChannelFromCore: calls appropriate functions for either NIT or BAT */
static STATUS GetPseudoChannelFromCore (LOCATOR *serv_loc,
        SERVICE_CHANNEL_NUM *channel_num,
        SERVICE_PSEUDO_CHANNEL_ITERATOR reteriew_dir, USHORT bouquet_id,
        TABLE_TYPE table)
{
    STATUS                  status              = ERROR;
    SERVICE_CHANNEL_NUM     curr_chan           = 0;

    if(reteriew_dir == SERVICE_PSEUDO_CHANNEL_ITERATOR_CURR)
    {
        #ifdef SDT_ONLY_ACCESS
        {
            /* Note this only works properly if service_id is less than NUM_CHANNEL_ENTRY_DIGITS */
            *channel_num = serv_loc->loc.srv_ref.service_id;
        }
        #else
        {
            status = APIServiceRefToPseudoCh(&(serv_loc->loc.srv_ref), channel_num, table);
        }
        #endif /* SDT_ONLY_ACCESS */
    }
    else
    {
        if(reteriew_dir == SERVICE_PSEUDO_CHANNEL_ITERATOR_PREV)
        {
            curr_chan = *channel_num;
            status = APIPrevPseudoChNum(curr_chan, channel_num, bouquet_id, table);
        }
        else
        {
            curr_chan = *channel_num;
            status = APINextPseudoChNum(curr_chan, channel_num, bouquet_id, table);

        }

        if(status == OK)
        {
            status = APIPseudoChToServiceRef(*channel_num, &(serv_loc->loc.srv_ref), table);
        }

    }

    return status;
}


/* GetServiceRefFromCore: calls appropriate functions for either NIT, BAT or SDT */
static STATUS GetServiceRefFromCore (SERVICE_TYPE service_type,
        USHORT counter, LOCATOR *serv_loc, TABLE_TYPE table, USHORT bouquet_id)
{
    STATUS status = ERROR;

    switch (table)
    {
        case BAT:
            status = APIBouquetServiceRef(service_type, bouquet_id, counter,
                &(serv_loc->loc.srv_ref));

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetServiceRefFromCore:",
                "[APIBouquetServiceRef status =%d ]",status));

           break;

        case NIT:
           status = APINetworkServiceRef(service_type, counter, &(serv_loc->loc.srv_ref));

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetServiceRefFromCore:",
                "[APINetworkServiceRef status =%d ]",status));

           break;

        case SDT:
           status = APIServiceRef(service_type, counter, &(serv_loc->loc.srv_ref));

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetServiceRefFromCore:",
                "[APIServiceRef status =%d ]",status));

           break;
     default:
           break;
    }

    return status;
}

/* Gets the Bat info from SI tables */
static void GetBatEntry ( BOOLEAN long_bat_entry,  USHORT bat_index,
        USHORT bouquet_id,  BAT_SERVICE_INFO *entry, TABLE_TYPE si_table)
{
    STATUS status = ERROR;
    SERVICE_TYPE serv_type = SRVC_TYPE_NDS_ALL_TYPES;
    SERVICE_CHANNEL_NUM pseudo_ch = SERV_NULL_PSEUDO;
    LOCATOR loc = {0};

    loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    entry->serv_ref = loc.loc.srv_ref = NULL_SERVICE;
    entry->serv_type = SRVC_TYPE_NDS_ALL_TYPES;
    entry->pseudo_ch = SERV_NULL_PSEUDO;

    /*  get service ref & fill in slot in Bat Service Data structure */
    status = GetServiceRefFromCore(SRVC_TYPE_NDS_ALL_TYPES, bat_index,&loc,
        si_table, bouquet_id);

    if(status == OK)
    {
        entry->serv_ref = loc.loc.srv_ref;

        /*  get service type & fill in slot in Bat Service Data structure */
        status = GetServiceTypeFromCore(&loc, &serv_type, si_table, bouquet_id);
        if(status == OK)
        {
            entry->serv_type = serv_type;
        }

        if (long_bat_entry == LONG_BAT_ENTRY)
        {
            /* get pseudo channel & fill in slot in Bat Service Data structure */
            status = GetPseudoChannelFromCore(&loc, &pseudo_ch,
                SERVICE_PSEUDO_CHANNEL_ITERATOR_CURR, bouquet_id, si_table);
            if(status == OK)
            {
                entry->pseudo_ch = pseudo_ch;
            }
            /* set default eit schedule to 0, i.e. no table loaded */
            entry->serv_status = 0;

            /*
             * This field will help to identify the service available status in other network support
             * application.
             */
            entry->bat_service_status = BAT_SERVICE_STATUS_FOUND;
        }
    }
}

/*-----------------------------------------------------------------------------
 EnableBatServiceData: update the BAT Service Data structure, the
 EIT Sch table and optionally the EIT PF table too.
 This routine called from new BAT event.

 Algorithm for dynamic updating of BAT array (i.e. on NEW_BAT_EVENT, only the old
 channels which are no longer in the new BAT are disabled, & only the new
 channels which were not in the old BAT are enabled):

 The old algorithm. This is simpler, but requires an additional buffer of
 sizeof(BAT_SERVICE_INFO) * EPGE_DVBSIM_MAX_NUM_SERVICES bytes (today abouty 2K!)
 and since the entire stack is 4000 bytes, this is potentially a cause for very
 serious problems which will appear very rarely.
 The algorithm is as follows:
 1. When a NEW_BAT_EVENT is received, the old BAT is copied to a temporary buffer.
 2. The new BAT is loaded into the BAT array.
 3. The old BAT is checked channel by channel against the new BAT. If the old
 channel is found in the new BAT array, the EIT Schedule status byte is copied
 from the old BAT the new. Also, if the pseudo channel has changed, update the
 pseudo channel numbers in the state (e.g. current pseudo, last pseudo, last
 TV pseudo).
 If the old channel is not found in the new BAT array, the EIT Schedule of the
 old channel is disabled.
 4. The new channels which were not in the old BAT are enabled.

 The new algorithm. This is slower & much more complicated, but doesn't require
 major memory. It is based instead on reading the BAT data twice from the core,
 once to check what to disable in the old BAT & once to reorder the new BAT.
 The algorithm is as follows:
 1. When a NEW_BAT_EVENT is received, go through the new BAT service by service.
     #ifdef FEATURE_HYBRID_SERVICE_LIST
     Go through the particular(either SAT or IP) new BAT based on the payload (bouquet Id)
     #endif
 2. If the service is found in the old BAT, set SERV_IN_NEW_BAT to TRUE (i.e. mark as
    being in the new BAT).
 3. When the entire new BAT is read, go through the old BAT & disable all
    channels that aren't in the new BAT (i.e. not marked as being in new BAT).
    Clear the slot in the BAT array.
     #ifdef FEATURE_HYBRID_SERVICE_LIST
     Before clearing the slot in the BAT array check if that service was hybrid service then
     update the other sevice (part of hybrid service) information which is availabe on the
     alternet index position of the current service.
     #endif
 4. Go through the new BAT service by service, in order to update the BAT array.
    See if the service is in the old BAT.
    If it is in the same location, great. If it is in a different location, swap.
    If the pseudo channel has changed, update the pseudo channel numbers in the
    state (e.g. current pseudo, last pseudo, last TV pseudo).
    #ifdef FEATURE_HYBRID_SERVICE_LIST
        After swaping the service check one by one whether any of the service is
        hybrid service. If yes then update the alternate index value  of the service
        available at alternate index position of the current service.
     #endif
 5. If it isn't in the old BAT, find the first empty slot, or if none exist, use
    the first slot after the end of the old BAT. Move the current element (from
    the old BAT) to this slot, & the new element (from the new BAT) to the
    current slot.
    #ifdef FEATURE_HYBRID_SERVICE_LIST
        After moving current element (from the old BAT) to new slot check whether
        the service is hybrid service. If yes then update the alternate index value
        of the service available at alternate index position of the current service.
     #endif
    If the pseudo channel has changed, update the pseudo channel
    numbers in the state (e.g. current pseudo, last pseudo, last TV pseudo).
 6. The new channels which were not in the old BAT are enabled, & the SERV_IN_NEW_BAT
    flag is removed.

 NOTES:
 1. services which don't have pseudo channels will be given fake pseudo channels
 so that the system will work. These channels will start above the allowed range
 of pseudo channels (i.e. currently at number 1000 & up). This number will not
 appear on the screen, & will allow the channel to be accessed via the grid, the
 channel list in the directory of services, or the channel up/down mechanism.
 2. NVOD reference services enable EIT_REF tables
 3. NVOD time shifted services remain with pseudo channel = SERV_NULL_PSEUDO
-----------------------------------------------------------------------------*/
static STATUS  EnableBatServiceData (PL_APP_NEW_BAT_SUB_TABLE *bat_table,
    TABLE_TYPE si_table)
{
    STATUS status= ERROR;
    USHORT old_num_services = 0;
    USHORT new_num_services = 0;
    USHORT counter = 0;
    USHORT bat_index = 0;
    BAT_SERVICE_INFO bat_info = {0};
    SERVICE_CHANNEL_NUM pseudo_ch = 0;
    BAT_SERVICE_INFO *bat_table_entry = NULL;
    TABLE_TYPE table = EIT_SCHED;
    BOOLEAN found = FALSE;
    LOCATOR serv_loc = {0};
    UBYTE curr_service_status = 0;
    UBYTE curr_bat_index_service_status = 0;
    USHORT ser_list_size = 0;
    USHORT start_index = 0;
    USHORT end_index = 0;
    USHORT max_num_services = EPGE_DVBSIM_MAX_NUM_SERVICES;
    HYBRID_SERVICE_INFO curr_hyb_srv_info = {0};

#ifdef FEATURE_HYBRID_SERVICE_LIST

    USHORT no_of_hyb_services = 0;
    BOUQUET_TYPE bouquet_type = BOUQUET_TYPE_SAT;

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

    USHORT serv_user_info = 0;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "EnableBatServiceData:", " "));

    /* Start Table Enquiry */
    if (CommenceSITableEnquiry(si_table) == OK)
    {
        if (InitShadowMemory() == OK) /* Initiate the shadow memory */
    {

#ifdef FEATURE_HYBRID_SERVICE_LIST

        GetBatInitializationData(bat_table->bouquet_id, &start_index, &end_index,
            &max_num_services, &bouquet_type, &old_num_services);

#else

        /*  In case of IP end_index value is (EPGE_DVBSIM_MAX_NUM_SAT_SERVICES
            + f_sdbm_num_sat_services_in_bat) and in case of sat it's
            f_sdbm_num_sat_services_in_bat else it is f_sdbm_num_services_in_bat
         */
        end_index = f_bat_service_shadow_info.num_services_in_bat;
        old_num_services = f_bat_service_shadow_info.num_services_in_bat;
        bat_table->list_size  = old_num_services;
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

        /* Initialize pointer to point to shadow address */
        bat_table_entry = f_bat_service_shadow_info.bat_shadow_address;

        /* Go through all the services & get service refs, pseudo channels,
            service types, & enable eit schedules */
        status = GetNumServicesFromCore(SRVC_TYPE_NDS_ALL_TYPES, &new_num_services,
            si_table, bat_table->bouquet_id);

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "EnableBatServiceData:",
            "Total Services- Old BAT:%d, New BAT:%d, status:%d",
            old_num_services, new_num_services, status));

        if (status == OK)
        {
            if(new_num_services > max_num_services)
            {
                new_num_services = max_num_services;
            }

            /* For each service in the new BAT:
             * if the service is found in the old BAT,
             * set SERV_IN_NEW_BAT to TRUE (i.e. mark as being in the new BAT)
             */
            for (counter = 0; counter < new_num_services; counter++)
            {
                GetBatEntry(SHORT_BAT_ENTRY, counter, bat_table->bouquet_id,
                    &bat_info, si_table);
                serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                serv_loc.loc.srv_ref = bat_info.serv_ref;
                found = CheckIfServiceRefInRange(&serv_loc, start_index,
                    end_index, &bat_index);

                if (found && (bat_info.serv_type ==
                    bat_table_entry[bat_index].serv_type))
                {
                    bat_table_entry[bat_index].serv_status |= SERV_IN_NEW_BAT;
                }
            }

            /* initialize pointer to point to shadow_address[start_index] */
            bat_table_entry = &f_bat_service_shadow_info.bat_shadow_address[start_index];
            /*  Go through the old BAT & disable all channels that aren't in the
                new BAT (i.e. not marked as being in new BAT) & clear the slot
                in the BAT array. For channels that are in the new BAT, clear
                the SERV_IN_NEW_BAT flag. */
            for (counter = start_index; counter < end_index;
                counter++, bat_table_entry++)
            {
                if (bat_table_entry->serv_status & SERV_IN_NEW_BAT)
                {
                    bat_table_entry->serv_status &=  ~SERV_IN_NEW_BAT;
                }
                else
                {
                    if (bat_table_entry->serv_type == SRVC_TYPE_NVOD_REFERENCE)
                    {
                        table = EIT_REF;
                    }
                    else
                    {
                        table = EIT_SCHED;
                    }

                    /* If BAT services are part of scanned services, don't disable
                     * EIT as the service was scanned and stored. The service shall
                     * be removed from scanned list only after next successful
                     * scanning.
                     */
                    if (CLIENT_IsBATServicesSubsetOfOtherNetwork() == FALSE)
                    {
#ifdef ENABLE_SKEVT_B_SCHEDULE
                         if (bat_table_entry->serv_type == SRVC_TYPE_BROADCASTER_DOWNLOAD)
                         {
                             continue;
                         }
                         else
#endif
                         {
                             APIDisableEitService(&(bat_table_entry->serv_ref), table);
                         }
                    }

#ifdef FEATURE_HYBRID_SERVICE_LIST

                    UpdateHybridServiceInfo(counter);

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

                    bat_table_entry->serv_ref = NULL_SERVICE;
                    bat_table_entry->serv_status = 0;
                    /* Modified for CQ#248467 */
                    bat_table_entry->serv_type = 0;

                    /*ULive00691366 - clear the pseudo channel num with
                      SERV_NULL_PSEUDO to restrict pseudo channel no 0. */
                    bat_table_entry->pseudo_ch = SERV_NULL_PSEUDO;
					bat_table->is_bat_changed = TRUE;
                }
            }

            /* Get the new BAT service by service & update the BAT array. */
            /* initialize pointer to point to shadow_address */
            bat_table_entry = f_bat_service_shadow_info.bat_shadow_address;

            for (counter = start_index; counter < start_index + new_num_services; counter++)
            {
                GetBatEntry(LONG_BAT_ENTRY, (counter - start_index),
                    bat_table->bouquet_id, &bat_info, si_table);

                serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                serv_loc.loc.srv_ref = bat_info.serv_ref;
                found = CheckIfServiceRefInRange(&serv_loc, start_index, end_index,
                    &bat_index);

                /* BAT change has happened should be notified to EPG if there is any service
                added or deleted , If service order is changed , LCN is changed or serivce
                type is changed */
                if ((!found) || (counter != bat_index) ||
                    (bat_info.serv_type != bat_table_entry[bat_index].serv_type) ||
                    (bat_info.pseudo_ch != bat_table_entry[bat_index].pseudo_ch))
                {
                    bat_table->is_bat_changed = TRUE;
                }

                /* if the new service is in the old BAT (i.e. the service reference &
                   service type match - we know because this was checked above. The
                   assumption here is that there won't be two entries with the same
                   service reference & different service types) */
                if (found)
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "EnableBatServiceData:", "Found in Old BAT bat_index:%d",
                        bat_index));

                    /* if the pseudo channel has changed, update the pseudo channel
                       numbers in the state (e.g. current pseudo, last pseudo,
                       last TV pseudo). */
                    /*UpdatePseudoChannels((bat_table_entry + index), &bat_info);*/

                    /* if the new & old elements are in the same location, then there is
                        nothing to do, so continue. If the new & old elements are in
                        different locations, then swap the elements */
                     curr_service_status  = (bat_table_entry + counter)->serv_status;

                     /* ULive01740552-[XH2_FR_010] Viewing Problem screen is seen
                        even if TV165 ferature is not enabled */
                     curr_hyb_srv_info = (bat_table_entry + bat_index)->hybrid_serv_info;

                     /* Keep the copy of serv_user_info */
                     serv_user_info = (bat_table_entry + counter)->serv_user_info;

                    if (counter != bat_index)
                    {
                        /* swap the entries (use bat_info as a temporary buffer) */
                        /*memcpy(&bat_info, (bat_table_entry + index), sizeof(bat_info));*/
                        curr_bat_index_service_status = (bat_table_entry + bat_index)->serv_status;
                        memcpy((bat_table_entry + bat_index), (bat_table_entry + counter), sizeof(bat_info));
                        (bat_table_entry + bat_index)->serv_status = curr_service_status;

#ifdef FEATURE_HYBRID_SERVICE_LIST

                        /*check if the moved service (in old bat) which is currently available at
                        bat_index was hybrid service then update alternate index of the service
                        available at alternate_index of bat_index*/
                        if (IsHybridService(bat_index, f_bat_service_shadow_info.bat_shadow_address))
                        {
                            UpdateAlternetIndex(bat_index);
                        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

                        memcpy((bat_table_entry + counter), &bat_info, sizeof(bat_info));
                        (bat_table_entry + counter)->serv_status = curr_bat_index_service_status;

                        /* Populate the hyb service info again as it has lost becoz of the
                          above copy operation */
                        (bat_table_entry + counter)->hybrid_serv_info = curr_hyb_srv_info;

                        /* Copy back the serv_user_info as it is lost because of
                           above copy operation */
                        (bat_table_entry + counter)->serv_user_info = serv_user_info;

#ifdef FEATURE_HYBRID_SERVICE_LIST

                        if (IsHybridService(counter, f_bat_service_shadow_info.bat_shadow_address))
                        {
                            UpdateAlternetIndex(counter);
                            no_of_hyb_services++;
                        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

                    }
                    else
                    {
                        memcpy((bat_table_entry + counter), &bat_info, sizeof(bat_info));
                        (bat_table_entry + counter)->serv_status = curr_service_status;

                        /*Favorites & blocked services are lost after locking the signal. So
                        restoring serv_user_info if new & old elements are in the same location*/
                        (bat_table_entry + counter)->serv_user_info = serv_user_info;

                        /* Populate the hyb service info again as it has lost becoz of the
                           above copy operation */
                        (bat_table_entry + counter)->hybrid_serv_info = curr_hyb_srv_info;

#ifdef FEATURE_HYBRID_SERVICE_LIST

                        if (IsHybridService(counter, f_bat_service_shadow_info.bat_shadow_address))
                        {
                            no_of_hyb_services++;
                        }

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

                    }
                }
                /* If the new service isn't in the old BAT, find the first empty slot,
                 * or if none exist, use the first slot after the end of the old BAT.
                 * Move the current element (from the old BAT) to this slot, & the new
                 * element (from the new BAT) to the current slot.
                 */
                else
                {
                    found = FALSE;

                    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    serv_loc.loc.srv_ref = NULL_SERVICE;
                    found = CheckIfServiceRefInRange(&serv_loc, start_index, end_index,
                        &bat_index);

                    if (!found)
                    {
                        /* This error condition will never be hit.
                            Still this legacy code is held as a precaution.*/
                        if (old_num_services >= max_num_services)
                        {
                            /* Need to Unlock Database in error case too. */
                            FinishSITableEnquiry(si_table);
                            return (ERROR);
                        }

#ifdef FEATURE_HYBRID_SERVICE_LIST

                        if (bouquet_type == BOUQUET_TYPE_SAT)
                        {
                            bat_index = old_num_services;
                            ser_list_size = (f_bat_service_shadow_info.num_ip_services_in_bat + (++old_num_services));
                            f_bat_service_shadow_info.num_sat_services_in_bat++;
                            end_index = f_bat_service_shadow_info.num_sat_services_in_bat;
                        }
                        else if (bouquet_type == BOUQUET_TYPE_IP)
                        {
                            bat_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES + old_num_services;
                            ser_list_size = (f_bat_service_shadow_info.num_sat_services_in_bat + (++old_num_services));
                            f_bat_service_shadow_info.num_ip_services_in_bat++;
                            end_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES +
                                f_bat_service_shadow_info.num_ip_services_in_bat;
                        }

#else

                        bat_index = old_num_services;
                        ser_list_size = ++old_num_services;
                        f_bat_service_shadow_info.num_services_in_bat++;
                        /* Update the end_index also as a new service is added. */
                        end_index = f_bat_service_shadow_info.num_services_in_bat;
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

                    }
                    bat_table->list_size = ser_list_size;
                    /* Move the old element into the empty slot & the new element
                     * into the current slot swap the entries (use bat_info as a
                     * temporary buffer)
                     */
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "EnableBatServiceData:",
                        "Bat_index:%d, counter:%d, ser_list_size[%d]", bat_index, counter, ser_list_size));

                    memcpy((bat_table_entry + bat_index), (bat_table_entry + counter), sizeof(bat_info));
                    memcpy((bat_table_entry + counter), &bat_info, sizeof(bat_info));

#ifdef FEATURE_HYBRID_SERVICE_LIST
                    /*check if the old element(service available at bat_index) is hybrid service then
                    update alternate index of the service available at alternate_index of bat_index*/
                    if (IsHybridService(bat_index , f_bat_service_shadow_info.bat_shadow_address))
                    {
                        UpdateAlternetIndex(bat_index);
                    }

                    /*Populate the hyb service info of the new service*/
                    PopulateHybridServiceInfo(bouquet_type, counter, &bat_info,
                        &no_of_hyb_services);

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

                }
            }

#ifdef FEATURE_HYBRID_SERVICE_LIST

            /*Update the global variable values*/
            if (bouquet_type == BOUQUET_TYPE_SAT)
            {
                f_bat_service_shadow_info.num_sat_services_in_bat = new_num_services;
            }
            else if (bouquet_type == BOUQUET_TYPE_IP)
            {
                f_bat_service_shadow_info.num_ip_services_in_bat = new_num_services;
            }

            f_bat_service_shadow_info.num_services_in_bat = f_bat_service_shadow_info.num_sat_services_in_bat
                + f_bat_service_shadow_info.num_ip_services_in_bat - no_of_hyb_services;

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EnableBATServiceData:",
                "No of SAT services:[%d],"
                "No of IP services:[%d]"
                "No of HYB services:[%d]",
                f_bat_service_shadow_info.num_sat_services_in_bat,
                f_bat_service_shadow_info.num_ip_services_in_bat,
                no_of_hyb_services));
#else
            f_bat_service_shadow_info.num_services_in_bat = new_num_services;
#endif
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "EnableBATServiceData:",
                "Total number of services:f_sdbm_num_services_in_bat[%d]",
                f_bat_service_shadow_info.num_services_in_bat));

            /* Initialize pointer to point to shadow_address */
            bat_table_entry = f_bat_service_shadow_info.bat_shadow_address;

            /* Fill all unfound pseudo channels with numbers starting at
            * the first invalid pseudo channel & up
            * (leaving apart TS NVOD services)*/
            pseudo_ch = CLIENT_GetInvalidPseudoChannelNumber();

#ifdef FEATURE_HYBRID_SERVICE_LIST

             GetInvalidPseudoChannelNumber(bouquet_type, &pseudo_ch);

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

            for (counter = start_index; counter < end_index; counter++)
            {
                if (((bat_table_entry + counter)->pseudo_ch == SERV_NULL_PSEUDO) &&
                    ((bat_table_entry + counter)->serv_type != SRVC_TYPE_NVOD_TIME_SHIFT))
                {
                    (bat_table_entry + counter)->pseudo_ch = pseudo_ch++;
                }
            }
        }
        }
        else
        {
            SDBM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                "EnableBatServiceData", "Invalid shadow-address NULL"));
        }
        /* Finish SI Enquiry */
        FinishSITableEnquiry(si_table);
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
            "EnableBatServiceData", "Start Table Enquiry call failed"));

    }

    return status;
} /* End - EnableBATServiceData */

/** Start Table Enquiry calls appropriate functions for either NIT, BAT or SDT */
static STATUS CommenceSITableEnquiry (TABLE_TYPE table)
{
    STATUS      status      =   OK;

    switch (table)
    {
        case BAT:
            if (f_sdbm_bat_commence_flag == FALSE)
            {
                if ((status = APICommenceBouquetEnquiry()) == OK)
                {
                    f_sdbm_bat_commence_flag = TRUE;
                }
            }
            break;

        case NIT:
            if (f_sdbm_nit_commence_flag == FALSE)
            {
                if ((status = APICommenceNetworkEnquiry()) == OK)
                {
                    f_sdbm_nit_commence_flag = TRUE;
                }
            }
            break;

        case SDT:
            if (f_sdbm_sdt_commence_flag == FALSE)
            {
                if ((status = APICommenceServiceEnquiry()) == OK)
                {
                    f_sdbm_sdt_commence_flag = TRUE;
                }
            }
            break;

        default:
            break;
    }
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "CommenceSITableEnquiry"," table[%d],status[%d]",
                table, status));
    return status;
}

/** Finish Table Enquiry calls appropriate functions for either NIT, BAT or SDT
 */
static STATUS FinishSITableEnquiry (TABLE_TYPE table)
{
    STATUS status = OK;

    switch (table)
    {
        case BAT:
            if (f_sdbm_bat_commence_flag == TRUE)
            {
                status = APIFinishBouquetEnquiry();
                f_sdbm_bat_commence_flag = FALSE;
            }
            break;

        case NIT:
            if (f_sdbm_nit_commence_flag == TRUE)
            {
                status = APIFinishNetworkEnquiry();
                f_sdbm_nit_commence_flag = FALSE;
            }
            break;

        case SDT:
            if (f_sdbm_sdt_commence_flag == TRUE)
            {
                status = APIFinishServiceEnquiry();
                f_sdbm_sdt_commence_flag = FALSE;
            }
            break;

        default:
            break;
    }
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FinishSITableEnquiry"," table[%d],status[%d]",
                table, status));
    return status;
}

/** Get the number of service from the appropriate table */
static STATUS GetNumServicesFromCore (SERVICE_TYPE service_type,
        USHORT *num_services, TABLE_TYPE table, USHORT bouquet_id)
{
    STATUS status = ERROR;

    switch (table)
    {
        case BAT:
            status = APINumBouquetServices(service_type, bouquet_id, num_services);
           break;

        case NIT:
           status = APINumNetworkServices(service_type, num_services);
           break;

        case SDT:
           status = APINumServices(service_type, num_services);
           break;
     default:
           break;
    }

    return status;
}

/** Method gets a service reference, and returns a boolean value indicating
 *  whether or not the service is in the table(based on start and end index).
 *  and it returns the index (BAT service data array) as well for the requested
 *  service referance.
 */
static BOOLEAN CheckIfServiceRefInRange (LOCATOR *serv_loc,
        USHORT start_index, USHORT end_index, USHORT *srv_index)
{
    USHORT counter = 0;
    BOOLEAN ch_found = FALSE;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "CheckIfServiceRefInRange:", "start_index[%d] end_index[%d]",
        start_index, end_index));

    for (counter = start_index; counter < end_index; counter++)
    {
        if (SDBMUTIL_CompareDVBServiceRef(&(serv_loc->loc.srv_ref),
            &(f_bat_service_shadow_info.bat_shadow_address[counter].serv_ref)))
        {
            ch_found = TRUE;
            *srv_index = counter;
            break;
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "CheckIfServiceRefInRange:", "returned : ch_found[%d] srv_index[%d]",
        ch_found, *srv_index));

    return ch_found;
}

static STATUS FindIntersectionOfBATAndStoredServices(SDBM_CLIENT_HANDLE handle)
{
    ONS_SERVICE_INFO ons_svc_info = {{{0}}};
    STATUS  status      = ERROR;
    USHORT  bat_index   = 0;
    USHORT  counter     = 0;
    LOCATOR serv_loc    = {0};
    USHORT  hidden_lcn  = 0;
    USHORT fta_base_ch_num  = 0;
    BOOLEAN is_available = FALSE;

    CLIENT_GetBroadcasterHiddenLCN(&hidden_lcn);
    fta_base_ch_num = CLIENT_GetFTABaseChannelNumber();

    while ((bat_index < EPGE_DVBSIM_MAX_NUM_SERVICES) &&
        (bat_index < f_sdbm_num_services_in_bat))
    {
        serv_loc.extra_info.cache_info.cache_type   =
            LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
        serv_loc.extra_info.cache_info.cache_index  = 0;
        serv_loc.loc.srv_ref = f_sdbm_bat_service_info[bat_index].serv_ref;

        status = SDBMONSDB_GetONSInfoFromLocator(handle,
            &serv_loc, &ons_svc_info);

        if (OK == status)
        {
            SDBMONSDB_GetServiceAvailablityBySlot(handle,
                serv_loc.extra_info.cache_info.cache_index, &is_available);

            if(is_available == TRUE)
            {
                f_sdbm_bat_service_info[bat_index].bat_service_status = BAT_SERVICE_STATUS_FOUND;
            }
            else
            {
                f_sdbm_bat_service_info[bat_index].bat_service_status = BAT_SERVICE_STATUS_NOT_FOUND;
            }

            /** Remove services from BAT list which comes in 3rd party LCN range
             */
            if (fta_base_ch_num != 0 &&
                f_sdbm_bat_service_info[bat_index].pseudo_ch >= fta_base_ch_num &&
                f_sdbm_bat_service_info[bat_index].pseudo_ch < hidden_lcn)
            {
                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FindIntersectionOfBATAndStoredServices:",
                    "Removed (PCN >= %d) BAT PCN: %d",
                    fta_base_ch_num, f_sdbm_bat_service_info[bat_index].pseudo_ch));

                SDBMONSDB_UpdateONSChannelNumberWithBouquetChannel(
                    handle, &serv_loc, INVALID_ONS_PSUEDO_CHANNEL_NUMBER);

                status = ERROR;
            }
        }

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FindIntersectionOfBATAndStoredServices:",
            "chan[%d] bat_service_status[%d]",
            f_sdbm_bat_service_info[bat_index].pseudo_ch,
            f_sdbm_bat_service_info[bat_index].bat_service_status));

        if (status != OK) /* Removed service from BAT */
        {
            for (counter = bat_index;
                (counter < (f_sdbm_num_services_in_bat - 1)) &&
                (counter < EPGE_DVBSIM_MAX_NUM_SERVICES); counter++)
            {
                memcpy(&f_sdbm_bat_service_info[counter],
                    &f_sdbm_bat_service_info[counter + 1], sizeof(BAT_SERVICE_INFO));
            }

            f_sdbm_num_services_in_bat--;
        }
        else
        {
            bat_index++;
        }
    }

    return OK;
}

#ifdef FEATURE_HYBRID_SERVICE_LIST
static STATUS EnableScheduleInfo(_in_ USHORT bouquet_id)
{
    STATUS status = ERROR;
    USHORT counter = 0;
    USHORT start_index = 0;
    USHORT end_index = 0;
    BOUQUET_TYPE bouquet_type = 0;
    BAT_SERVICE_INFO *bat_service = f_sdbm_bat_service_info;

    status = APICommenceScheduleOrder(); /*  speeds up channel access */

    if (OK == status)
    {
        status = GetBouquetType(bouquet_id, &bouquet_type);
        if (OK == status)
        {
            if (BOUQUET_TYPE_SAT == bouquet_type)
            {
                start_index = 0;
                end_index = f_sdbm_num_sat_services_in_bat;
            }
            else if (BOUQUET_TYPE_IP == bouquet_type)
            {
                start_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES;
                end_index = start_index + f_sdbm_num_ip_services_in_bat;
            }

            for (counter = start_index; counter < end_index; counter++)
            {
                ScheduleInfoEnable((bat_service + counter), TRUE);
            }
        }

        APIFinishScheduleOrder();
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "EnableScheduleInfo:", "Return status = %u",status));

    return status;
}

/** Method to get the intilization data before starting the BAT list preparation
 */
static void GetBatInitializationData (USHORT bouquet_id, USHORT *start_index,
    USHORT *end_index, USHORT *max_num_services,
    BOUQUET_TYPE *bouquet_type, USHORT *old_num_services)
{
    STATUS status = ERROR;

    status = GetBouquetType(bouquet_id, bouquet_type);
    if (OK == status)
    {
        if (BOUQUET_TYPE_SAT == *bouquet_type)
        {
            *start_index = 0;
            *end_index = f_bat_service_shadow_info.num_sat_services_in_bat;
            *old_num_services = f_bat_service_shadow_info.num_sat_services_in_bat;
            *max_num_services = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES;
        }
        else if (BOUQUET_TYPE_IP == *bouquet_type)
        {
            *start_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES;
            *end_index = *start_index + f_bat_service_shadow_info.num_ip_services_in_bat;
            *old_num_services = f_bat_service_shadow_info.num_ip_services_in_bat;
            *max_num_services = EPGE_DVBSIM_MAX_NUM_IP_SERVICES;
        }
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "GetBatInitializationData", "returned : start_index[%d] end_index[%d]"
            "max_num_services[%d] bouquet_type[%d] old_num_services[%d]",
                *start_index, *end_index, *max_num_services, *bouquet_type,*old_num_services));
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "GetBatInitializationData","GetBouquetType return status is NOT_OK"));
    }
}

static STATUS GetBouquetType(USHORT bouquet_id, BOUQUET_TYPE *bouquet_type)
{
    STATUS status = ERROR;
    USHORT num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    USHORT active_bouquet_id = 0;

    active_bouquet_id = SDBMCONFIG_GetBouquetId();
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "GetBouquetType", "active_bouquet_id[%d]", active_bouquet_id));

    status = APIGetFrontEndTypes((FRONTEND_TYPE *)front_end_types, &num_of_front_end);
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "GetBouquetType",
        "APIGetFrontEndTypes status[%u] no_of_fe[%d]",
        status, num_of_front_end));

    if (OK == status)
    {
        /* If current box mode is pure IP, then set bouquet_type to BOUQUET_TYPE_IP */
        /* If current box mode is pure SAT, then set bouquet_type to BOUQUET_TYPE_SAT */
        /* If current box mode is Hybrid, then set bouquet_type based on bouquet recieved
        from Core and what SC is holding */
        if ((1 == num_of_front_end) && (active_bouquet_id == bouquet_id))
        {

            /* Here we will be refering to 0th index, as the number of FE is 1 */
            switch (front_end_types[0])
            {
                case IP_FRONTEND:
                    *bouquet_type = BOUQUET_TYPE_IP;
                    break;

                case SATELLITE_FRONTEND:    /* Fall Through */
                default:
                    *bouquet_type = BOUQUET_TYPE_SAT;
                    break;

            }
        }
        else if (active_bouquet_id == bouquet_id)
        {
            *bouquet_type = BOUQUET_TYPE_SAT;
        }
        else if ((active_bouquet_id + GetBouquetOffsetForHybrid()) == bouquet_id)
        {
            *bouquet_type = BOUQUET_TYPE_IP;
        }
        else
        {
            status = ERROR;
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "GetBouquetType",
        "status[%u] bouquet_type[%d]", status, *bouquet_type));

    return status;
}

/** Method updates hybrid_serv_info in the bat table if the service is hybrid */
static void UpdateHybridServiceInfo (USHORT bat_index)
{
    USHORT alternate_index = 0;
    STATUS status = NOT_OK;
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "UpdateHybridServiceInfo:", " "));

    /** If the service is hybrid service then clear the alternate_index field
     *  and update the delivery_type_mask from hybrid(HYBRID_SERVICE) to normal
     *  (either DELIVERY_TYPE_SAT or DELIVERY_TYPE_IP) of the other service and
     *  also clear the alternate index value of the other service
     */
    if (IsHybridService(bat_index, f_bat_service_shadow_info.bat_shadow_address))
    {
        alternate_index =
            f_bat_service_shadow_info.bat_shadow_address[bat_index].hybrid_serv_info.alternate_index;
        f_bat_service_shadow_info.bat_shadow_address[alternate_index].hybrid_serv_info.delivery_type_mask
            = f_bat_service_shadow_info.bat_shadow_address[alternate_index].hybrid_serv_info.delivery_type;
        f_bat_service_shadow_info.bat_shadow_address[alternate_index].hybrid_serv_info.alternate_index
            = INVALID_ALTERNATE_INDEX;

        /** ULive01923240: Newly added code to resolve channel migration issue
         *  Brief:
         *   For HYBRID box, ASTRO had a use case wherein they had to remove a service
         *   from the IP service list and add it to the SAT service list.
         *   When there is a service added to the SAT service list(this service
         *   has the service triplets same as that of the IP service removed) Engine
         *   receives a BAT update notification. On processing the same Engine tries to
         *   enable EIT for that service added using the core API APIEnableEitService().
         *   Here core checks whether the service is part of the IP service list cache
         *   mainted(by comparing the service ref with the cached IP service list).
         *   The cached IP service list is updated only at particular interval of time
         *   (6 hours for ASTRO).Now the STB has still not refreshed its IP service list
         *   cache hence, the service will still be present in the cache. Hence even though
         *   Engine had requested to enable the EIT assuming it to be a SAT service,
         *   CORE finds that it had already made enable EIT request for this IP service,
         *   doesnt make a request agian.
         *   Now when IP service List update happens, the service which got removed
         *   from the IP service list will be updated in the global cache f_ip_service_list_table
         *   maintained by CORE. There will not be any SAT list update done by Engine as well.
         *   As a result there will be EIT loss for that service even after IP Service list update.
         */
        if ((f_bat_service_shadow_info.bat_shadow_address[bat_index].serv_ref.service_id == f_bat_service_shadow_info.bat_shadow_address[alternate_index].serv_ref.service_id) &&
           (f_bat_service_shadow_info.bat_shadow_address[bat_index].serv_ref.transport_stream_id == f_bat_service_shadow_info.bat_shadow_address[alternate_index].serv_ref.transport_stream_id) &&
           (f_bat_service_shadow_info.bat_shadow_address[bat_index].serv_ref.original_network_id == f_bat_service_shadow_info.bat_shadow_address[alternate_index].serv_ref.original_network_id))
        {
            status = APICommenceScheduleOrder(); /* speeds up channel access */

            if (OK == status)
            {
                status = APIEnableEitService(&(f_bat_service_shadow_info.bat_shadow_address[alternate_index].serv_ref),EIT_SCHED);

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "UpdateHybridServiceInfo:", "APIEnableEitService status[%d]"
                    "alternate_index[%d] ServiceRef[%d %d %d] bat_index[%d]",
                    status, alternate_index,
                    f_bat_service_shadow_info.bat_shadow_address[alternate_index].serv_ref.service_id,
                    f_bat_service_shadow_info.bat_shadow_address[alternate_index].serv_ref.transport_stream_id,
                    f_bat_service_shadow_info.bat_shadow_address[alternate_index].serv_ref.original_network_id,
                    bat_index));

                APIFinishScheduleOrder();
            }
        }
    }

    /** Clear the hybrid service information */
    f_bat_service_shadow_info.bat_shadow_address[bat_index].hybrid_serv_info = NULL_HYB_SERVICE;
}

static SERVICE_DEL_SUB_TYPE GetIPServiceSubType(USHORT counter)
{
    SERVICE_DEL_SUB_TYPE sub_type;
    STATUS status;

    status = APIGetServiceDeliverySubType(&(f_bat_service_shadow_info.bat_shadow_address[counter].serv_ref),
                                            &sub_type);
    if(status != OK)
    {
        sub_type = SERVICE_DEL_SUB_TYPE_UNKNOWN;
    }
    return sub_type;
}

/** Method populates the hybrid service info in BAT service data array and
 *  returns the number of hyb services value as well
 */
static void PopulateHybridServiceInfo (BOUQUET_TYPE bouquet_type,
        USHORT counter, BAT_SERVICE_INFO *bat_info,
        USHORT *no_of_hyb_services)
{
    BAT_SERVICE_INFO *bat_table_entry = NULL;
    USHORT alternate_start_index = 0;
    USHORT alternate_end_index = 0;
    USHORT bat_index = 0;
    BOOLEAN found = FALSE;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "PopulateHybridServiceInfo:", "bouquet_type =%d counter[%d]",
        bouquet_type, counter));

        bat_table_entry = f_bat_service_shadow_info.bat_shadow_address;
    bat_table_entry[counter].hybrid_serv_info.alternate_index =
        INVALID_ALTERNATE_INDEX;

        if (bouquet_type == BOUQUET_TYPE_SAT)
        {
            bat_table_entry[counter].hybrid_serv_info.delivery_type
                = SERVICE_DELIVERY_TYPE_SAT;
            bat_table_entry[counter].hybrid_serv_info.delivery_type_mask
                = SERVICE_DELIVERY_TYPE_SAT;
            /*For satellite services there is no subtype*/
            bat_table_entry[counter].hybrid_serv_info.delivery_sub_type = SERVICE_DEL_SUB_TYPE_UNKNOWN;
            alternate_start_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES;
        alternate_end_index = alternate_start_index +
            f_bat_service_shadow_info.num_ip_services_in_bat;

            found = CheckIfPseudoChannelNoIsInBatTable(bat_info->pseudo_ch,
                alternate_start_index, alternate_end_index, &bat_index);
        }
        else if (bouquet_type == BOUQUET_TYPE_IP)
        {
            bat_table_entry[counter].hybrid_serv_info.delivery_type
                = SERVICE_DELIVERY_TYPE_IP;
            bat_table_entry[counter].hybrid_serv_info.delivery_type_mask
                = SERVICE_DELIVERY_TYPE_IP;
            bat_table_entry[counter].hybrid_serv_info.delivery_sub_type = GetIPServiceSubType(counter);
            alternate_start_index = 0;
        alternate_end_index = alternate_start_index +
            f_bat_service_shadow_info.num_sat_services_in_bat;

            found = CheckIfPseudoChannelNoIsInBatTable(bat_info->pseudo_ch,
                alternate_start_index, alternate_end_index, &bat_index);
        }
        if (found)
        {
            bat_table_entry[counter].hybrid_serv_info.alternate_index = bat_index;
        bat_table_entry[counter].hybrid_serv_info.delivery_type_mask =
            HYBRID_SERVICE;
            bat_table_entry[bat_index].hybrid_serv_info.alternate_index = counter;
        bat_table_entry[bat_index].hybrid_serv_info.delivery_type_mask =
            HYBRID_SERVICE;
            *no_of_hyb_services = *no_of_hyb_services + 1;

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "PopulateHybridServiceInfo:", "Services stored at [%d] & [%d] "
            "in BAT array are HYBRID services. Pseudo no of the services are[%d]"
            " no_of_hyb_services[%d]", counter,bat_index,
                bat_info->pseudo_ch, *no_of_hyb_services));
        }
}

/** Method returns a boolean value indicating whether or not the service is
 *  available in SATELITE or IP tables (based on start and end index).and also
 *  it returns the index(BAT service data array) value where the pseudo_ch exist
 */
static BOOLEAN CheckIfPseudoChannelNoIsInBatTable (USHORT pseudo_ch,
        USHORT start_index, USHORT end_index, USHORT *srv_index)
{
    USHORT counter = 0;
    BOOLEAN ch_found = FALSE;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "CheckIfPseudoChannelNoIsInBatTable:", "pseudo_ch=[%d] start_index=[%d]"
        "end_index=[%d]", pseudo_ch, start_index, end_index));

    if (srv_index != NULL)
    {
        for (counter = start_index; counter < end_index; counter++)
        {
            if (f_bat_service_shadow_info.bat_shadow_address[counter].pseudo_ch == pseudo_ch)
            {
                ch_found = TRUE;
                *srv_index = counter;
                break;
            }
        }

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "CheckIfPseudoChannelNoIsInBatTable:", "returned : srv_index[%d] "
            "ch_found[%d]", *srv_index, ch_found));
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "CheckIfPseudoChannelNoIsInBatTable: ",
            "output param srv_index is NULL"));
    }

    return ch_found;
}

/** Method returns max number of services based on service type.
 *  If the service delivery_type is DELIVERY_TYPE_IP then it returns
 *  f_sdbm_num_ip_services_in_bat else f_sdbm_num_sat_services_in_bat
 */
static USHORT GetMaxNumServices (USHORT srv_index)
{
    USHORT max_num_srv = 0;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetMaxNumServices:",
        "srv_index[%d]", srv_index));

    if (f_sdbm_bat_service_info[srv_index].hybrid_serv_info.delivery_type
        == SERVICE_DELIVERY_TYPE_IP)
    {
        max_num_srv = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES
            + f_sdbm_num_ip_services_in_bat;
    }
    else
    {
        max_num_srv = f_sdbm_num_sat_services_in_bat;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetMaxNumServices:",
        "returned : max_num_srv[%d]", max_num_srv));

    return max_num_srv;
}

/** Method returns true if the service available at bat_index in BAT array is
 *  hybrid service else it returns false.
 */
static  BOOLEAN IsHybridService (USHORT bat_index,
    BAT_SERVICE_INFO *bat_service_info)
{
    BOOLEAN is_hyb_srv = FALSE;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsHybridService:",
        "bat_index[%d]", bat_index));

    if (bat_service_info[bat_index].hybrid_serv_info.delivery_type_mask
        == HYBRID_SERVICE)
    {
        is_hyb_srv = TRUE;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsHybridService:",
        "returned : is_hyb_srv[%d]", is_hyb_srv));

    return is_hyb_srv;
}

/** Method updates  the alternet index of the hybrid service.
 *  First it gets the alternate index value of the service available at bat_index
 *  in BAT array and then it changes the alternate index position or value of the
 *  service available at alternate_index with the bat_index
 */
static  void UpdateAlternetIndex (USHORT bat_index)
{
    USHORT alternate_index =
        f_bat_service_shadow_info.bat_shadow_address[bat_index].hybrid_serv_info.alternate_index;
    f_bat_service_shadow_info.bat_shadow_address[alternate_index].hybrid_serv_info.alternate_index =
        bat_index;
}

/** Get the invalid pseudo number */
static  void GetInvalidPseudoChannelNumber (BOUQUET_TYPE bouquet_type,
        SERVICE_CHANNEL_NUM *pseudo_ch)
{
    USHORT alternate_start_index = 0;
    USHORT alternate_end_index = 0;
    USHORT count = 0;

        if (bouquet_type == BOUQUET_TYPE_SAT)
        {
            alternate_start_index = EPGE_DVBSIM_MAX_NUM_SATELLITE_SERVICES;
        alternate_end_index = alternate_start_index +
            f_bat_service_shadow_info.num_ip_services_in_bat;
        }
        else if (bouquet_type == BOUQUET_TYPE_IP)
        {
            alternate_start_index = 0;
            alternate_end_index = f_bat_service_shadow_info.num_sat_services_in_bat;
        }

    /* Loop to get the last assigned invalid pseudo channel number, if there is
       any else it will be client defined value*/
        for (count = alternate_start_index; count < alternate_end_index; count++)
        {
            if (*pseudo_ch <= f_bat_service_shadow_info.bat_shadow_address[count].pseudo_ch)
            {
                *pseudo_ch = f_bat_service_shadow_info.bat_shadow_address[count].pseudo_ch + 1;
            }
        }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "GetInvalidPseudoChannelNumber: ", "returned pseudo_ch[%d]", *pseudo_ch));
}
#endif /* FEATURE_HYBRID_SERVICE_LIST */

static void UpdateBatServiceInfo(PL_APP_NEW_BAT_SUB_TABLE *app_bat_payload)
{
    /*Update the base-copy when the first Bat is received */
    if (f_is_bat_update_received_on_bootup == FALSE)
    {
        /* Sync global bat-info and shadow-info*/
        UpdateBatServiceInfoOnBootup(INVALID_SDBM_CLIENT_HANDLE, app_bat_payload);
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_ProcessNewBAT:",
            "Initial Batupdate is succeed"));
    }
    else /*Update the base copy when further bat is received */
    {
        app_bat_payload->waiting_for_sync = TRUE;

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBATDB_ProcessNewBAT:",
            "Further Bat-update is succeed"));
    }

    /* Stores the latest bat update info to notify the status to
    client, when EVENT_SDBM_BAT_UPDATED event is being processed*/
    memcpy((void*)&f_previous_bat_payload, (void*)app_bat_payload,
    sizeof(PL_APP_NEW_BAT_SUB_TABLE));

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SDBMBATDB_ProcessNewBAT:",
        "app_bat_payload->bouquet_id[%d],app_bat_payload->is_bat_changed[%d],"
        "app_bat_payload->list_size[%d], app_bat_payload->waiting_for_sync[%d]",
        app_bat_payload->bouquet_id,app_bat_payload->is_bat_changed,
        app_bat_payload->list_size,app_bat_payload->waiting_for_sync));
}

/* Method tells whether EIT should be scheduled or not for the given service */
static BOOLEAN IsEITScheduleAllowedForFTAInBouquet(_in_ SERVICE_REF *serv_ref)
{
    BOOLEAN schedule_eit = TRUE;

    if (FALSE == CLIENT_IsEITEnabledForThirdPartyServicesInBouquet())
    {
        if (FALSE == IsBroadcasterNetworkService(serv_ref->original_network_id))
        {
            schedule_eit = FALSE;

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsEITScheduleAllowedForFTAInBouquet:",
            " Not scheduling EIT for 3rd party service"));
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsEITScheduleAllowedForFTAInBouquet:"," Returns [%d]", schedule_eit));
    return schedule_eit;
}

/*Method tells whether service belongs to broadcaster network or not*/
static BOOLEAN IsBroadcasterNetworkService(_in_ USHORT given_nw_id)
{
    STATUS status = ERROR;
    UBYTE count = 0;
    USHORT nv_nw_id = 0;
    USHORT *nw_ids = NULL;
    UBYTE no_of_nw_ids = 0;
    USHORT test_nw_id = 0;
    BOOLEAN is_brodcaster_nw_srv = FALSE;

    nv_nw_id = SDBMCONFIG_GetNetworkId();
    status = CLIENT_GetTestNetworkId(&test_nw_id);
    if ((status == OK) && (nv_nw_id == test_nw_id))
    {
        /*Condition checks the n/w id value with test_network_id */
        if (test_nw_id == given_nw_id)
        {
            is_brodcaster_nw_srv = TRUE;
        }
    }
    else
    {
        status = CLIENT_GetBroadcasterNetworkIdList(&nw_ids, &no_of_nw_ids);
        if (status == OK)
        {
            for(count = 0; count < no_of_nw_ids; count++)
            {
                /*Condition checks the n/w id value with client network id list*/
                if ((nw_ids[count] != 0) && (nw_ids[count] == given_nw_id))
                {
                    is_brodcaster_nw_srv = TRUE;
                    break;
                }
                /*Condition checks the n/w id value with RAM cached value f_nit_table_network_id */
                else if ((nw_ids[count] == 0) && (given_nw_id == f_sdbm_nit_table_network_id))
                {
                    is_brodcaster_nw_srv = TRUE;
                    break;
                }
            }
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsBroadcasterNetworkService:", " Returns [%d]", is_brodcaster_nw_srv));
    return is_brodcaster_nw_srv;
}

/******************************************************************************
* Methods used to manage the shadow memory
******************************************************************************/
static STATUS InitShadowMemory(void)
{
    STATUS status = ERROR;

    /** During bootup,when the first bat-update is received , the shadow buffer
    will not be created .It will be done next bat updates **/
    if (f_is_bat_update_received_on_bootup == FALSE)
    {
        f_bat_service_shadow_info.bat_shadow_address = f_sdbm_bat_service_info;
        status = OK;
    }
    else
    {
        /*----------------Handling of Multiple batUpdate------------------------
        Important Note: Handling of ShadowMemory during multiple batUpdate received
        on bootup or runtime based on the belw usecase
        Case 1: If multiple batupdates is reveived before the shadow memory mapping
                is processed ,same shadow memory will be used for further batupdate
        Case 2: If multiple batupdates is reveived after shadow memory mapping
                is processed , new shadow buffer will be used for further batupdate
        -----------------------------------------------------------------------*/
        if (f_bat_service_shadow_info.in_progress == FALSE)
        {
            f_bat_service_shadow_info.bat_shadow_address = CreateShadowMemory();

            if (f_bat_service_shadow_info.bat_shadow_address != NULL)
            {
                /*Initilaise the shadow copy with base bat-info*/
                UpdateShadowInfo();
                f_bat_service_shadow_info.in_progress = TRUE;
                status = OK;
            }
            else
            {
                /* Fatal Error:If shadow memory is not created */
                SDBM_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                    "InitShadowMemory", "CreateShadowMemory- shadow address NULL"));
            }
        }
        else
        {
            SDBM_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "InitShadowMemory", "Existing shadow memory will be used"));
        }

    }
    SDBM_MSG ((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
           "InitShadowMemory: ", "f_bat_service_shadow_info.bat_shadow_address  [%p],"
           "f_sdbm_bat_service_info [%p]", f_bat_service_shadow_info.bat_shadow_address,
           f_sdbm_bat_service_info));

    return status;
}

/* Copy and destroy the shadow memory */
static STATUS CopyAndDestroyShadowMemory(void)
{
    STATUS status = ERROR;

#ifdef SDBM_ENABLE_BAT_INFO_DBG
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "\n Before Mapping: ", "Bat info"));
    PrintShadowInfo();
#endif /*SDBM_ENABLE_BAT_INFO_DBG*/

    status = CopyShadowDBToBaseDB();
    status |= DestroyShadowMemory();

    return status;
}

static STATUS CopyShadowDBToBaseDB(void)
{
    STATUS status = ERROR;

    if (f_bat_service_shadow_info.bat_shadow_address != NULL)
    {
        /* Copy service info from shadow buffer to base*/
        memcpy((void*)f_sdbm_bat_service_info,
            (void*)f_bat_service_shadow_info.bat_shadow_address,
            ((sizeof(BAT_SERVICE_INFO)* EPGE_DVBSIM_MAX_NUM_SERVICES)));

        /* Map num of service info from shadow copy to base copy*/
        UpdateBaseInfo();
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "CopyShadowDBToBaseDB: ", "succeed"));
        status = OK;
    }
    return status;
}

static STATUS DestroyShadowMemory(void)
{
    STATUS status = ERROR;

    if (f_bat_service_shadow_info.bat_shadow_address != NULL)
    {
        /* Destory shadow buffer */
        APIFree(f_bat_service_shadow_info.bat_shadow_address);
        f_bat_service_shadow_info.bat_shadow_address = NULL;

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "DestroyShadowMemory: ", "succeed"));
        status = OK;
    }
    f_bat_service_shadow_info.in_progress = FALSE;

    return status;
}

static void UpdateShadowInfo(void)
{
    f_bat_service_shadow_info.num_services_in_bat = f_sdbm_num_services_in_bat;

#ifdef FEATURE_HYBRID_SERVICE_LIST
    f_bat_service_shadow_info.num_ip_services_in_bat = f_sdbm_num_ip_services_in_bat;
    f_bat_service_shadow_info.num_sat_services_in_bat = f_sdbm_num_sat_services_in_bat;
#endif /* FEATURE_HYBRID_SERVICE_LIST*/

}

static void UpdateBaseInfo(void)
{
    f_sdbm_num_services_in_bat = f_bat_service_shadow_info.num_services_in_bat;

#ifdef FEATURE_HYBRID_SERVICE_LIST
    f_sdbm_num_ip_services_in_bat = f_bat_service_shadow_info.num_ip_services_in_bat;
    f_sdbm_num_sat_services_in_bat = f_bat_service_shadow_info.num_sat_services_in_bat;
#endif /* FEATURE_HYBRID_SERVICE_LIST*/

}

/* Create a shadow memory */
static BAT_SERVICE_INFO* CreateShadowMemory(void)
{
    BAT_SERVICE_INFO *shadow_address = NULL;

    shadow_address = (BAT_SERVICE_INFO*)APIMalloc((sizeof(BAT_SERVICE_INFO)* EPGE_DVBSIM_MAX_NUM_SERVICES));
    if (shadow_address != NULL)
    {
        /* As Lock is acquired already we are proceeding for copy */
        memcpy(shadow_address, f_sdbm_bat_service_info,
            (sizeof(BAT_SERVICE_INFO)* EPGE_DVBSIM_MAX_NUM_SERVICES));
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "CreateShadowMemory: ", "shadow_address [%p]",
            f_bat_service_shadow_info.bat_shadow_address));
    }
    return shadow_address;
}

/** This function is used to map the Global shadow info to base copy
when the first Bat update arrived from core during bootup/runtime **/
static STATUS UpdateBatServiceInfoOnBootup(SDBM_CLIENT_HANDLE handle,
    PL_APP_NEW_BAT_SUB_TABLE *bat_payload)
{
    STATUS status = ERROR;
    /*Initilaise the bat global info from shadow */
    UpdateBaseInfo();
    status |= HandleBATUpdated(handle, bat_payload);
    /* It is used to identify processing of bat updates is done on bootup*/
    f_is_bat_update_received_on_bootup = TRUE;
    bat_payload->waiting_for_sync = FALSE;

#ifdef SDBM_ENABLE_BAT_INFO_DBG
    PrintBatInfo();
#endif /*SDBM_ENABLE_BAT_INFO_DBG*/

    return status;
}

/* Do post processing of BAT update*/
static STATUS HandleBATUpdated(SDBM_CLIENT_HANDLE handle,
    PL_APP_NEW_BAT_SUB_TABLE *previous_bat_status)
{
    STATUS status = OK;
    UBYTE version_number = 0;

    if ((CLIENT_GetEITSource() & EIT_SOURCE_BAT) == EIT_SOURCE_BAT)
    {
#ifdef FEATURE_HYBRID_SERVICE_LIST
        status |= EnableScheduleInfo(previous_bat_status->bouquet_id);
#else
        status |= SDBMBATDB_EnableAllEITScheduleInfo();
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
    }

    if (CLIENT_IsPostProcessingRequiredForCableScan() == TRUE)
    {
        status |= FindIntersectionOfBATAndStoredServices(handle);
        status |= SDBMONSDB_ReOrderONServicesAccordingToBAT(handle);
    }

    status |= SDBMHELPERS_GetCurrentTableVersion(BAT, &version_number);
    if (OK == status)
    {
        status = SDBMONSDB_RefreshOnBatUpdate(handle, version_number);
    }

    if (previous_bat_status->is_bat_changed == TRUE)
    {
        SDBMBATDB_InitialiseFavouriteInfoInDb(TRUE);
        SDBMBATDB_InitialiseBlockedInfoInDb(TRUE);
#ifdef FEATURE_SKIPPED_SERVICE
        SDBMBATDB_InitialiseSkippedInfoInDb(TRUE);
#endif /* FEATURE_SKIPPED_SERVICE */
        status = OK;
    }
#ifdef FEATURE_EPG_COLOURING
    status |= SDBMBATDB_UpdateServiceEnabledData();
#endif

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
    SDBMBATDB_UpdateSkipChannelList();
#endif

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "HandleBATUpdated: ", "status [%d]", status));
    return status;
}

/*****************************************************************************/
/*                      DEBUG & HELPER FUNCTIONS                             */
/*****************************************************************************/

#ifdef SDBM_ENABLE_BAT_INFO_DBG
static void PrintBatInfo(void)
{
    CoreDebug((" --------------------- BAT BASE-SERVICE INFO ---------------------\n"));
    PrintInfo(f_sdbm_bat_service_info);
    CoreDebug(("------------------ END OF BAT BASE-SERVICE INFO ------------------\n"));
}

static void PrintShadowInfo(void)
{
    CoreDebug(("--------------------- BAT-SHADOW INFO ---------------------\n"));
    PrintInfo(f_bat_service_shadow_info.bat_shadow_address);
    CoreDebug(("--------------------- END OF BAT-SHADOW INFO ---------------------\n"));
}

static void PrintInfo(BAT_SERVICE_INFO* bat_table)
{
  USHORT ser_index = 0;
  if (bat_table == NULL)
  {
    CoreDebug("In valid pointer access ");
    return;
  }

  for ( ser_index = 0 ; ser_index < MAX_NUM_SERVICES_DBG; ser_index++)
  {
    CoreDebug("Index[%02d]:ps_ch[%05d],SerRef[%03d:%03d:%03d],Type[%03d],status[%d],info[%d],found[%d]\n",
        ser_index, bat_table[ser_index].pseudo_ch,
        bat_table[ser_index].serv_ref.service_id,
        bat_table[ser_index].serv_ref.transport_stream_id,
        bat_table[ser_index].serv_ref.original_network_id,
        bat_table[ser_index].serv_type, bat_table[ser_index].serv_status,
        bat_table[ser_index].serv_user_info, bat_table[ser_index].bat_service_status);
  }
}
#endif /* SDBM_ENABLE_BAT_INFO_DBG */

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
static void  DeFragmentBATServiceList(_in_ USHORT start_skip_index)
{
	USHORT bat_index = 0;
	USHORT temp_slot = start_skip_index;
	USHORT total_num_services = f_sdbm_num_services_in_bat;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "DeFragmentBATServiceList: ", "Start Skip Index [%d]", start_skip_index));

	for (bat_index = start_skip_index; bat_index < f_sdbm_num_services_in_bat; bat_index++)
	{
		/* Skip Services would have been reset in UpdateSkipChannelList and its pseudo ch no 
				would be set to SERV_NULL_PSEUDO */
		if (f_sdbm_bat_service_info[bat_index].pseudo_ch == SERV_NULL_PSEUDO)
		{
			--total_num_services;
			continue;
		}
		else
		{
			memcpy(&f_sdbm_bat_service_info[temp_slot],
	                		&f_sdbm_bat_service_info[bat_index], sizeof(BAT_SERVICE_INFO));
			temp_slot++;
		}
	}

	/* Reset the extra services in BAT */
	bat_index = total_num_services;
	while (bat_index < f_sdbm_num_services_in_bat)
	{
		memset((void*)&f_sdbm_bat_service_info[bat_index], 0 , sizeof(BAT_SERVICE_INFO));
		f_sdbm_bat_service_info[bat_index].pseudo_ch = SERV_NULL_PSEUDO;
		f_sdbm_bat_service_info[bat_index].serv_ref = NULL_SERVICE;
		bat_index++;
	}
	f_sdbm_num_services_in_bat = total_num_services;
}
#endif

static void SortBasedOnGenreOrder(USHORT *cache_index,USHORT end_index)
{
    USHORT base_index = 0;
    USHORT curr_index = 0;

    for(base_index = 0; base_index < end_index; base_index++)
    {
        if(cache_index[base_index] == INVALID_INDEX)
        {
            for(curr_index = base_index+1; curr_index < end_index; curr_index++)
            {
                if(cache_index[curr_index] != INVALID_INDEX)
                {
                    cache_index[base_index] = cache_index[curr_index];
                    cache_index[curr_index] = INVALID_INDEX;
                    break;
                }
            }
        }
    }
}

#ifdef FEATURE_HYBRID_SERVICE_LIST
static USHORT GetBouquetOffsetForHybrid(void)
{
    USHORT offset = 0;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    BOOLEAN use_offset = TRUE;

    if (OK == APIGetFrontEndTypes((FRONTEND_TYPE *)front_end_types, &num_of_front_end))
    {
        /* If only IP frontend is set then check whether offset need to be added based on client config */
        if ((1== num_of_front_end) && (IP_FRONTEND == front_end_types[0]))
        {
            use_offset = CLIENT_UseBouquetOffsetForIPMode();
        }
    }

    if (TRUE == use_offset)
    {
        offset = CLIENT_GetBouquetOffsetForHybrid();
    }

    return offset;
}
#endif /* FEATURE_HYBRID_SERVICE_LIST*/

static void InitServiceInfoGlobals(void)
{
    USHORT counter = 0;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "InitServiceInfoGlobals",
        "Entry"));

    memset( f_sdbm_bat_service_info, 0, EPGE_DVBSIM_MAX_NUM_SERVICES *
        sizeof(BAT_SERVICE_INFO));

    /* Initialise all the pseudo channel num with SERV_NULL_PSEUDO to restrict
    pseudo channel no 0 by default. */
    while (counter < EPGE_DVBSIM_MAX_NUM_SERVICES)
    {
        f_sdbm_bat_service_info[counter].pseudo_ch = SERV_NULL_PSEUDO;
        f_sdbm_bat_service_info[counter].hybrid_serv_info = NULL_HYB_SERVICE;
        counter++;
    }

    /* Clearing cache of num of services info */
    f_sdbm_num_services_in_bat = 0;
#ifdef FEATURE_HYBRID_SERVICE_LIST
    f_sdbm_num_sat_services_in_bat = 0;
    f_sdbm_num_ip_services_in_bat = 0;
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

    /* Clearing cache of information in shadow memory */
    memset( &f_bat_service_shadow_info, 0, sizeof(BAT_SERVICE_SHADOW_INFO));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "InitServiceInfoGlobals",
        "Exit"));
}

static void CheckIfServiceIdIsInDb(_in_ USHORT service_id,
    _out_ BOOLEAN *ch_found, _out_ USHORT *bat_index)
{
    USHORT counter = 0;
    USHORT end_index = f_sdbm_num_services_in_bat;

    for (counter = 0; counter < end_index; counter++)
    {
        if (service_id == f_sdbm_bat_service_info[counter].serv_ref.service_id)
        {
            *ch_found = TRUE;
            *bat_index = counter;
            break;
        }
    }
}

static BOOLEAN ProcessMatchTransponderServices(SERVICE_REF *service_ref, 
        EPG_SERVICE_LIST_FILTER *filter)
{
    BOOLEAN add_to_filtered_list = FALSE;

    if (service_ref->original_network_id == filter->match_transport_ref.original_network_id &&
        service_ref->transport_stream_id == filter->match_transport_ref.transport_stream_id)
    {
        add_to_filtered_list = TRUE;
    }

    return add_to_filtered_list;
}
