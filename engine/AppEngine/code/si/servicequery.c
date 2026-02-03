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
*  Task/Module Name    :  Service Query Module                                *
*  File Name           :  ServiceList.c                                       *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.47  $$Author:   surendras  $$Date:   Jul 19 2007 17:17:54  $*
*                                                                             *
******************************************************************************/
#include "type.h"

#include <string.h>
#include <ctype.h>

#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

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

/* AppEngine includes */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "system.h"
#include "blocked.h"
#include "onsim.h"
#include "autofav.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "profile.h"
#include "servicequery.h"
#include "onstore.h"
#include "streamstate.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif
#include "clientdef.h"
#include "sdbm.h"
/* For Logger */
#include "applog.h"


#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_SERVICEQUERY_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

/* Macros and constants */

#define INVALID_SERVICE_LIST_INDEX      (0xFF)

#define INVALID_CACHE_INDEX (0xFFFF)

/*Stack size of sorted List*/
#define STACKSIZE                 (100)

/* Discontinue quicksort algorithm when partition gets below this size. */
#define MAX_THRESH                (5)

#define MAX_SERVICE_NAME_LEN      (255)

#define INVALID_SERVICE_LIST_SIZE (0xFFFF)

#define INVALID_SERVICE_INDEX (0xFFFF)

/*Status returned by the compare functions */
typedef enum _COMPARE_STATUS
{
    COMPARE_STATUS_SMALLER = -1,
    COMPARE_STATUS_EQUAL = 0,
    COMPARE_STATUS_GREATER = 1
}COMPARE_STATUS;

/* Enum's to refer the Sorted Genaral sub list's index */
typedef enum _GENERAL_EPG_SUB_LIST_INDEX
{
    GENERAL_EPG_SUB_LIST_BROADCASTER_INDEX   = 0,
    GENERAL_EPG_SUB_LIST_ONS_INDEX   = 1,
    GENERAL_EPG_SUB_LIST_FAV_INDEX   = 2
}GENERAL_EPG_SUB_LIST_INDEX;

/* Enum's to refer the Sorted Genaral sub list's index */
typedef enum _USER_LIST_SOURCE_TYPE
{
    USER_LIST_SOURCE_TYPE_BLOCK           = 1,
    USER_LIST_SOURCE_TYPE_FAVOURITE       = 2,
    USER_LIST_SOURCE_TYPE_PROFILE_SERVICE = 3,
    USER_LIST_SOURCE_TYPE_AUTO_FAV        = 4
#ifdef FEATURE_SKIPPED_SERVICE
    , USER_LIST_SOURCE_TYPE_SKIPPED_SERVICE = 5
#endif /* FEATURE_SKIPPED_SERVICE */
}USER_LIST_SOURCE_TYPE;

/*structure used to store stack elements */
typedef struct _STACK
{
    USHORT  low;
    USHORT  high;
}STACK;

/*Stack to push and pop the elements while sorting*/
typedef struct _SORT_STACK
{
    SHORT    top;
    STACK    stack[STACKSIZE];
}SORT_STACK;

/*Function pointer to the compare function*/
typedef COMPARE_STATUS (*CompareService)(_in_ SORT_DATA  *index1, _in_ SORT_DATA  *index2);

/* Global variables */

static EPG_SERVICE_LIST f_service_list[EPGE_MAX_EPG_SERVICE_LIST];

#if (defined EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED && defined EPGENGINE_CHANNEL_NO_BASED_SORTING_SUPPORTED)
 #define EPGE_MAX_SORTED_LIST     (2)
 static EPG_SERVICE_LIST_SORTED_DATABASE f_sorted_list[EPGE_MAX_SORTED_LIST];
#elif (defined EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED || defined EPGENGINE_CHANNEL_NO_BASED_SORTING_SUPPORTED)
 #define EPGE_MAX_SORTED_LIST     (1)
 static EPG_SERVICE_LIST_SORTED_DATABASE f_sorted_list[EPGE_MAX_SORTED_LIST];
#else
 #define EPGE_MAX_SORTED_LIST     (0)
 static EPG_SERVICE_LIST_SORTED_DATABASE *f_sorted_list = NULL;
#endif

#ifdef EPGENGINE_SORTING_SUPPORTED
static SORT_STACK  f_sort_stack = {0};
#endif

#ifdef EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED

typedef UBYTE SERVICE_NAME[MAX_SERVICE_NAME_LEN];
static SERVICE_NAME  f_serv_name_cache[EPGE_DVBSIM_MAX_NUM_SERVICES];
static BOOLEAN f_sdt_table_load_status = FALSE;

#endif

/* Internal function prototypes */

static STATUS
    GetGeneralEPGServiceList(_in_out_ EPG_SERVICE_LIST   *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria);

static void RemoveBroadcasterServicesFromCompositeList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
        _in_ UBYTE filter_count, _in_ UBYTE serv_list_index, _out_ USHORT *list_size);

static STATUS
    GetFavouriteEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list,
        _out_ EPG_SERVICE_LIST_STATUS *list_status, _in_ LIST_SORT_CRITERIA *criteria);

static STATUS
    GetBlockEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria);

static void PrintServiceList(EPG_SERVICE_LIST   *serv_list);

static STATUS
    GetProfileEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria);

static STATUS
    GetAutoFavouriteEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria);

static STATUS
    GetCategoryEPGServiceList(_in_out_ EPG_SERVICE_LIST  *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
         _in_ LIST_SORT_CRITERIA *criteria);

static STATUS
    GetOtherNetworkSearchEPGServiceList(_in_out_ EPG_SERVICE_LIST    *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria);

static STATUS
    GetOtherNetworkStoredEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria);

static STATUS
    PopulateFilteredFavouriteEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                                _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list);

static STATUS
    PopulateFilteredBlockEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list);

static STATUS
    PopulateFilteredProfileEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list);

#ifdef FEATURE_SKIPPED_SERVICE
static STATUS
    GetSkippedEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria);

static STATUS
    PopulateFilteredSkippedEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list);
static STATUS SkippedServiceFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
    _in_ LIST_SORT_CRITERIA *criteria);

static BOOLEAN IsSkippedEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN
    FindServiceInSkippedServiceEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index);

#endif /* FEATURE_SKIPPED_SERVICE */

static STATUS
    PopulateFilteredCategoryEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list,
                                              _in_ LIST_SORT_CRITERIA *criteria);

#ifdef FEATURE_AUTO_FAVOURITES
static STATUS
    PopulateFilteredAutoFavouriteEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA *criteria);
#endif

static STATUS
    PopulateFilteredOtherNetworkSearchEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list);

static STATUS
    PopulateFilteredStoredOtherNetworkServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list);

static STATUS PopulateSortedFilteredStoredOtherNetworkServiceList(
    _in_ USHORT serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST  *serv_list,
    _in_ LIST_SORT_CRITERIA *criteria);

static STATUS PopulateFilteredGenereralEPGServiceList(_in_ UBYTE serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
    _out_ EPG_SERVICE_LIST *serv_list);

/*Function to get the index of existing ServiceList from ServiceList array*/
static BOOLEAN
    CheckIfServiceListAlreadyExist(_in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count, _in_ UBYTE list_cat,
                                        _out_ UBYTE *serv_list_index, _in_ LIST_SORT_CRITERIA   *criteria);

/*Function to get the index of new ServiceList from ServiceList array*/
static STATUS
    GetNewServiceListindex(_out_ UBYTE *serv_list_index);

static BOOLEAN FindServiceInGeneralEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id ,
    _out_ USHORT *service_index);

static BOOLEAN
    FindServiceInFavouriteEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index);

static BOOLEAN
    FindServiceInGeneralFavouriteEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index);

static BOOLEAN
    FindServiceInBlockEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index);

static BOOLEAN
    FindServiceInCategoryEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index);

static BOOLEAN
    FindServiceInOtherNetworkSearchEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index);

static BOOLEAN
    FindServiceInBroadcasterList(_in_ LOCATOR locator, _in_ USHORT serv_index);

static BOOLEAN
    FindServiceInOtherNetwork(_in_ LOCATOR locator, _in_ EPG_SERVICE_LIST_CATEGORY list_cat, _in_ USHORT serv_index);

static BOOLEAN
    FindServiceInAutoFavEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index);

static STATUS GetActualIndexFromFilteredListIndex(_in_ UBYTE list_id, _in_ USHORT service_index, _out_ USHORT *serv_index,
    _out_ SERVICE_BELONGS_TO *belong_to, _in_ EPG_SERVICE_LIST_CATEGORY list_cat, _out_ USHORT *fav_nv_slot, _out_ USHORT *ch_num);

static void GetActualIndexFromCategoryListIndex(_in_ UBYTE list_id, _in_ USHORT service_index, _out_ USHORT *serv_index,
    _out_ SERVICE_BELONGS_TO *belong_to);

static void GetActualIndexFromStoredListIndex(_in_ UBYTE list_id, _in_ USHORT service_index, _out_ USHORT *serv_index,
     _out_ SERVICE_BELONGS_TO *belong_to);

static STATUS getGeneralEpgServiceSubList(_in_ UBYTE list_id, _in_ USHORT serv_index,
    _out_ GENERAL_EPG_SERVICE_SUB_LIST **gen_sub_list, _out_ USHORT *list_serv_index);

static STATUS GetServiceQueryInfoFromGeneralServiceList(_in_ UBYTE list_id,
    _in_ USHORT service_index, _out_ SERVICE_BELONGS_TO *type,
    _out_ USHORT *serv_index, _out_ USHORT *list_serv_index,
    _out_ GENERAL_EPG_SERVICE_SUB_LIST **sub_list,
    _out_ SERVICE_CHANNEL_NUM *channel_number);

static void AssignFavouriteChannelNumber(_in_ USHORT fav_nv_slot, _in_ UBYTE user_id,
    _in_out_ EPG_SERVICE_INFO *serv_info);

static STATUS GetGeneralSubListIndex (_in_ GENERAL_EPG_SERVICE_LIST *general_serv_list,
    _in_ GENERAL_EPG_SERVICE_LIST_SUB_TYPE sublist_type, _out_ UBYTE *list_index);

static STATUS FavFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count, _in_ LIST_SORT_CRITERIA *criteria);

static STATUS BlockedFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count, _in_ LIST_SORT_CRITERIA *criteria);

static STATUS ProfileServiceFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
    _in_ LIST_SORT_CRITERIA *criteria);

static STATUS AutoFavFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count, _in_ LIST_SORT_CRITERIA *criteria);

static STATUS OtherNetworkSearchErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
    _in_ LIST_SORT_CRITERIA *criteria);

static BOOLEAN IsOtherNetworkStoredEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA *criteria);

static BOOLEAN IsOtherNetworkSearchEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN IsServiceGenreEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN IsBlockedEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN IsProfileEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN IsFavEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
     _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA *criteria);

static BOOLEAN IsAutoFavouriteSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
                    _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN GetGeneralEPGServiceListProp(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _out_ EPG_SERVICE_LIST *serv_list);

static void GetFilterPropertyStatusMask(_in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
    _out_ ULONG *filter_property_mask);

static void GetEPGServiceListType(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
    _out_ EPG_SERVICE_LIST *serv_list);

static void PrintEPGSerivceFilterDump(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ USHORT filter_count);

static void PrintEPGSerivceListStatisticDump(_in_ EPG_SERVICE_LIST *epg_ser_list,
    _out_ USHORT list_count);

static STATUS PopulateSortedFilteredFavouriteEPGServiceList(_in_ USHORT serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ USHORT filter_count,
    _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA   *criteria);

static STATUS PopulateSortedFilteredCategoryEPGServiceList(_in_ USHORT serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
    _out_ EPG_SERVICE_LIST  *serv_list, _in_ LIST_SORT_CRITERIA *criteria);

static STATUS PopulateSortedFilteredGenereralEPGServiceList(_in_ UBYTE serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
    _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA *criteria);

static BOOLEAN FindServiceInUnSortedGeneralEPGServiceList(_in_ LOCATOR locator,
    _in_ UBYTE list_id , _out_ USHORT *service_index);

static BOOLEAN FindServiceInSortedGeneralEPGServiceList(_in_ LOCATOR locator,
    _in_ UBYTE list_id , _out_ USHORT *service_index);

static BOOLEAN FindServiceInOtherNetworkStoredEPGServiceList(_in_ LOCATOR locator,
    _in_ UBYTE list_id , _out_ USHORT *service_index);

static BOOLEAN FindServiceInSortedGeneralFavouriteEPGServiceList(_in_ SERVICE_CHANNEL_NUM pseudo_ch ,
    _in_ UBYTE list_id , _out_ USHORT *service_index);

static BOOLEAN
    FindServiceInSortedGeneralEPGServiceListFromChannelNumber(
        _in_ SERVICE_CHANNEL_NUM pseudo_ch,_in_ UBYTE list_id, _out_ USHORT *service_index);

static BOOLEAN
    FindServiceInProfileEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index);

static STATUS GetServiceQueryInfoFromSortedDGeneralServiceList(_in_ UBYTE list_id,
    _in_ USHORT service_index,_out_ SERVICE_BELONGS_TO *type,
    _out_ USHORT *serv_index,  _out_ BOOLEAN *is_fav_chan,
    _out_ USHORT *fav_nv_slot, _out_ SERVICE_CHANNEL_NUM *channel_number);

static void  GetServiceQueryInfoFromGeneralServiceListAtIndex(_in_ UBYTE list_id,
    _in_ USHORT service_index, _out_ SERVICE_BELONGS_TO *type, _out_ USHORT *serv_index,
    _out_ USHORT *fav_nv_slot, _out_ BOOLEAN *is_fav_chan, _out_ SERVICE_CHANNEL_NUM *channel_number);

static STATUS GetServiceListProperty(_in_out_ EPG_SERVICE_LIST *serv_list,
    _in_ LIST_SORT_CRITERIA *criteria);

static STATUS GetSortedDataBase(_in_ LIST_SORT_TYPE  type,
    _out_ EPG_SERVICE_LIST_SORTED_DATABASE  **sorted_db);

#if (defined _DEBUG || defined EPGENGINE_CHANNEL_NO_BASED_SORTING_SUPPORTED)
static STATUS GetChannelNumberAtIndex(_in_ SORT_DATA  *list_index,
    _out_ SERVICE_CHANNEL_NUM *chan_num);
#endif

static BOOLEAN isFavouriteFilterSet(_in_ UBYTE list_id);

static STATUS ValidateSortListQuery(_in_ LIST_SORT_CRITERIA *criteria);

static BOOLEAN FindServiceByValidChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
    _in_ UBYTE list_id , _out_ USHORT *service_index);

static BOOLEAN FindService(_in_ EPG_SERVICE_INFO *serv_info, _in_ UBYTE list_id, _out_ USHORT *service_index);

static STATUS RemoveAllOtherNetworkStoredServices(_in_ UBYTE list_id);

static BOOLEAN FindServiceByInvalidChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id , _out_ USHORT *service_index);

static STATUS GetUserIDFromListID (_in_ UBYTE list_id, _out_ UBYTE *user_id);

static void DestroyGeneralEPGServiceList(_in_ UBYTE list_id);

/***********************Sorting related static functions************************/

static void RemoveDvbCharecter(_in_ UBYTE* str, _out_ UBYTE* cleanName);

#ifdef EPGENGINE_SORTING_SUPPORTED

static STATUS  GetFreeSortedDataBaseIndex(_in_ LIST_SORT_TYPE list_type, _out_ UBYTE *db_index);

static void InitDVBSortServiceList(_in_out_ USHORT *main_index,
    _out_ EPG_SERVICE_LIST_SORTED_DATABASE *sorted_list);

static void InitONSSortServiceList(_in_out_ USHORT *main_index,
    _out_ EPG_SERVICE_LIST_SORTED_DATABASE *sorted_list);

 static void InitFavouriteSortServiceList(_in_out_ USHORT *main_index,
        _out_ EPG_SERVICE_LIST_SORTED_DATABASE *sorted_list);

static void Sort( _in_out_ EPG_SERVICE_LIST_SORTED_DATABASE *sort_list, _in_ USHORT index_p,
    _in_ USHORT index_q, _in_ CompareService cmp);

static void Qsort(_in_ EPG_SERVICE_LIST_SORTED_DATABASE *sort_list, _in_ USHORT first,
    _in_ USHORT last, _out_ USHORT *split, _in_ CompareService cmp);

static void InsertionSort(_in_ EPG_SERVICE_LIST_SORTED_DATABASE *sort_list,_in_ USHORT first,
    _in_ USHORT last, _in_ CompareService cmp);

static void PushToStack(_in_ USHORT index_a, _out_ USHORT index_b);

static void PopFromStack(_in_ USHORT *index_a, _out_ USHORT *index_b);

static void SwapData(_in_ EPG_SERVICE_LIST_SORTED_DATABASE *sort_list,
    _in_out_ USHORT index_a, _in_out_ USHORT index_b);

static void SortServiceList(_in_ LIST_SORT_TYPE sort_type,UBYTE list_type_mask, _in_ USHORT db_index,
         _in_ CompareService comp_func);

static STATUS InitSortedServicesDataBase(_in_ SORT_ACTION action);

static void PreProcessAndSortServiceList(_in_ LIST_SORT_TYPE sort_type,
    _in_ USHORT db_index, _in_ SORT_ACTION action, _in_ CompareService comp_func);

static BOOLEAN IsSingleSortedDataBase(void);

#ifdef EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED
static COMPARE_STATUS CompareServiceName(_in_ SORT_DATA  *index1,
    _in_ SORT_DATA  *index2);

static SHORT StringCmp(_in_ UBYTE* str1, _in_ UBYTE* str2);

static void CreateServiceNameDatabase(void);

static BOOLEAN IsSortedListAvailable(LIST_SORT_TYPE list_sort_type);
#endif

#ifdef EPGENGINE_CHANNEL_NO_BASED_SORTING_SUPPORTED
static COMPARE_STATUS CompareServiceNumber(_in_ SORT_DATA  *index1,
    _in_ SORT_DATA *index2);
#endif

static void PrintNameList(USHORT sorted_db_index, USHORT first ,USHORT last );

#endif

/*Mathod finds the service in fav EPG service list with respect to input param pseudo_ch and
returns the correspondig service_index*/
static BOOLEAN FindServiceInFavEPGServiceListFromChannelNumber(
    _in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ UBYTE list_id , _out_ USHORT *service_index);

/*Mathod finds the service in block EPG service list with respect to input param pseudo_ch and
returns the correspondig service_index*/
static BOOLEAN FindServiceInBlockEPGServiceListFromChannelNumber(
    _in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ UBYTE list_id , _out_ USHORT *service_index);

/*Method checks whether LCN support is enabled or not. and if the LCN support is enabled then
it gets the actual_chan_num and serv_loc of that channel and returns channel found status*/
static BOOLEAN IsFavLCNChannel(_in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id,
    _out_ SERVICE_CHANNEL_NUM *actual_chan_num, _out_ LOCATOR *serv_loc);

/*Method to mark the first 'n' items which are not stored in ONS stored list*/
static USHORT MarkFirstNNonStoredItems(_in_ UBYTE list_id, _in_ USHORT size);

/*Method does the operation of checking the marked status of particular service
(based on input param service_index). And returns the status as either
marked/unmarked*/
static BOOLEAN GetServiceMarkedState(_in_ USHORT service_index, _in_ UBYTE list_id);

/*Method to return the cache_index of the service in general service list based on
the input param service_index*/
static USHORT FindCacheIndexInGenServiceListAtIndex(_in_ USHORT service_index,
    _in_ UBYTE list_id);

/*Method does the oeration of either marking or unmarking on a particular service
(based on input param service_index). And returns the list mark status of operation
either success or fail.*/
static USHORT MarkUnmarkService(_in_ USHORT service_index, _in_ UBYTE list_id,
    _in_ UBYTE mark_id);

/*Method marks or unmarks the service in general service list based on the input
param service_index*/
static STATUS MarkUnmarkServiceInGeneralServiceList(_in_ USHORT service_index,
    _in_ UBYTE list_id, _in_ UBYTE mark_id );

/*Method does the oeration of either marking or unmarking all services in the list
and returns the num of services which are either marked or unmarked*/
static USHORT MarkUnmarkAllService(_in_ UBYTE list_id, _in_ UBYTE mark_id);

/*Method to copy the services to favourite list based on the input param
dst_list_id, src_list_id & oper_mask*/
static STATUS CopyToFavouriteList(_in_ UBYTE dst_list_id,
    _in_ UBYTE src_list_id, _in_ USHORT oper_mask, _out_ USHORT *num_copied_services);

/*Method to copy the services to blocked list based on the input param
dst_list_id, src_list_id & oper_mask*/
static STATUS CopyToBlockedList(_in_ UBYTE dst_list_id,
    _in_ UBYTE src_list_id, _in_ USHORT oper_mask, _out_ USHORT *num_copied_services);

/*Method to copy the services to ONS stored list based on the input param
src_list_id & oper_mask*/
static STATUS CopyToOnsStoredList(_in_ UBYTE source_list_id,
    _in_ USHORT oper_mask, _out_ USHORT  *copied_services);

static STATUS CopyServicesFromGenericList(_in_ UBYTE dst_list_id,
    _in_ UBYTE src_list_id, _in_ USHORT oper_mask, _out_ USHORT *num_copied_services);

static BOOLEAN IsGeneralListHasFavFilter(_in_ UBYTE list_id);

static STATUS CopyService(_in_ UBYTE dst_list_id, _in_ UBYTE src_list_id,
    _in_ USHORT oper_mask, _in_ USHORT src_svc_index, _in_ USHORT mark_cache_index,
    _out_ USHORT *num_copied_services);

static BOOLEAN IsNetworkIdMatching(_in_ NETWORK_ID_FILTER_INFO *nw_info1,
    _in_ NETWORK_ID_FILTER_INFO *nw_info);

static STATUS GetONSStoredServiceNameBySlot(_in_ USHORT slot_index,
    _out_ UBYTE *service_name, _in_out_  USHORT *size);

static BOOLEAN FindServiceInGeneralEPGServiceListFromChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id , _out_ USHORT *service_index);

static void FindONSServiceInGeneralEPGServiceListFromChannelNumber(
    _in_ UBYTE list_id, _in_ UBYTE sub_list_index, _in_ SERVICE_CHANNEL_NUM chan_num,
    _in_ USHORT *serv_idx, _out_ BOOLEAN *found);

static void FindFavServiceInGeneralEPGServiceListFromChannelNumber(
    _in_ UBYTE list_id, _in_ UBYTE sub_list_index, _in_ SERVICE_CHANNEL_NUM chan_num,
    _in_ USHORT *serv_idx, _out_ BOOLEAN *found);

/*************************************External Functions Exposed*****************************************/

/*Function to get EPGServiceList*/
STATUS ENGAPIServiceQueryGetEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list,
                _out_ EPG_SERVICE_LIST_STATUS *list_status, _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetEPGServiceList"));

    if((NULL != serv_list) && (NULL != list_status) && (NULL != criteria))
    {
        PrintEPGSerivceFilterDump(serv_list->service_filter, serv_list->filter_count);
        status = GetServiceListProperty(serv_list, criteria);

        ValidateSortListQuery(criteria);

        if (OK == status)
        {
            switch (serv_list->list_category)
            {
                case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                    status = GetFavouriteEPGServiceList(serv_list, list_status, criteria);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList::GetFavouriteEPGServiceList:status = %d",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                    /* sorting not support for blocked list */
                    status = GetBlockEPGServiceList(serv_list, list_status, criteria);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList::GetBlockEPGServiceList:status = %d",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE:
                    status = GetCategoryEPGServiceList(serv_list, list_status, criteria);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList::GetCategoryEPGServiceList:status = %d",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES:
                    status = GetAutoFavouriteEPGServiceList(serv_list, list_status, criteria);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList::GetAutoFavouriteEPGServiceList:status = %d",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH:
                    /* sorting not support for search list */
                    status = GetOtherNetworkSearchEPGServiceList(serv_list, list_status, criteria);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList::GetOtherNetworkSearchEPGServiceList:status = %d",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
                    status = GetOtherNetworkStoredEPGServiceList(serv_list, list_status, criteria);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList::GetOtherNetworkStoredEPGServiceList:status = %d",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_GENERAL:
                    status = GetGeneralEPGServiceList(serv_list, list_status, criteria);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList::GetGeneralEPGServiceList:status = %d",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                    /* sorting not support for profile service list */
                    status = GetProfileEPGServiceList(serv_list, list_status, criteria);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList::GetProfileEPGServiceList:status = %d",status));
                    break;

#ifdef FEATURE_SKIPPED_SERVICE
                case EPG_SERVICE_LIST_CATEGORY_SKIPPED:
                     status = GetSkippedEPGServiceList(serv_list, list_status, criteria);
                     EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList::GetSkippedEPGServiceList:status = %d",status));
                     break;
#endif /* FEATURE_SKIPPED_SERVICE */

                default:
                    EPGE_ERROR_DBG(("ENGAPIServiceQueryGetEPGServiceList::Unknown list category"));
                    break;
            }
        }
        EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList: status[%d], list_id [%d], "
            "list_category [%d], list_counter [%d], list_size [%d], num_valid_service [%d]",
            status, serv_list->list_id, serv_list->list_category, serv_list->list_counter,
            serv_list->list_size, serv_list->num_valid_service));
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetEPGServiceList"));
    return status;
}

/*Function to get EPGService at given index */
STATUS ENGAPIServiceQueryGetServiceInfoAtIndex (_in_ UBYTE list_id, _in_ USHORT service_index,
                                            _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    USHORT serv_index = 0;
    USHORT fav_nv_slot = 0;
    UBYTE user_id = 0;
    SERVICE_BELONGS_TO type = SERVICE_BELONGS_TO_NONE;
    LIST_SET *list = NULL;
    EPG_SERVICE_LIST_CATEGORY list_cat = EPG_SERVICE_LIST_CATEGORY_NONE;
    BOOLEAN is_fav_chan = FALSE;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex"));

    EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex: list_id[%d] srv_index[%d]",
        list_id, service_index));

    if ((serv_info != NULL) && (list_id < EPGE_MAX_EPG_SERVICE_LIST) && (f_service_list[list_id].list_size > 0) && (service_index < f_service_list[list_id].list_size) &&
        (f_service_list[list_id].is_valid == TRUE))
    {
        list        = &f_service_list[list_id].list;
        list_cat    = f_service_list[list_id].list_category;

        EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex::list_id = %d, list_cat = %d, service_index=%d ",
                    list_id, list_cat, service_index));

        EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex:: Criteria Type = %d  Criteria Sort = %d",
                f_service_list[list_id].criteria.type, f_service_list[list_id].criteria.order));

        switch(list_cat)
        {
          case EPG_SERVICE_LIST_CATEGORY_GENERAL:
            {
                GetServiceQueryInfoFromGeneralServiceListAtIndex(list_id, service_index,
                    &type, &serv_index, &fav_nv_slot, &is_fav_chan, &channel_num);
            }
              break;

          case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            {
                status = GetActualIndexFromFilteredListIndex(list_id, service_index, &serv_index, &type, list_cat, &fav_nv_slot, &channel_num);
                is_fav_chan = (status == OK) ? TRUE : FALSE;
            }
              break;

          case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            {
                GetActualIndexFromFilteredListIndex(list_id, service_index, &serv_index, &type, list_cat, &fav_nv_slot, &channel_num);
            }
              break;

          case EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES:
            {
                GetActualIndexFromFilteredListIndex(list_id, service_index, &serv_index, &type, list_cat, &fav_nv_slot, &channel_num);
            }
            break;

          case EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE:
            {
                GetActualIndexFromCategoryListIndex(list_id, service_index, &serv_index, &type);
            }
               break;

          case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH:
            {
                serv_index = SERVICE_INDEX(list->other_nw_search_list.filtered_ons_list->mark_cache_index[service_index]);
                type            = SERVICE_BELONGS_TO_FTA;
            }
              break;

          case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            {
                GetActualIndexFromStoredListIndex(list_id, service_index, &serv_index, &type);
            }
              break;

          case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
            {
                GetActualIndexFromFilteredListIndex(list_id, service_index, &serv_index, &type, list_cat, &fav_nv_slot, &channel_num);
            }
              break;

#ifdef FEATURE_SKIPPED_SERVICE
          case EPG_SERVICE_LIST_CATEGORY_SKIPPED:
            {
                GetActualIndexFromFilteredListIndex(list_id, service_index, &serv_index, &type, list_cat, &fav_nv_slot, &channel_num);
            }
              break;
#endif /* FEATURE_SKIPPED_SERVICE */

          default:
              break;
        }

        if (type == SERVICE_BELONGS_TO_BROADCASTER)
        {
            status = DVBSIM_GetEPGServiceInfoAtIndex(serv_index , serv_info);
            EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex::DVBSIM_GetEPGServiceInfoAtIndex:status = %d, serv_index=%d",status,serv_index));
        }
        else if (type == SERVICE_BELONGS_TO_FTA)
        {
            status = ONSIM_GetEPGServiceInfoAtIndex(serv_index , serv_info, list_cat);
            EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex::ONSIM_GetEPGServiceInfoAtIndex:status = %d, serv_index=%d",status,serv_index));
        }
        else if (type == SERVICE_BELONGS_TO_NONE)
        {
            status = SERVICEQUERY_GetEPGServiceInfoForInvalidService(channel_num, serv_info);
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex::Service does not belongs to Broadcaster and FTA both"));
        }

        EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex: fav_flag[%d]",
            is_fav_chan));

        if (is_fav_chan == TRUE)
        {
            EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex: fav_ser nv_slot[%d]",
                fav_nv_slot));
            status = FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(fav_nv_slot, NULL, &user_id);
            if (OK == status)
            {
                if (type == SERVICE_BELONGS_TO_NONE)
                {
                    serv_info->serv_user_info |= FAVOURITES_GetUserIDMaskFromUserID(user_id);
                }
                if (TRUE == CLIENT_IsFavouriteLCNSupportEnabled())
                {
                    AssignFavouriteChannelNumber(fav_nv_slot, user_id, serv_info);
                }
            }
        }
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex"));
    return status;
}

/*Function to find EPGService in EPGServiceList*/
BOOLEAN ENGAPIServiceQueryFindService( _in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
{
    BOOLEAN found                   = FALSE;
    STATUS status = ERROR;
    USHORT primary_srv_index = 0;
    ULONG cache_type = LOCATOR_CACHE_TYPE_DVB_SI;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryFindService"));

    EPGE_DBG(("ENGAPIServiceQueryFindService: list_id [%d], Is_List_Valid [%d]",
        list_id, f_service_list[list_id].is_valid));

    if((service_index != NULL) &&(f_service_list[list_id].is_valid == TRUE))
    {

    EPGE_DBG(("ENGAPIServiceQueryFindService list_category=%d Sort Type = %d",
    f_service_list[list_id].list_category,f_service_list[list_id].criteria.type));

        cache_type = locator.extra_info.cache_info.cache_type;
        if ((cache_type == LOCATOR_CACHE_TYPE_DVB_SI) &&
            (TRUE ==SERVICEQUERY_IsHybridSecondaryService(&locator, &primary_srv_index)))
        {
            status = SERVICEQUERY_GetPrimaryServiceLocatorAtIndex(&locator, primary_srv_index);
            if (status != OK)
            {
                EPGE_ERROR_DBG(("ENGAPIServiceQueryFindService: FAILED to get hybrid primary service locator"));
            }
        }

        switch(f_service_list[list_id].list_category)
        {
            case EPG_SERVICE_LIST_CATEGORY_GENERAL:
                found = FindServiceInGeneralEPGServiceList(locator, list_id, service_index);
                EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInGeneralEPGServiceList:found = %d,service_index =%d",found,*service_index));
                break;

            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                found = FindServiceInFavouriteEPGServiceList(locator, list_id, service_index);
                EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInFavouriteEPGServiceList:found = %d,service_index =%d",found,*service_index));
                break;

            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                found = FindServiceInBlockEPGServiceList(locator, list_id, service_index);
                EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInBlockEPGServiceList:found = %d,service_index =%d",found,*service_index));
                break;

            case EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES:
                found = FindServiceInAutoFavEPGServiceList(locator, list_id, service_index);
                EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInAutoFavEPGServiceList:found = %d,service_index =%d",found,*service_index));
                break;

            case EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE:
                found = FindServiceInCategoryEPGServiceList(locator, list_id, service_index);
                EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInCategoryEPGServiceList:found = %d,service_index =%d",found,*service_index));
                break;

            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH:
                found = FindServiceInOtherNetworkSearchEPGServiceList(locator, list_id, service_index);
                EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInOtherNetworkSearchEPGServiceList:found = %d,service_index =%d",found,*service_index));
                break;
            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
                found = FindServiceInOtherNetworkStoredEPGServiceList(locator, list_id, service_index);
                EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInOtherNetworkStoredEPGServiceList:found = %d,service_index =%d",found,*service_index));
                break;

            case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                found = FindServiceInProfileEPGServiceList(locator, list_id, service_index);
                EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInProfileEPGServiceList:found = %d,service_index =%d",found,*service_index));
                break;

#ifdef FEATURE_SKIPPED_SERVICE
            case EPG_SERVICE_LIST_CATEGORY_SKIPPED:
                found = FindServiceInSkippedServiceEPGServiceList(locator, list_id, service_index);
                EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInSkippedServiceEPGServiceList:found = %d,service_index =%d",found,*service_index));
                break;
#endif /* FEATURE_SKIPPED_SERVICE */

            default:
                EPGE_ERROR_DBG(("ENGAPIServiceQueryFindService::List category does not match"));
                break;
        }
    }
    EPGE_EXIT_DBG(("ENGAPIServiceQueryFindService"));

    return found;
}

BOOLEAN ENGAPIServiceQueryFindServiceByChannelNumber(
    _in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id , _in_ BOOLEAN invalid_service, _out_ USHORT *service_index)
{
    STATUS status = ERROR;
    BOOLEAN is_found = FALSE;
    EPGE_ENTRY_DBG(("ENGAPIServiceQueryFindServiceByChannelNumber"));
    EPGE_DBG(("ENGAPIServiceQueryFindServiceByChannelNumber: list_id[%d] chan[%d]",
        list_id, chan_num));
    if ((service_index != NULL) && (f_service_list[list_id].is_valid != TRUE))
    {
        EPGE_ERROR_DBG(("ENGAPIServiceQueryFindServiceByChannelNumber::"
            "Either list is not a valid list or input param service_index is NULL"));
        EPGE_EXIT_DBG(("ENGAPIServiceQueryFindServiceByChannelNumber"));
        return status;
    }
    if (invalid_service == TRUE)
    {
        is_found = FindServiceByInvalidChannelNumber(chan_num, list_id, service_index);
    }
    else
    {
        is_found = FindServiceByValidChannelNumber(chan_num, list_id, service_index);
    }
    EPGE_DBG(("ENGAPIServiceQueryFindServiceByChannelNumber: is_found[%d] index[%d]",
        is_found, *service_index));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryFindServiceByChannelNumber"));

    return is_found;
}

BOOLEAN ENGAPIServiceQueryFindServ(_in_ EPG_SERVICE_INFO *serv_info, _in_ UBYTE list_id, _out_ USHORT *service_index)
{
    BOOLEAN is_found = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryFindServ"));

    if ((service_index != NULL) && (serv_info != NULL) && (f_service_list[list_id].is_valid == TRUE))
    {
        is_found = FindService(serv_info, list_id, service_index);
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQueryFindServ"));
    return is_found;
}


/*Function to Destroy EPGServiceList*/
STATUS ENGAPIServiceQueryDestroyEPGServiceList(_in_ UBYTE list_id)
{
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryDestroyEPGServiceList"));

    EPGE_DBG(("ENGAPIServiceQueryDestroyEPGServiceList:list_id[%d]",
            list_id));
    PrintEPGSerivceListStatisticDump(f_service_list, EPGE_MAX_EPG_SERVICE_LIST);

    if(f_service_list[list_id].is_valid == TRUE)
    {
        EPGE_DBG(("ENGAPIServiceQueryDestroyEPGServiceList::list_id = %d list_counter = %d list_category = %d",
            list_id, f_service_list[list_id].list_counter, f_service_list[list_id].list_category));

        if(f_service_list[list_id].list_counter == 1)
        {
            switch(f_service_list[list_id].list_category)
            {
                case EPG_SERVICE_LIST_CATEGORY_GENERAL:
                    DestroyGeneralEPGServiceList(list_id);
                    break;

                case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                    if(f_service_list[list_id].list.favourite_serv_list.filter_fav_list != NULL)
                    {
                        f_service_list[list_id].list.favourite_serv_list.filter_fav_list->num_valid_service = 0;
                        f_service_list[list_id].list.favourite_serv_list.filter_fav_list->in_use    = FALSE;
                        f_service_list[list_id].list.favourite_serv_list.filter_fav_list            = NULL;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIServiceQueryDestroyEPGServiceList::List category %d is NULL",
                               f_service_list[list_id].list_category));
                    }
                    break;

                case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                    if(f_service_list[list_id].list.block_serv_list.filter_block_list != NULL)
                    {
                        f_service_list[list_id].list.block_serv_list.filter_block_list->num_valid_service = 0;
                        f_service_list[list_id].list.block_serv_list.filter_block_list->in_use      = FALSE;
                        f_service_list[list_id].list.block_serv_list.filter_block_list              = NULL;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIServiceQueryDestroyEPGServiceList::List category %d is NULL",
                               f_service_list[list_id].list_category));
                    }
                    break;

                case EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES:
                    if(f_service_list[list_id].list.auto_favourite_serv_list.filter_auto_fav_list != NULL)
                    {
                        f_service_list[list_id].list.auto_favourite_serv_list.filter_auto_fav_list->in_use = FALSE;
                        f_service_list[list_id].list.auto_favourite_serv_list.filter_auto_fav_list         = NULL;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIServiceQueryDestroyEPGServiceList::List category %d is NULL",
                               f_service_list[list_id].list_category));
                    }
                        break;

                case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                    if(f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list != NULL)
                    {
                        f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list->num_valid_service = 0;
                        f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list->in_use       = FALSE;
                        f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list               = NULL;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIServiceQueryDestroyEPGServiceList::List category %d is NULL",
                               f_service_list[list_id].list_category));
                    }
                    break;

                case EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE:
                    if(f_service_list[list_id].list.category_serv_list.filter_cat_list != NULL)
                    {
                        f_service_list[list_id].list.category_serv_list.filter_cat_list->in_use     = FALSE;
                        f_service_list[list_id].list.category_serv_list.filter_cat_list             = NULL;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIServiceQueryDestroyEPGServiceList::List category %d is NULL",
                               f_service_list[list_id].list_category));
                    }
                    break;

                case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:

                    if(f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list != NULL)
                    {
                        f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list->num_services = 0;
                        f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list->in_use = FALSE;
                        f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list = NULL;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIServiceQueryDestroyEPGServiceList::List category %d is NULL",
                               f_service_list[list_id].list_category));
                    }
                    break;

#ifdef FEATURE_SKIPPED_SERVICE
                case EPG_SERVICE_LIST_CATEGORY_SKIPPED:

                    if(f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list != NULL)
                    {
                        f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list->num_valid_service = 0;
                        f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list->in_use = FALSE;
                        f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list = NULL;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIServiceQueryDestroyEPGServiceList::List category %d is NULL",
                               f_service_list[list_id].list_category));
                    }
                    break;
#endif /* FEATURE_SKIPPED_SERVICE */


                case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH:
                    if(f_service_list[list_id].list.other_nw_search_list.filtered_ons_list!= NULL)
                    {
                        f_service_list[list_id].list.other_nw_search_list.filtered_ons_list->num_services   = 0;
                        f_service_list[list_id].list.other_nw_search_list.filtered_ons_list->in_use         = FALSE;
                        f_service_list[list_id].list.other_nw_search_list.filtered_ons_list                 = NULL;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIServiceQueryDestroyEPGServiceList::List category %d is NULL",
                               f_service_list[list_id].list_category));
                    }
                    break;

                default:
                    EPGE_ERROR_DBG(("ENGAPIServiceQueryDestroyEPGServiceList::List category does not match"));
                    break;
            }

            f_service_list[list_id].is_valid = FALSE;
            f_service_list[list_id].list_size = 0;
            f_service_list[list_id].num_valid_service = 0;
            f_service_list[list_id].list_type = 0;
        }
        else
        {
            f_service_list[list_id].list_counter--;
        }
        status = OK;
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQueryDestroyEPGServiceList"));
    return status;
}

STATUS
    ENGAPIServiceQueryAddService(_in_ UBYTE list_id, _in_ USHORT service_index, _in_ LOCATOR *loc,
                                            _in_ SERVICE_CHANNEL_NUM channel_number)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIServiceQueryAddService"));

        EPGE_DBG(("ENGAPIServiceQueryAddService; ListID[%d] serviceIndex[%d] chanNum[%d]",
            list_id, service_index, channel_number));

        if((loc != NULL) && (f_service_list[list_id].is_valid == TRUE))
        {
             /* ILLEGAL_CHANNEL_NUMBER will be passed when the add service called
              * with locator (EPGServiceList.add(Locator).
              * So fetching the channel number and use it when the category is
              * other than ONS stored.
              */
            if ((ILLEGAL_CHANNEL_NUMBER == channel_number) &&
                (EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED != f_service_list[list_id].list_category))
            {
                (void)SERVICEQUERY_GetPseudoChannelNumberFromServLocator(loc, &channel_number);
            }

            switch(f_service_list[list_id].list_category)
            {
                case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:

                    status = ONSIM_AddServiceAtIndex(loc, service_index,
                        f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list);

                    EPGE_DBG(("ENGAPIServiceQueryAddService::ONSIM_AddServiceAtIndex :service_index= %d,status=%d",service_index,status));
                    if(status == OK)
                    {
                        f_service_list[list_id].list_size = f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list->num_services;
                        f_service_list[list_id].num_valid_service = f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list->num_services;
                    }
                    break;

                case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                    status = FAVOURITES_AddServiceAtIndex(loc, service_index, f_service_list[list_id].list.favourite_serv_list.filter_fav_list,channel_number);

                    EPGE_DBG(("ENGAPIServiceQueryAddService::FAVOURITES_AddServiceAtIndex :service_index= %d,status=%d",service_index,status));
                    if(status == OK)
                    {
                        f_service_list[list_id].list_size = f_service_list[list_id].list.favourite_serv_list.filter_fav_list->list_size;
                        f_service_list[list_id].num_valid_service = f_service_list[list_id].list.favourite_serv_list.filter_fav_list->num_valid_service;
                    }
                    break;

                case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                    status = BLOCKED_AddServiceAtIndex(loc, service_index, f_service_list[list_id].list.block_serv_list.filter_block_list, channel_number);

                    EPGE_DBG(("ENGAPIServiceQueryAddService::BLOCKED_AddServiceAtIndex :service_index= %d,status=%d",service_index,status));
                    if(status == OK)
                    {
                        f_service_list[list_id].list_size = f_service_list[list_id].list.block_serv_list.filter_block_list->list_size;
                        f_service_list[list_id].num_valid_service = f_service_list[list_id].list.block_serv_list.filter_block_list->num_valid_service;
                    }
                    break;

                case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                    status = PROFILE_AddServiceAtIndex(loc, service_index, f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list, channel_number);

                    EPGE_DBG(("ENGAPIServiceQueryAddService::PROFILE_AddServiceAtIndex :service_index= %d,status=%d",service_index,status));
                    if(status == OK)
                    {
                        f_service_list[list_id].list_size = f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list->list_size;
                        f_service_list[list_id].num_valid_service = f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list->num_valid_service;
                    }
                    break;

#ifdef FEATURE_SKIPPED_SERVICE
                case EPG_SERVICE_LIST_CATEGORY_SKIPPED:
                    status = SKIPPEDSERVICE_AddServiceAtIndex(loc,service_index,
                                 f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list
                                 ,channel_number);

                    EPGE_DBG(("ENGAPIServiceQueryAddService::SKIPPEDSERVICE_AddServiceAtIndex :service_index= %d,status=%d",service_index,status));
                    if(status == OK)
                    {
                        f_service_list[list_id].list_size = f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list->list_size;
                        f_service_list[list_id].num_valid_service = f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list->num_valid_service;
                    }
                    break;
#endif /* FEATURE_SKIPPED_SERVICE */

                default:
                    EPGE_ERROR_DBG(("ENGAPIServiceQueryAddService::List category does not match"));
                    break;
            }
        }
        EPGE_EXIT_DBG(("ENGAPIServiceQueryAddService"));

        return status;
    }

STATUS ENGAPIServiceQuerySetService(_in_ UBYTE list_id, _in_ USHORT service_index,
    _in_ LOCATOR *loc, _in_ SERVICE_CHANNEL_NUM channel_number, _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQuerySetService"));

    EPGE_DBG(("ENGAPIServiceQuerySetService; ListID[%d] serviceIndex[%d] chanNum[%d]",
        list_id, service_index, channel_number));

    if((loc != NULL) && (f_service_list[list_id].is_valid == TRUE) && (NULL != serv_info))
    {
        switch(f_service_list[list_id].list_category)
        {
        case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            status = FAVOURITES_SetServiceAtIndex(loc, service_index,
                        f_service_list[list_id].list.favourite_serv_list.filter_fav_list,channel_number, serv_info);

            EPGE_DBG(("ENGAPIServiceQuerySetService::FAVOURITES_SetServiceAtIndex :service_index= %d,status=%d",
                    service_index, status));
            if(status == OK)
            {
                f_service_list[list_id].list_size = f_service_list[list_id].list.favourite_serv_list.filter_fav_list->list_size;
                f_service_list[list_id].num_valid_service = f_service_list[list_id].list.favourite_serv_list.filter_fav_list->num_valid_service;
            }
            break;

        case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            status = BLOCKED_SetServiceAtIndex(loc, service_index, f_service_list[list_id].list.block_serv_list.filter_block_list,
                    channel_number, serv_info);

            EPGE_DBG(("ENGAPIServiceQuerySetService::BLOCKED_SetServiceAtIndex :service_index= %d,status=%d",service_index,status));
            if(status == OK)
            {
                f_service_list[list_id].list_size = f_service_list[list_id].list.block_serv_list.filter_block_list->list_size;
                f_service_list[list_id].num_valid_service = f_service_list[list_id].list.block_serv_list.filter_block_list->num_valid_service;
            }
            break;

        default:
            EPGE_ERROR_DBG(("ENGAPIServiceQuerySetService::List category does not match"));
            break;
        }
    }
    EPGE_DBG(("ENGAPIServiceQuerySetService: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIServiceQuerySetService"));

    return status;
}

STATUS
    ENGAPIServiceQueryRemoveServiceAtIndex(_in_ UBYTE list_id, _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex"));

        if((serv_info != NULL) && (f_service_list[list_id].is_valid == TRUE))
        {
            switch(f_service_list[list_id].list_category)
            {
                case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
                    status = ONSIM_RemoveServiceAtIndex(serv_info, service_index, f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list);

                    EPGE_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex::ONSIM_RemoveServiceAtIndex :service_index= %d,status=%d",service_index,status));
                    if(status == OK)
                    {
                        f_service_list[list_id].list_size = f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list->num_services;
                        f_service_list[list_id].num_valid_service = f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list->num_services;
                    }
                    break;

                case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                    status = FAVOURITES_RemoveServiceAtIndex(serv_info, service_index, f_service_list[list_id].list.favourite_serv_list.filter_fav_list);

                    EPGE_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex::FAVOURITES_RemoveServiceAtIndex :service_index= %d,status=%d",service_index,status));
                    if(status == OK)
                    {
                        f_service_list[list_id].list_size = f_service_list[list_id].list.favourite_serv_list.filter_fav_list->list_size;
                        f_service_list[list_id].num_valid_service = f_service_list[list_id].list.favourite_serv_list.filter_fav_list->num_valid_service;
#ifdef FEATURE_AMS
                        FAVOURITES_LogServiceModified(AMS_DATA_TYPE_CHANNEL_LIST_CHANGE,
                            serv_info->actual_channel_num,
                            f_service_list[list_id].list.favourite_serv_list.filter_fav_list->user_id,
                            AMS_ACTION_ID_DELETED);
#endif
                    }
                    break;

                case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                    status = BLOCKED_RemoveServiceAtIndex(serv_info, service_index, f_service_list[list_id].list.block_serv_list.filter_block_list);

                    EPGE_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex::BLOCKED_RemoveServiceAtIndex :service_index= %d,status=%d",service_index,status));
                    if(status == OK)
                    {
                        f_service_list[list_id].list_size = f_service_list[list_id].list.block_serv_list.filter_block_list->list_size;
                        f_service_list[list_id].num_valid_service = f_service_list[list_id].list.block_serv_list.filter_block_list->num_valid_service;
                    }
                    break;

                case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                    status = PROFILE_RemoveServiceAtIndex(serv_info, service_index, f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list);

                    EPGE_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex::EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES :service_index= %d,status=%d",service_index,status));
                    if(status == OK)
                    {
                        f_service_list[list_id].list_size = f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list->list_size;
                        f_service_list[list_id].num_valid_service = f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list->num_valid_service;
                    }
                    break;

#ifdef FEATURE_SKIPPED_SERVICE
                case EPG_SERVICE_LIST_CATEGORY_SKIPPED:
                    status = SKIPPEDSERVICE_RemoveServiceAtIndex(serv_info, service_index, f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list);

                    EPGE_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex:: SKIPPEDSERVICE_RemoveServiceAtIndex:service_index= %d,status=%d",service_index,status));
                    if(status == OK)
                    {
                        f_service_list[list_id].list_size = f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list->list_size;
                        f_service_list[list_id].num_valid_service = f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list->num_valid_service;
                    }
                    break;
#endif /* FEATURE_SKIPPED_SERVICE */

                default:
                    EPGE_ERROR_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex::List category does not match"));
                    break;
            }
        }
        EPGE_EXIT_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex"));

        return status;
    }

STATUS
    ENGAPIServiceQueryRemoveAllService(_in_ UBYTE list_id)
    {
        STATUS status = ERROR;
        USHORT removed_services = 0;

        EPGE_ENTRY_DBG(("ENGAPIServiceQueryRemoveAllService"));

        if(f_service_list[list_id].is_valid == TRUE)
        {

            switch(f_service_list[list_id].list_category)
            {
                case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
                    status = RemoveAllOtherNetworkStoredServices(list_id);
                    EPGE_DBG(("ENGAPIServiceQueryRemoveAllService::RemoveAllOtherNetworkStoredServices :status=%d ",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                    status = FAVOURITES_RemoveServices(f_service_list[list_id].list.favourite_serv_list.filter_fav_list,
                        REMOVE_ALL_SERVICES, &removed_services);
                    EPGE_DBG(("ENGAPIServiceQueryRemoveAllService::FAVOURITES_RemoveServices :status=%d ",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                    status = BLOCKED_RemoveServices(f_service_list[list_id].list.block_serv_list.filter_block_list,
                        REMOVE_ALL_SERVICES, &removed_services);
                    EPGE_DBG(("ENGAPIServiceQueryRemoveAllService::BLOCKED_RemoveServices :status=%d ",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                    status = PROFILE_RemoveAllService(f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list);
                    EPGE_DBG(("ENGAPIServiceQueryRemoveAllService::EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES :status=%d ",status));
                    break;

                default:
                    EPGE_ERROR_DBG(("ENGAPIServiceQueryRemoveAllService::List category does not match"));
                    break;
            }

            /*Need to reset all the marked information after service removal*/
            MarkUnmarkAllService(list_id, LIST_MARK_TYPE_UNMARKED);
        }
        EPGE_EXIT_DBG(("ENGAPIServiceQueryRemoveAllService"));

        return status;
    }

USHORT ENGAPIServiceQueryRemoveAllMarkedServices(_in_ UBYTE list_id)
{
    STATUS status = ERROR;
    USHORT num_removed_services = 0;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryRemoveMarkedServices"));

    if( (f_service_list[list_id].is_valid == TRUE)
        && (f_service_list[list_id].criteria.type == LIST_SORT_TYPE_NONE) )
    {
        switch(f_service_list[list_id].list_category)
        {
            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            {
                status = ONSIM_RemoveServices(f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list,
                    REMOVE_ONLY_MARKED_SERVICES, &num_removed_services);
                EPGE_DBG(("ENGAPIServiceQueryRemoveAllMarkedServices::ONSIM_RemoveServices status[%d]",
                    status));
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            {
                status = FAVOURITES_RemoveServices(f_service_list[list_id].list.favourite_serv_list.filter_fav_list,
                    REMOVE_ONLY_MARKED_SERVICES, &num_removed_services);
                EPGE_DBG(("ENGAPIServiceQueryRemoveAllMarkedServices::FAVOURITES_RemoveServices status[%d]",
                    status));
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            {
                status = BLOCKED_RemoveServices(f_service_list[list_id].list.block_serv_list.filter_block_list,
                    REMOVE_ONLY_MARKED_SERVICES, &num_removed_services);
                EPGE_DBG(("ENGAPIServiceQueryRemoveAllMarkedServices::BLOCKED_RemoveServices status[%d]",
                    status));
            }
                break;

            default:
                EPGE_ERROR_DBG(("ENGAPIServiceQueryRemoveAllMarkedServices::List category does not match"));
                break;
        }

        /*Need to reset all the marked information after service removal*/
        MarkUnmarkAllService(list_id, LIST_MARK_TYPE_UNMARKED);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIServiceQueryRemoveAllMarkedServices:: Inavalid Input param"));
    }

    EPGE_DBG(("ENGAPIServiceQueryRemoveAllMarkedServices::Removed Services[%d]",num_removed_services));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryRemoveAllMarkedServices"));

    return num_removed_services;
}

STATUS ENGAPIServiceQueryCommitEPGServiceList(_in_ UBYTE list_category,
    _in_ USHORT oper_mask)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryCommitEPGServiceList"));
    EPGE_DBG(("Category:%d, oper_mask:%x", list_category, oper_mask));

    switch (list_category)
    {
    case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
        status = ENGAPIOnSimCommitOtherNetworkServiceList();
        EPGE_DBG(("ENGAPIServiceQueryCommitEPGServiceList::"
            "ENGAPIOnSimCommitOtherNetworkServiceList :status=%d ", status));
        break;

    case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH:
        status = ONSIM_CommitSearchedList(oper_mask);
        EPGE_DBG(("ENGAPIServiceQueryCommitEPGServiceList::"
            "ONSIM_CommitSearchedList :status=%d ", status));
        break;

    case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
        status = FAVOURITES_Commit();
        EPGE_DBG(("ENGAPIServiceQueryCommitEPGServiceList::"
            "FAVOURITES_Commit :status=%d ", status));
        break;

    case EPG_SERVICE_LIST_CATEGORY_BLOCK:
        status = BLOCKED_Commit();
        EPGE_DBG(("ENGAPIServiceQueryCommitEPGServiceList::"
            "BLOCKED_Commit :status=%d ", status));
        break;

    case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
        status = PROFILE_Commit();
        EPGE_DBG(("ENGAPIServiceQueryCommitEPGServiceList::"
            "PROFILE_Commit :status=%d ", status));
        break;

#ifdef FEATURE_SKIPPED_SERVICE
    case EPG_SERVICE_LIST_CATEGORY_SKIPPED:
        status = SKIPPEDSERVICE_Commit();
        EPGE_DBG(("ENGAPIServiceQueryCommitEPGServiceList::"
            "SKIPPED_Commit :status=%d ", status));
        break;
#endif /* FEATURE_SKIPPED_SERVICE */

    default:
        EPGE_ERROR_DBG(("ENGAPIServiceQueryCommitEPGServiceList::"
            "List category does not match"));
        break;
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQueryCommitEPGServiceList"));
    return status;
}

STATUS
    ENGAPIServiceQueryRollBackEPGServiceList(_in_ UBYTE list_category)
    {
        STATUS              status              = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIServiceQueryRollBackEPGServiceList"));

        switch(list_category)
        {
            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
                status = ENGAPIOnSimRollback();
                EPGE_DBG(("ENGAPIServiceQueryRollBackEPGServiceList::ENGAPIOnSimRollback :status=%d ",status));
                break;

            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                status = FAVOURITES_Rollback();
                EPGE_DBG(("ENGAPIServiceQueryRollBackEPGServiceList::FAVOURITES_Rollback :status=%d ",status));
                break;

            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                status = BLOCKED_Rollback();
                EPGE_DBG(("ENGAPIServiceQueryRollBackEPGServiceList::BLOCKED_Rollback :status=%d ",status));
                break;

            case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                status = PROFILE_Rollback();
                EPGE_DBG(("ENGAPIServiceQueryRollBackEPGServiceList::PROFILE_Rollback :status=%d ",status));
                break;

#ifdef FEATURE_SKIPPED_SERVICE
            case EPG_SERVICE_LIST_CATEGORY_SKIPPED:
                status = SKIPPEDSERVICE_Rollback();
                EPGE_DBG(("ENGAPIServiceQueryCommitEPGServiceList::SKIPPED_Rollback :status=%d ", status));
                break;
#endif /* FEATURE_SKIPPED_SERVICE */

            default:
                EPGE_ERROR_DBG(("ENGAPIServiceQueryRollBackEPGServiceList::List category does not match"));
                break;
        }
        EPGE_EXIT_DBG(("ENGAPIServiceQueryRollBackEPGServiceList"));

        return status;
    }

STATUS
    ENGAPIServiceQueryMoveService(_in_ UBYTE list_id, _in_ USHORT from_index, _in_ USHORT to_index)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIServiceQueryMoveService"));

        if(f_service_list[list_id].is_valid == TRUE)
        {
            switch(f_service_list[list_id].list_category)
            {
                case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
                    status = ONSIM_MoveService(f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list, from_index, to_index);
                    EPGE_DBG(("ENGAPIServiceQueryMoveService::ONSIM_MoveService :status=%d ",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                    status = FAVOURITES_MoveService(f_service_list[list_id].list.favourite_serv_list.filter_fav_list, from_index, to_index);
                    EPGE_DBG(("ENGAPIServiceQueryMoveService::FAVOURITES_MoveService :status=%d ",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                    status = BLOCKED_MoveService(f_service_list[list_id].list.block_serv_list.filter_block_list, from_index, to_index);
                    EPGE_DBG(("ENGAPIServiceQueryMoveService::BLOCKED_MoveService :status=%d ",status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                    status = PROFILE_MoveService(f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list, from_index, to_index);
                    EPGE_DBG(("ENGAPIServiceQueryMoveService::PROFILE_MoveService :status=%d ",status));
                    break;

                default:
                    EPGE_ERROR_DBG(("ENGAPIServiceQueryMoveService::List category does not match"));
                    break;
            }
        }
        EPGE_EXIT_DBG(("ENGAPIServiceQueryMoveService"));

        return status;
    }

STATUS
    ENGAPIServiceQueryDeFragmentServiceList(_in_ UBYTE list_id)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryDeFragmentServiceList"));

    if(f_service_list[list_id].is_valid == TRUE)
    {
        switch(f_service_list[list_id].list_category)
        {
        case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            status = FAVOURITES_DeFragmentServiceList(f_service_list[list_id].list.favourite_serv_list.filter_fav_list);
            EPGE_DBG(("ENGAPIServiceQueryDeFragmentServiceList:FAVOURITES_DeFragment :status=%d ",status));
            break;

        case EPG_SERVICE_LIST_CATEGORY_BLOCK:
        case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
        case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
             EPGE_DBG(("ENGAPIServiceQueryDeFragmentServiceList: FEATURE Not supported "));
             break;

        default:
            EPGE_ERROR_DBG(("ENGAPIServiceQueryMoveService::List category does not match"));
            break;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQueryDeFragmentServiceList"));
    return status;
}


STATUS
    ENGAPIServiceQuerySwapService(_in_ UBYTE list_id, _in_ USHORT index1, _in_ USHORT index2)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIServiceQuerySwapService"));

        if(f_service_list[list_id].is_valid == TRUE)
        {
            switch(f_service_list[list_id].list_category)
            {
                case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
                    status = ONSIM_SwapService(f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list, index1, index2);
                    EPGE_DBG(("ENGAPIServiceQuerySwapService::ONSIM_SwapService :status=%d ",status));
                break;

                case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                    status = FAVOURITES_SwapService(f_service_list[list_id].list.favourite_serv_list.filter_fav_list, index1, index2);
                    EPGE_DBG(("ENGAPIServiceQuerySwapService::FAVOURITES_SwapService :status=%d ",status));
                break;

                case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                    status = BLOCKED_SwapService(f_service_list[list_id].list.block_serv_list.filter_block_list, index1, index2);
                    EPGE_DBG(("ENGAPIServiceQuerySwapService::BLOCKED_SwapService :status=%d ",status));
                break;

                case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                    status = PROFILE_SwapService(f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list, index1, index2);
                    EPGE_DBG(("ENGAPIServiceQuerySwapService::PROFILE_SwapService :status=%d ",status));
                break;

                default:
                    EPGE_ERROR_DBG(("ENGAPIServiceQuerySwapService::List category does not match"));
                    break;
            }
        }
        EPGE_EXIT_DBG(("ENGAPIServiceQuerySwapService"));

        return status;
    }

SHORT ENGAPIServiceQueryGetFirstFreeSlot(_in_ UBYTE list_id)
{
    SHORT free_slot = -1;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetFirstFreeSlot"));

    if(f_service_list[list_id].is_valid == TRUE)
    {
        switch(f_service_list[list_id].list_category)
        {
            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                free_slot = FAVOURITES_GetFirstFreeSlot(f_service_list[list_id].list.favourite_serv_list.filter_fav_list);
                EPGE_DBG(("ENGAPIServiceQueryGetFirstFreeSlot::FAVOURITES free_slot[%d]",
                    free_slot));
            break;

            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                free_slot = BLOCKED_GetFirstFreeSlot(f_service_list[list_id].list.block_serv_list.filter_block_list);
                EPGE_DBG(("ENGAPIServiceQueryGetFirstFreeSlot::BLOCKED first free slot [%d]",
                     free_slot));
            break;

            default:
                EPGE_ERROR_DBG(("ENGAPIServiceQueryGetFirstFreeSlot::List category does not match"));
                break;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetFirstFreeSlot"));

    return free_slot;
}

STATUS ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber(_in_ SERVICE_CHANNEL_NUM channel_num,
            _in_ SOURCE_TYPE source_type, _in_ BOOLEAN find_nearest_serv, _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    BOOLEAN ch_found = FALSE;
    NEAREST_DCA_SEARCH_INFO nearest_dca_search = {0};
	SERVICE_CHANNEL_NUM given_chan_num = ILLEGAL_CHANNEL_NUMBER;
    SERVICE_CHANNEL_NUM nearest_chan_num = ILLEGAL_CHANNEL_NUMBER;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber"));

    if (serv_info != NULL)
    {
        given_chan_num = channel_num;

        switch (source_type)
        {
            case SOURCE_TYPE_FAV:
                if (TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(channel_num))
                {
                    status = FAVOURITES_GetActualChannelNumber(channel_num, &channel_num, find_nearest_serv, &ch_found);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: actual_chan_num[%d] given_chan_num[%d] status %d",
                        channel_num, given_chan_num, status));
                    find_nearest_serv = FALSE ;
                    if (status == OK)
                    {
                        status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(channel_num, serv_info, find_nearest_serv);
                    }
                    serv_info->pseudo_ch = given_chan_num;

                }
                else
                {
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: Invalid Fav Channel Number"));
                }
                break;

            case SOURCE_TYPE_ALL:
                CLIENT_GetNearestDCASearchInfo(&nearest_dca_search);
                EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber boundary_check[%d],"
                        "find_nearest_serv = %u",nearest_dca_search.boundary_check, find_nearest_serv));

                if((find_nearest_serv == TRUE ) && (nearest_dca_search.boundary_check == FALSE))
                {
                    status = SERVICEQUERY_FindNearestChannelNumber(nearest_dca_search.boundary_check, channel_num, &nearest_chan_num);
                    if((status == OK) && (nearest_chan_num != ILLEGAL_CHANNEL_NUMBER))
                    {
                        channel_num = nearest_chan_num ;
                    }
                    find_nearest_serv = FALSE;
                }
                if (TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(channel_num))
                {
                    FAVOURITES_GetActualChannelNumber(channel_num, &channel_num, find_nearest_serv,&ch_found);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: actual_chan_num[%d] given_chan_num[%d]",
                        channel_num, given_chan_num));
                    find_nearest_serv = FALSE;
                }
                status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(channel_num, serv_info, find_nearest_serv);
                if (find_nearest_serv == FALSE)
                {
                    /* (find_nearest_serv  == TRUE) i.e DCA Flexibility, pseudo_ch
                    should not be with given_chan_num as it should retain channel
                    number of nearest match found and currently Favourite LCN is
                    not supported in case of DCA Flexibility*/
                    serv_info->pseudo_ch = given_chan_num;
                }

                EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: given_chan_num[%d] ser_type[%d] pseudo[%d] actual_chan[%d] ser_genre[%d]",
                    channel_num, serv_info->serv_type, serv_info->pseudo_ch,
                    serv_info->actual_channel_num, serv_info->service_genre));
                break;

            case SOURCE_TYPE_BROADCASTER:
                status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(channel_num, serv_info, find_nearest_serv);
                break;

            default:
                EPGE_ERROR_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: Invalid sourceType"));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber"));

    return status;
}

#ifdef FEATURE_HYBRID_SERVICE_LIST
STATUS ENGAPIServiceQueryGetSIPreferredServiceInfo(_in_out_ EPG_SERVICE_INFO *service_info)
{
    STATUS status = ERROR;
    UBYTE serv_status = 0;
    USHORT srv_index = 0;
    LOCATOR curr_serv_loc = {0};
    BOOLEAN service_found = FALSE;
    EPG_SERVICE_INFO curr_service_info = {0};
    SI_PREFERENCE_FOR_HYBRID_SERVICE si_pref = SI_PREFERENCE_CURRENT_DECODING_SERVICE;

    EPGE_ENTRY_DBG(("ENGAPIServiceQuerySIPreferenceServiceInfo"));

    if (NULL != service_info)
    {
        if (service_info->hybrid_serv_info.delivery_type_mask == HYBRID_SERVICE)
        {
            si_pref = CLIENT_GetSIPreferenceForHybridService();
            if (SI_PREFERENCE_CURRENT_DECODING_SERVICE == si_pref)
            {
                ENGAPIStreamStateGetCurrentDecoderLocator(&curr_serv_loc);
                DVBSIM_CheckIfServRefIsInTable(&curr_serv_loc, &service_found, &srv_index);
                if (service_found == TRUE)
                {
                    status = DVBSIM_GetEPGServiceInfoAtIndex(srv_index, &curr_service_info);
                    if ((status == OK) && (service_info->pseudo_ch == curr_service_info.pseudo_ch))
                    {
                        memcpy(service_info,&curr_service_info, sizeof(EPG_SERVICE_INFO));
                    }
                }
            }
            else if (SI_PREFERENCE_IP_OVER_SAT == si_pref)
            {
                DVBSIM_CheckIfServRefIsInTable(&service_info->serv_locator, &service_found, &srv_index);
                if (service_found == TRUE)
                {
                    /*Gets the current service status and checks whether EITsch info is available or not.*/
                    serv_status = DVBSIM_GetServiceStatusAtIndex(srv_index);

                    if ((serv_status & SERV_EIT_TABLE1_LOADED) != SERV_EIT_TABLE1_LOADED)
                    {
                        /*As the EIT Sch info is not availabe for the current service, and this service is
                        HYBRID_SERVICE so get the service info of the alternate service.*/
                        DVBSIM_GetEPGServiceInfoAtIndex(
                            service_info->hybrid_serv_info.alternate_index, service_info);
                    }
                }
            }
        }
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIServiceQuerySIPreferenceServiceInfo: Input param is NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQuerySIPreferenceServiceInfo"));
    return status;
}
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

USHORT ENGAPIServiceQueryMarkFirstNNonStoredItems(_in_ UBYTE list_id,
    _in_ USHORT size)
{
    USHORT marked_services = 0;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryMarkFirstNNonStoredItems"));

    marked_services = MarkFirstNNonStoredItems(list_id, size);

    EPGE_EXIT_DBG(("ENGAPIServiceQueryMarkFirstNNonStoredItems"));

    return(marked_services);
}

BOOLEAN ENGAPIServiceQueryGetMarkedState(_in_ USHORT service_index, _in_ UBYTE list_id)
{
    BOOLEAN is_service_marked = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetMarkedState"));

    if (INVALID_SERVICE_INDEX != service_index)
    {
        is_service_marked = GetServiceMarkedState(service_index, list_id);
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetMarkedState"));

    return(is_service_marked);
}

USHORT ENGAPIServiceQueryMarkUnmarkServiceAtIndex(_in_ USHORT service_index,
    _in_ UBYTE list_id, _in_ UBYTE mark_id)
{
    USHORT mark_unmark_result   = LIST_MARK_FAIL;
    USHORT list_size            = 0;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryMarkUnmarkServiceAtIndex"));

    list_size = f_service_list[list_id].list_size;

    EPGE_DBG(("ENGAPIServiceQueryMarkUnmarkServiceAtIndex: Service Index[%d] List Size[%d] List ID[%d] Mark ID[%d]",
        service_index, list_size, list_id, mark_id));

    if (service_index >= list_size)
    {
        EPGE_DBG(("ENGAPIServiceQueryMarkUnmarkServiceAtIndex: Invalid Index"));
    }
    else
    {
        /* Added here, becoz the api MarkUnmarkService() is called for marking
           all the services in the list also. In this case, this api is called
           in 'for loop' upto list size to mark all the services*/

        if ((list_size > 0) && (f_service_list[list_id].is_valid == TRUE)
            && (f_service_list[list_id].criteria.type == LIST_SORT_TYPE_NONE))
        {
            mark_unmark_result = MarkUnmarkService(service_index, list_id, mark_id);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIServiceQueryMarkUnmarkServiceAtIndex:: Invalid Input param"));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIServiceQueryMarkUnmarkServiceAtIndex"));

    return mark_unmark_result;

}

USHORT ENGAPIServiceQueryMarkUnmarkAllServices(_in_ UBYTE list_id, _in_ UBYTE mark_id)
{
    USHORT num_services = 0;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryMarkUnmarkAllServices"));

    num_services = MarkUnmarkAllService(list_id, mark_id);

    EPGE_EXIT_DBG(("ENGAPIServiceQueryMarkUnmarkAllServices"));

    return num_services;
}

USHORT ENGAPIServiceQueryCopyEPGServiceList(_in_ UBYTE dst_list_id,
    _in_ UBYTE src_list_id, _in_ USHORT oper_mask)
{
    STATUS  status = ERROR;
    USHORT  copied_services = 0;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryCopyEPGServiceList"));

    if ((dst_list_id != src_list_id)
        && (f_service_list[src_list_id].is_valid == TRUE)
        && (f_service_list[dst_list_id].is_valid == TRUE)
        && (f_service_list[dst_list_id].list_access_mode == LIST_ACCESS_MODE_READ_WRITE)
        && (f_service_list[src_list_id].criteria.type == LIST_SORT_TYPE_NONE)
        && (f_service_list[dst_list_id].criteria.type == LIST_SORT_TYPE_NONE))
    {
        switch (f_service_list[dst_list_id].list_category)
        {
            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            {
                status = CopyToFavouriteList(dst_list_id,
                    src_list_id, oper_mask, &copied_services);
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            {
                status = CopyToBlockedList(dst_list_id, src_list_id, oper_mask,
                    &copied_services);
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            {
                status = CopyToOnsStoredList(src_list_id, oper_mask,
                    &copied_services);
            }
                break;

            default:
                EPGE_ERROR_DBG(("ENGAPIServiceQueryCopyEPGServiceList:: List category does not supported"));
                break;
        }

        /*Reset all the marked information in both source & destination list*/
        MarkUnmarkAllService(src_list_id, LIST_MARK_TYPE_UNMARKED);
        MarkUnmarkAllService(dst_list_id, LIST_MARK_TYPE_UNMARKED);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIServiceQueryCopyEPGServiceList:: Inavalid Input param"));
    }

    EPGE_DBG(("ENGAPIServiceQueryCopyEPGServiceList::Copied Services[%d]",copied_services));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryCopyEPGServiceList"));

    return copied_services;

}

/*************************************Function internal to APPEngine module*****************************************/

/*This function will return service info even if the passed channel is marked as invalid */
STATUS SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(_in_ SERVICE_CHANNEL_NUM channel_num,
                                                    _out_ EPG_SERVICE_INFO *serv_info, _in_ BOOLEAN find_nearest_serv)
{
    STATUS  status = ERROR;
    USHORT  serv_index = 0;
    BOOLEAN ch_found = FALSE;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber"));

    if (serv_info != NULL)
    {
        if (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices(channel_num))
        {
            serv_index = ONSIM_GetSlotIndexFromChannelNumber(channel_num, find_nearest_serv);
            status = ONSIM_GetEPGServiceInfoAtIndex(serv_index , serv_info, EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED);

            EPGE_DBG(("SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber::ONSIM_GetEPGServiceInfoAtIndex :status=%d ",status));
        }
        else
        {
            DVBSIM_CheckIfPseudoChIsInTable(channel_num, &ch_found, &serv_index, find_nearest_serv);

            if (TRUE == ch_found)
                status = DVBSIM_GetEPGServiceInfoAtIndex(serv_index , serv_info);

            EPGE_DBG(("SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber::DVBSIM_GetEPGServiceInfoAtIndex :status=%d ",status));
        }

        EPGE_DBG(("SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber: given_chan_num[%d] ser_type[%d] pseudo[%d] actual_chan[%d] ser_genre[%d]",
            channel_num, serv_info->serv_type, serv_info->pseudo_ch,
            serv_info->actual_channel_num, serv_info->service_genre));
    }
    EPGE_EXIT_DBG(("SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber"));

    return status;
}

/* Function to initialize unitialized global variables */
void SERVICEQUERY_InitGlobals(void)
{
    EPGE_ENTRY_DBG((" SERVICEQUERY_InitGlobals "));

    memset(f_service_list, 0x00, (EPGE_MAX_EPG_SERVICE_LIST * sizeof(EPG_SERVICE_LIST)));
    memset(f_sorted_list, 0x00, (EPGE_MAX_SORTED_LIST * sizeof(EPG_SERVICE_LIST_SORTED_DATABASE)));

#ifdef EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED
    memset(f_serv_name_cache, 0x00, (EPGE_DVBSIM_MAX_NUM_SERVICES * sizeof(SERVICE_NAME)));
#endif /*EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED*/
    EPGE_EXIT_DBG((" SERVICEQUERY_InitGlobals "));
}

STATUS SERVICEQUERY_Init(void)
{
    STATUS   status = ERROR;

    EPGE_ENTRY_DBG(("SERVICEQUERY_Init"));

    status = SERVICEQUERY_CreateSortedServiceDatebase(SORT_ACTION_SRV_QUERY_INIT);

    EPGE_EXIT_DBG(("SERVICEQUERY_Init"));

    return status;
}

STATUS SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter(_in_ EPG_SERVICE_LIST_FILTER * epg_serv_filter,
    _out_ DVB_SERVICE_FILTER * dvb_serv_filter)
{
    STATUS  status = ERROR;
    int nw_id_num = 0;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter"));

    if((epg_serv_filter != NULL)&&(dvb_serv_filter != NULL))
    {
        dvb_serv_filter->serv_type_mask = epg_serv_filter->serv_type_mask;
        dvb_serv_filter->net_type_mask = epg_serv_filter->net_type;

        memcpy(dvb_serv_filter->service_genre_info.genre_list,
            epg_serv_filter->service_genre_info.genre_list,
            epg_serv_filter->service_genre_info.genre_list_size);

        dvb_serv_filter->service_genre_info.genre_list_size = epg_serv_filter->service_genre_info.genre_list_size;
        dvb_serv_filter->service_genre_info.exclude         = epg_serv_filter->service_genre_info.exclude;
        dvb_serv_filter->start_chan_num         = epg_serv_filter->start_chan_num;
        dvb_serv_filter->end_chan_num           = epg_serv_filter->end_chan_num;
        dvb_serv_filter->num_required_serv      = epg_serv_filter->num_required_serv;
        dvb_serv_filter->group_sort_id          = epg_serv_filter->group_sort_id;
        dvb_serv_filter->fav_user_id_mask       = epg_serv_filter->fav_user_id_mask;
        dvb_serv_filter->other_nw_source_mask   = epg_serv_filter->other_nw_source_mask;
        dvb_serv_filter->filter_mask            = epg_serv_filter->filter_mask;
        dvb_serv_filter->nw_id_info.nw_id_list_size = epg_serv_filter->nw_id_info.nw_id_list_size;
        dvb_serv_filter->nw_id_info.include_flag = epg_serv_filter->nw_id_info.include_flag;
        for (nw_id_num = 0; nw_id_num < dvb_serv_filter->nw_id_info.nw_id_list_size; nw_id_num++)
        {
            dvb_serv_filter->nw_id_info.nw_id_list[nw_id_num] = epg_serv_filter->nw_id_info.nw_id_list[nw_id_num];
        }
        dvb_serv_filter->string_search_criteria = epg_serv_filter->string_search_criteria;
        dvb_serv_filter->access_criteria_type   = epg_serv_filter->access_criteria_type;
        dvb_serv_filter->ca_type_mask           = epg_serv_filter->ca_type_mask;
        dvb_serv_filter->delivery_type_mask = epg_serv_filter->delivery_type_mask;
        memcpy((void*)dvb_serv_filter->search_string, (void*)epg_serv_filter->search_string, sizeof(epg_serv_filter->search_string));

        status = OK;
    }
    EPGE_EXIT_DBG(("SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter"));

    return status;
}

STATUS
    SERVICEQUERY_GetPseudoChannelNumberFromServLocator(_in_ LOCATOR *serv_loc, _out_ SERVICE_CHANNEL_NUM *pseudo_ch)
    {
        STATUS              status          = ERROR;
        DVB_SERVICE_INFO    service_info    = {0};

        EPGE_ENTRY_DBG(("SERVICEQUERY_GetPseudoChannelNumberFromServLocator"));

        if((serv_loc != NULL) && (pseudo_ch != NULL))
        {
            switch(serv_loc->extra_info.cache_info.cache_type)
            {

                case LOCATOR_CACHE_TYPE_DVB_SI:
                    status = ENGAPIDvbSimGetServiceInfo(serv_loc, &service_info);
                    EPGE_DBG(("SERVICEQUERY_GetPseudoChannelNumberFromServLocator::ENGAPIDvbSimGetServiceInfo :status=%d ",status));
                    break;

                case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
                case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                    status = ENGAPIOnSimGetServiceInfo(serv_loc, &service_info);
                    EPGE_DBG(("SERVICEQUERY_GetPseudoChannelNumberFromServLocator::ENGAPIOnSimGetServiceInfo :status=%d ",status));
                    break;

                default:
                    EPGE_ERROR_DBG(("SERVICEQUERY_GetPseudoChannelNumberFromServLocator::Locator cache type does not match"));
                    break;
            }
            if(status == OK)
            {
                *pseudo_ch = service_info.pseudo_ch;
                EPGE_DBG(("SERVICEQUERY_GetPseudoChannelNumberFromServLocator: pseudo_ch[%d]",
                    *pseudo_ch));
            }
        }
        EPGE_EXIT_DBG(("SERVICEQUERY_GetPseudoChannelNumberFromServLocator"));

        return status;
    }

STATUS
    SERVICEQUERY_GetEPGServiceListFilterDetails(_in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,  _out_ ULONG *network_type,
                                        _out_ EPG_SERVICE_LIST_FILTER *broadcaster_filter , _out_ EPG_SERVICE_LIST_FILTER *ons_filter )
    {
        STATUS      status              = ERROR;
        UBYTE       filter_index        = 0;

        EPGE_ENTRY_DBG(("SERVICEQUERY_GetEPGServiceListFilterDetails"));
        for (filter_index = 0; filter_index < filter_count; filter_index++)
        {
            if (srv_filter[filter_index].net_type == NETWORK_TYPE_MASK_BROADCASTER)
            {
                *broadcaster_filter = srv_filter[filter_index];
                *network_type |= NETWORK_TYPE_MASK_BROADCASTER;
                status = OK;
            }
            else if(srv_filter[filter_index].net_type == NETWORK_TYPE_MASK_OTHER)
            {
                *ons_filter = srv_filter[filter_index];
                *network_type |= NETWORK_TYPE_MASK_OTHER;
                status = OK;
            }
            else
            {
                status = ERROR;
                break;
            }
        }
        EPGE_EXIT_DBG(("SERVICEQUERY_GetEPGServiceListFilterDetails"));
        return status;
    }

STATUS SERVICEQUERY_GetServiceNameAtIndex(_in_ SORT_DATA  *data,_out_ UBYTE *service_name,_in_out_  USHORT *size)
{
    STATUS status = ERROR;
    LOCATOR service_locator = {0};
    USHORT slot_index   = INVALID_ONS_SERVICE_INDEX;

#ifdef EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED

    SERVICE_CHANNEL_NUM fav_chan_num = 0;
    BOOLEAN ch_found = FALSE;
    USHORT broadcaster_idx = 0;

#endif

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetServiceNameAtIndex"));

    if (data->belongs_to == SERVICE_BELONGS_TO_BROADCASTER)
    {
#ifdef EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED
        memcpy(service_name, &f_serv_name_cache[data->main_index], *size);
        status = OK;
#else
        DVBSIM_GetServiceLocatorAtIndex(data->main_index, &service_locator);
        status = ENGAPIDvbSimGetServiceName(&service_locator, service_name, size);
#endif /*EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED*/
    }
    else if (data->belongs_to == SERVICE_BELONGS_TO_FTA)
    {
        status = GetONSStoredServiceNameBySlot(data->main_index, service_name, size);
    }
    else if (data->belongs_to == SERVICE_BELONGS_TO_FAVOURITE)
    {
        status = FAVOURITES_GetServiceLocatorAtIndex(data->main_index, &service_locator);
        if (status == OK)
        {
            if (service_locator.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_STORED)
            {
                status = FAVOURITES_GetFTAServiceSlotIndexFromFavouriteIndex(data->main_index, &slot_index);
                if ((status == OK) && (INVALID_ONS_SERVICE_INDEX != slot_index))
                {
                    GetONSStoredServiceNameBySlot(slot_index, service_name, size);
                }
            }
            else
            {
#ifdef EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED
                status = FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(data->main_index,&fav_chan_num, NULL);
                if (status == OK)
                {
                    DVBSIM_CheckIfPseudoChIsInTable(fav_chan_num, &ch_found, &broadcaster_idx, FALSE);
                    if(ch_found == TRUE)
                    {
                        memcpy(service_name, &f_serv_name_cache[broadcaster_idx], *size);
                    }
                    else
                    {
                        EPGE_DBG(("SERVICEQUERY_GetServiceNameAtIndex: Broadcaster service not found"));
                        status = ERROR;
                    }
                }

#else
                status = ENGAPIDvbSimGetServiceName(&service_locator, service_name, size);
#endif
            }
        }
    }
    EPGE_DBG(("SERVICEQUERY_GetServiceNameAtIndex: status = %u",status));
    EPGE_EXIT_DBG(("SERVICEQUERY_GetServiceNameAtIndex"));

    return status;
}

STATUS SERVICEQUERY_ProcessServiceBasedOnChannelNum(
    _in_ SERVICE_CHANNEL_NUM channel_num, _in_ EPG_SERVICE_LIST_FILTER*srv_filter,
    _in_ SERVICE_BELONGS_TO belongs_to, _out_ BOOLEAN *add_to_filtered_list)
    {
        STATUS              status                  = ERROR ;
        EPG_SERVICE_INFO    epg_serv_info           = {{0}};
        BOOLEAN             is_first_radio_service  = TRUE  ;
        LIST_SORT_CRITERIA  criteria = {0};
        USHORT order                 =  0;

        EPGE_ENTRY_DBG(("SERVICEQUERY_ProcessServiceBasedOnChannelNum"));

        status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(channel_num, &epg_serv_info, FALSE);
        EPGE_DBG(("SERVICEQUERY_ProcessServiceBasedOnChannelNum: channel_num[%d]",
            channel_num));

        if (belongs_to == SERVICE_BELONGS_TO_BROADCASTER)
        {
            *add_to_filtered_list= DVBSIM_ProcessService(epg_serv_info.serv_locator.loc.srv_ref,
                epg_serv_info.serv_type,epg_serv_info.actual_channel_num, srv_filter, &is_first_radio_service,&criteria,&order);
        }
        else
        {
            *add_to_filtered_list = ONSIM_ProcessService(epg_serv_info.serv_locator.loc.srv_ref,
                epg_serv_info.serv_type, epg_serv_info.actual_channel_num, srv_filter,&epg_serv_info.serv_info);
        }

        if(status != OK)
        {
            status = SQ_ERROR_SERVICE_NOT_FOUND;
        }

        EPGE_EXIT_DBG(("SERVICEQUERY_ProcessServiceBasedOnChannelNum"));
        return status;
    }

BOOLEAN
    SERVICEQUERY_ProcessServiceBasedOnSlot( _in_ UBYTE belongs_to, _in_ USHORT service_slot, _in_ EPG_SERVICE_LIST_FILTER*srv_filter)
    {
        BOOLEAN add_to_filtered_list    = FALSE ;

        EPGE_ENTRY_DBG(("SERVICEQUERY_ProcessServiceBasedOnSlot"));

        if (belongs_to == SERVICE_BELONGS_TO_BROADCASTER)
        {
            add_to_filtered_list= DVBSIM_ProcessServiceBasedOnSlot(srv_filter, service_slot);
            }
        else
        {
            add_to_filtered_list = ONSIM_ProcessServiceBasedOnSlot(srv_filter, service_slot);
        }

        EPGE_EXIT_DBG(("SERVICEQUERY_ProcessServiceBasedOnSlot"));
        return add_to_filtered_list;
    }


BOOLEAN
    SERVICEQUERY_ProcessSearchString(_in_ UBYTE* srv_title,
            _in_ USHORT srv_length,
            _in_ UBYTE (*string)[MAX_STRING_NAME_LEN],
            _in_ USHORT string_search_criteria)
    {
        BOOLEAN ret                                 = FALSE;
        STATUS  status                              = ERROR;
        UBYTE   list_index                          = 0;
        USHORT  search_string_len                   = 0;
        UBYTE cleanName[MAX_SERVICE_NAME_LEN]      = {0};

        /*ULive01941411 - Language prefix has to be removed, if present*/
        RemoveDvbCharecter(srv_title,cleanName);
        switch(string_search_criteria)
        {
            case START_WITH :
            {
                while(list_index < MAX_STRING_SEARCH)
                {
                    status = APIStrLen((void*)string[list_index], &search_string_len);
                    /* Exclude the NULL termination Char in the length*/
                    search_string_len--;
                    if( search_string_len > srv_length )
                    {
                        break;
                    }
                    /* ULive00971148: This is added for listing services which starts with lower as well as upper cases.
                        When application queries for Alphabetically sorted service list with a search string,
                          1) Engine converts the application search string/character to upper case.
                          2) Engine converts the already sorted database string/character to uppercase.
                        If the comparison matches Engine will add the service to the list.
                        This will ensure that none of the services are missed (lower or upper case) during listing of the Alphabetically sorted database.
                    */
                    cleanName[list_index]  = toupper( (int) cleanName[list_index]);
                    (*string)[list_index]  = toupper( (int) (*string)[list_index]);
                    if (0 == memcmp((void*)cleanName, (void*)string[list_index],search_string_len))
                    {
                        EPGE_DBG(("processServiceName strings are identical"));
                        ret = TRUE;
                        break;
                    }
                    list_index++;
                }

            }
            break;
            case END_WITH:
            case CONTAINS:
            default:
                EPGE_DBG(("SERVICEQUERY_processSearchString.search criteria not supported "));
                break;
        }
        return ret;
    }

STATUS SERVICEQUERY_CreateSortedServiceDatebase(_in_ SORT_ACTION action)
{
    STATUS status   = OK;
#ifdef EPGENGINE_SORTING_SUPPORTED
    USHORT list_max_size = EPGE_MAX_SORTED_LIST;
    UBYTE  db_index = 0;

    EPGE_ENTRY_DBG(("SERVICEQUERY_CreateSortedServiceDatebase"));

    EPGE_DBG((" SERVICEQUERY_CreateSortedServiceDatebase list_max_size[%d]action = %d",
        list_max_size, action));

    if (list_max_size <= 0 || (action == SORT_ACTION_NONE))
    {
        EPGE_DBG(("SERVICEQUERY_CreateSortedServiceDatebase SORTING NOT SUPPORTED"));
        return OK; /*Sorting not supported*/
    }
    status = InitSortedServicesDataBase(action);

#ifdef EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED
    status = GetFreeSortedDataBaseIndex(LIST_SORT_TYPE_ALPHABET, &db_index);
    EPGE_DBG(("SERVICEQUERY_CreateSortedServiceDatebase: Alphabet sorting index[%d] status[%d]",
        db_index, status));
    if (OK == status)
    {
        CreateServiceNameDatabase();
        PreProcessAndSortServiceList(LIST_SORT_TYPE_ALPHABET, db_index,action, CompareServiceName);
    }
#endif

#ifdef EPGENGINE_CHANNEL_NO_BASED_SORTING_SUPPORTED
    status = GetFreeSortedDataBaseIndex(LIST_SORT_TYPE_CHANNEL_NUMBER, &db_index);
    EPGE_DBG(("SERVICEQUERY_CreateSortedServiceDatebase: Channel sorting index[%d] status[%d]",
        db_index, status));
    if (OK == status)
    {
        PreProcessAndSortServiceList(LIST_SORT_TYPE_CHANNEL_NUMBER, db_index,action, CompareServiceNumber);
    }
#endif

#endif

    EPGE_DBG(("SERVICEQUERY_CreateSortedServiceDatebase: status[%d]", status));

    EPGE_EXIT_DBG(("SERVICEQUERY_CreateSortedServiceDatebase"));
    return status;
}

void
    SERVICEQUERY_ProcessNewSDT(_in_ BOOLEAN load_status)
    {
        EPGE_ENTRY_DBG(("SERVICEQUERY_ProcessNewSDT"));

#ifdef EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED
        f_sdt_table_load_status = load_status;
#endif
        EPGE_EXIT_DBG(("SERVICEQUERY_ProcessNewSDT"));
    }

STATUS SERVICEQUERY_FindNearestChannelNumber( _in_ BOOLEAN boundary_check,
    _in_ SERVICE_CHANNEL_NUM chan_num, _out_ SERVICE_CHANNEL_NUM *nearest_chan_num)
{
    STATUS status = ERROR;
    SERVICE_CHANNEL_NUM broadcaster_chan_num = ILLEGAL_CHANNEL_NUMBER ;
    SERVICE_CHANNEL_NUM fav_chan_num = ILLEGAL_CHANNEL_NUMBER ;
    SERVICE_CHANNEL_NUM ons_chan_num = ILLEGAL_CHANNEL_NUMBER ;
    BOOLEAN ch_found = FALSE ;
    USHORT fav_chan_diff = ILLEGAL_CHANNEL_NUMBER ;
	USHORT broadcaster_chan_diff = ILLEGAL_CHANNEL_NUMBER ;
	USHORT ons_chan_diff = ILLEGAL_CHANNEL_NUMBER;

	EPGE_ENTRY_DBG(("SERVICEQUERY_FindNearestChannelNumber"));

    /* If channel number does not exist, find a nearest channel number
    irrespective of BAT/NIT or FTA or Favourite service . So to check across all the
    three lists, boundary_check should be FALSE .*/
    EPGE_DBG(("SERVICEQUERY_FindNearestChannelNumber: chan_num = %u, boundary_check = %u",chan_num,boundary_check));

    if( (nearest_chan_num != NULL) && (boundary_check == FALSE))
    {
        status = DVBSIM_FindNearestChannelNumber( chan_num, &broadcaster_chan_num, &ch_found);
        if((status == OK) && (broadcaster_chan_num != ILLEGAL_CHANNEL_NUMBER))
            broadcaster_chan_diff = APPBASE_GetAbsoluteDifference(chan_num, broadcaster_chan_num) ;
        EPGE_DBG(("SERVICEQUERY_FindNearestChannelNumber: DVBSIM_FindNearestChannelNumber: status = %u, "
            "broadcaster_chan_num = %u, ch_found = %u, broadcaster_chan_diff = %u",status,broadcaster_chan_diff, ch_found, broadcaster_chan_diff));

        if(ch_found != TRUE)
        {
            status = ONSIM_FindNearestChannelNumber( chan_num, &ons_chan_num, &ch_found);
            if((status == OK) && (ons_chan_num != ILLEGAL_CHANNEL_NUMBER))
                ons_chan_diff = APPBASE_GetAbsoluteDifference(chan_num, ons_chan_num) ;
            EPGE_DBG(("SERVICEQUERY_FindNearestChannelNumber: ONSIM_FindNearestChannelNumber: status = %u, "
                "ons_chan_num = %u, ch_found = %u, ons_chan_diff= %u",status,ons_chan_num, ch_found, ons_chan_diff));
        }

        if(ch_found != TRUE)
        {
            status = FAVOURITES_FindNearestChannelNumber( chan_num, &fav_chan_num, &ch_found);
            if((status == OK) && (fav_chan_num != ILLEGAL_CHANNEL_NUMBER))
                fav_chan_diff = APPBASE_GetAbsoluteDifference(chan_num, fav_chan_num) ;
            EPGE_DBG(("SERVICEQUERY_FindNearestChannelNumber: FAVOURITES_FindNearestChannelNumber: status = %u,"
                " fav_chan_num = %u, ch_found = %u, fav_chan_diff= %u",status,fav_chan_num,ch_found, fav_chan_diff));
        }

        /*if difference between channel numbers are equal, return the small among two numbers or else find the smallest among three*/
        if ((broadcaster_chan_num != ILLEGAL_CHANNEL_NUMBER) && (ons_chan_num != ILLEGAL_CHANNEL_NUMBER) && (broadcaster_chan_diff == ons_chan_diff))
        {
            *nearest_chan_num = (broadcaster_chan_num < ons_chan_num) ? (broadcaster_chan_num) : (ons_chan_num);
            EPGE_DBG(("SERVICEQUERY_FindNearestChannelNumber: BAT/NIT & ONS: *nearest_chan_num  = %u",*nearest_chan_num ));
            status = OK;
        }
        else if ((ons_chan_num != ILLEGAL_CHANNEL_NUMBER) && (fav_chan_num != ILLEGAL_CHANNEL_NUMBER) && (ons_chan_diff == fav_chan_diff))
        {
            *nearest_chan_num = (ons_chan_num < fav_chan_num) ? (ons_chan_num) : (fav_chan_num);
            EPGE_DBG(("SERVICEQUERY_FindNearestChannelNumber: FAV & ONS: *nearest_chan_num  = %u",*nearest_chan_num ));
            status = OK;
        }
        else if((fav_chan_num != ILLEGAL_CHANNEL_NUMBER) && (broadcaster_chan_num != ILLEGAL_CHANNEL_NUMBER) && (fav_chan_diff == broadcaster_chan_diff))
        {
            *nearest_chan_num = (fav_chan_num < broadcaster_chan_num) ? (fav_chan_num):(broadcaster_chan_num);
            EPGE_DBG(("SERVICEQUERY_FindNearestChannelNumber: FAV & BAT/NIT: *nearest_chan_num  = %u",*nearest_chan_num ));
            status = OK;
        }
        else
        {
            *nearest_chan_num = ((fav_chan_diff < broadcaster_chan_diff)?((fav_chan_diff < ons_chan_diff)?fav_chan_num:ons_chan_num):((broadcaster_chan_diff < ons_chan_diff)? broadcaster_chan_diff : ons_chan_num));
            EPGE_DBG(("SERVICEQUERY_FindNearestChannelNumber: FAV BAT & ONS: *nearest_chan_num  = %u",*nearest_chan_num ));
            status = OK;
        }

        EPGE_DBG((" SERVICEQUERY_FindNearestChannelNumber: nearest_chan_num = %u",*nearest_chan_num));
    }

	EPGE_EXIT_DBG(("SERVICEQUERY_FindNearestChannelNumber"));
    return status ;

}

STATUS SERVICEQUERY_GetEPGServiceInfoForInvalidService(
     _in_ SERVICE_CHANNEL_NUM channel_num, _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetEPGServiceInfoForInvalidService"));

    if ((serv_info != NULL) && (channel_num != ILLEGAL_CHANNEL_NUMBER))
    {
        memset(serv_info, 0, sizeof(EPG_SERVICE_INFO));
        serv_info->pseudo_ch = channel_num;
        if (CLIENT_IsFavouriteLCNSupportEnabled() == TRUE)
        {
            serv_info->actual_channel_num = ILLEGAL_CHANNEL_NUMBER;
        }
        else
        {
            serv_info->actual_channel_num = channel_num;
        }
        serv_info->serv_user_info |= (FALSE
            << BIT_USED_FOR_SRV_AVAILABLE_IN_SRV_USER_INFO);
        serv_info->serv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        status = OK;
    }

    EPGE_DBG((" SERVICEQUERY_GetEPGServiceInfoForInvalidService : status[%d]",status));
    EPGE_EXIT_DBG(("SERVICEQUERY_GetEPGServiceInfoForInvalidService"));
    return status;
}

/*************************************Static functions*****************************************/

#ifdef EPGENGINE_SORTING_SUPPORTED

static STATUS InitSortedServicesDataBase(_in_ SORT_ACTION action)
{
    STATUS status = OK;
    USHORT loop_index = 0;

    EPGE_DBG(("InitSortedServicesDataBase actin = 0x%x", action));

    switch (action)
    {
    case SORT_ACTION_SRV_QUERY_INIT:
    case SORT_ACTION_BROADCASTER_UPDATE:
    case SORT_ACTION_ONS_UPDATE:
    case SORT_ACTION_SDT_UPDATE:
        /*Initilize the whole sorted data base on servive query init call*/
        memset(f_sorted_list, 0x00, (EPGE_MAX_SORTED_LIST * sizeof(EPG_SERVICE_LIST_SORTED_DATABASE)));
        break;

     case SORT_ACTION_FAV_UPDATE:
        if (FALSE == IsSingleSortedDataBase())
        {     /* This mean fav is sepearet sorted data base so on fav update reset only
                 fav data base part and update the sorted list size.*/
            for (loop_index = 0; loop_index < EPGE_MAX_SORTED_LIST; loop_index++)
            {
                EPGE_DBG(("InitSortedServicesDataBase SORT_ACTION_FAV_UPDATE list_size= %d fav_list_size = %d",
                f_sorted_list[loop_index].list_size,f_sorted_list[loop_index].fav_list_size));

                memset(&(f_sorted_list[loop_index].data[SORTED_FAV_SERVICE_START_INDEX]),
                    0x00 ,(EPGE_NV_MAX_FAV_SERVICES* sizeof(SORT_DATA)));
                f_sorted_list[loop_index].list_size = f_sorted_list[loop_index].list_size -
                    f_sorted_list[loop_index].fav_list_size;
                f_sorted_list[loop_index].fav_list_size = 0;
            }
        }
        else
        {   /*As fav is merged with ONS and BAT/NIT so reset the whole data base on Fav update*/
            memset(f_sorted_list, 0x00, (EPGE_MAX_SORTED_LIST * sizeof(EPG_SERVICE_LIST_SORTED_DATABASE)));
        }
        break;

    default:
        status = ERROR;
        EPGE_DBG((" !! InitSortedServicesDataBase dafault case ACTION NOT FOUND!!"));
        break;
    }

    EPGE_DBG(("InitSortedServicesDataBase status = %d ",status));
    return status;
}

static void PreProcessAndSortServiceList(_in_ LIST_SORT_TYPE sort_type, _in_ USHORT db_index,
   _in_ SORT_ACTION action, _in_ CompareService comp_func)
{

   EPGE_DBG(("PreProcessAndSortServiceList: sortType[%d] dbIndex[%d] sort_action[%d]",
       sort_type, db_index, action));

   if ((action == SORT_ACTION_NONE) || (db_index >= EPGE_MAX_SORTED_LIST))
   {
       EPGE_DBG(("PreProcessAndSortServiceList Invalid Parameter!!"));
       return;
   }

   if (IsSingleSortedDataBase())
   {
       /*Its a single sorted data baseso sort whole list together*/
       SortServiceList(sort_type, LIST_TYPE_MASK_ALL, db_index, comp_func);
   }
   else
   {
       /* This means ONS+BROADCASTER and FAV are two different - different sorted database.
          Sort the list accordingly */
       switch (action)
       {
       case SORT_ACTION_SRV_QUERY_INIT:
       case SORT_ACTION_BROADCASTER_UPDATE:
       case SORT_ACTION_ONS_UPDATE:
       case SORT_ACTION_SDT_UPDATE:
           /* SORT ONS+BROADCASTER data base */
           SortServiceList(sort_type, (LIST_TYPE_MASK_BROADCASTER_SERVICES | LIST_TYPE_MASK_ONS),
               db_index, comp_func);
           /* SORT FAV data base */
           SortServiceList(sort_type, LIST_TYPE_MASK_FAV, db_index, comp_func);
           break;

       case SORT_ACTION_FAV_UPDATE:
           /* SORT FAV data base */
           SortServiceList(sort_type, LIST_TYPE_MASK_FAV, db_index, comp_func);
           break;

       default:
           EPGE_DBG(("PreProcessAndSortServiceList ACTION not defined!!"));
           break;
       }
   }
}

static BOOLEAN IsSingleSortedDataBase(void)
{
    LIST_SORTING_DATA client_data = {0,0};
    BOOLEAN is_single_db = TRUE;

    if (OK == CLIENT_GetServiceListSortingData(&client_data))
    {
        EPGE_DBG((" IsSingleSortedDataBase client_data.list_group_mask = 0x%x sorting_enable_mask = 0x%x",
            client_data.list_group_mask,client_data.sorting_enable_mask));

        if (((client_data.list_group_mask == (LIST_TYPE_MASK_BROADCASTER_SERVICES | LIST_TYPE_MASK_ONS))
               && ((client_data.sorting_enable_mask  & (LIST_TYPE_MASK_BROADCASTER_SERVICES | LIST_TYPE_MASK_ONS))
               == (LIST_TYPE_MASK_BROADCASTER_SERVICES | LIST_TYPE_MASK_ONS)))
               || ((client_data.list_group_mask == LIST_TYPE_MASK_FAV) &&
               ((client_data.sorting_enable_mask & LIST_TYPE_MASK_FAV) == LIST_TYPE_MASK_FAV))
            )
        {
            is_single_db = FALSE;
        }
    }

    EPGE_DBG(("IsSingleSortedDataBase is_single_db = %d", is_single_db));
    return is_single_db;
}
#endif

static STATUS GetSortedDataBase(_in_ LIST_SORT_TYPE  type, _out_ EPG_SERVICE_LIST_SORTED_DATABASE  **sorted_db)
{
    STATUS status = ERROR;
    UBYTE  list_index = 0;
    USHORT list_max_size = EPGE_MAX_SORTED_LIST;

    for (list_index = 0; list_index < list_max_size; list_index++)
    {
        if (f_sorted_list[list_index].list_sort_type == type)
        {
            *sorted_db = &f_sorted_list[list_index];
            status = OK;
            break;
        }
    }

    EPGE_DBG(("GetSortedDataBase: status[%d] type[%d] index[%d] address[0x%x]",
        status, type, list_index, sorted_db));

    return status;
}

/*Function to get the index of new ServiceList from ServiceList array*/
static STATUS GetGeneralEPGServiceList(_in_out_ EPG_SERVICE_LIST   *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = ERROR;
    UBYTE serv_list_index = INVALID_SERVICE_LIST_INDEX;
    BOOLEAN list_found = FALSE;

    list_found = CheckIfServiceListAlreadyExist(serv_list->service_filter,
        serv_list->filter_count, serv_list->list_category, &serv_list_index,
        criteria);

    if((list_found == TRUE) && (serv_list_index != INVALID_SERVICE_LIST_INDEX))
    {
        f_service_list[serv_list_index].list_counter++;
        *serv_list  = f_service_list[serv_list_index];
        status      = OK;
    }
    else
    {
        status = GetNewServiceListindex(&serv_list_index);

        if((status == OK) && (serv_list_index != INVALID_SERVICE_LIST_INDEX))
        {
            memset(&f_service_list[serv_list_index],0,sizeof(EPG_SERVICE_LIST));
            if(criteria->type == LIST_SORT_TYPE_NONE)
            {
                status = PopulateFilteredGenereralEPGServiceList(serv_list_index, serv_list->service_filter,
                            serv_list->filter_count, serv_list);
            }
            else
            {
                status = PopulateSortedFilteredGenereralEPGServiceList(serv_list_index, serv_list->service_filter,
                            serv_list->filter_count, serv_list, criteria);
            }

            PrintServiceList(serv_list);
        }
        else
        {
            *list_status = NUM_LIST_EXCEED_MAX_GENERAL_LIST_CAPACITY;
        }
    }
    EPGE_DBG(("GetGeneralEPGServiceList: status[%d]",
        status));

    return status;
}

static STATUS PopulateFilteredGenereralEPGServiceList(_in_ UBYTE serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
    _out_ EPG_SERVICE_LIST *serv_list)
{
    STATUS status = ERROR;
    UBYTE filt_index = 0;
    UBYTE sub_list_index = 0;
    UBYTE fav_filter_count = 0;
    USHORT list_size = 0;

    while (filt_index < filter_count)
    {
        if (srv_filter[filt_index].fav_user_id_mask != USER_INFO_NONE)
        {
            if (((filt_index + 1) < EPGE_MAX_FILTER_COUNT) && (srv_filter[filt_index + 1].fav_user_id_mask != USER_INFO_NONE))
            {
                fav_filter_count = 2;
                filt_index += 2;
            }
            else
            {
                fav_filter_count = 1;
                filt_index += 1;
            }

            EPGE_DBG(("PopulateFilteredGenereralEPGServiceList: num of fav filter[%d]",
                fav_filter_count));
            status = FAVOURITES_GetFilteredFavouriteServiceList(&(srv_filter[filt_index - fav_filter_count]),fav_filter_count,
                        &f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_fav_list);

            if ((status == OK) && (f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_fav_list != NULL))
            {
                f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV;
                f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service =
                    f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_fav_list->list_size;
                list_size += f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service;
                EPGE_DBG(("PopulateFilteredGenereralEPGServiceList: FAVOURITE num_ser[%d]",
                    f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service));
                ++sub_list_index;
            }
        }
        else if (srv_filter[filt_index].net_type == NETWORK_TYPE_MASK_BROADCASTER)
        {
            status = DVBSIM_GetFilteredBroadcasterServiceList(&(srv_filter[filt_index]),
                        &f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list);

            if((status == OK) && (f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list != NULL))
            {
                f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER;
                f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service =
                    f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list->num_services;
                list_size += f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service;
                EPGE_DBG(("PopulateFilteredGenereralEPGServiceList: NETWORK_TYPE_MASK_BROADCASTER num_ser[%d]",
                    f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service));
                ++sub_list_index;
            }
            ++filt_index;
        }
        else if (srv_filter[filt_index].net_type == NETWORK_TYPE_MASK_OTHER)
        {
            status = ONSIM_GetFilteredOtherNetworkStoredServiceList(&(srv_filter[filt_index]),
                        &f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list);

            if ((status == OK) && (f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list != NULL))
            {
                f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED;
                f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service =
                    f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list->num_services;
                list_size += f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service;
                EPGE_DBG(("PopulateFilteredGenereralEPGServiceList: NETWORK_TYPE_MASK_OTHER num_ser[%d]",
                    f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service));
                ++sub_list_index;
            }
            ++filt_index;
        }
    }

    if(status == OK)
    {
        /* This is to remove the BROADCASTER services from the
        composite service list (BROADCASTER + Other network).
        As all the BROADCASTER services are included in
        stored services.*/
        if (DVBSIM_IsBroadcasterServicesIncludedInStoredServices() == TRUE)
        {
            RemoveBroadcasterServicesFromCompositeList(srv_filter,
                filter_count, serv_list_index, &list_size);
        }

        f_service_list[serv_list_index].is_valid = TRUE;
        f_service_list[serv_list_index].list_size = list_size;
        f_service_list[serv_list_index].num_valid_service = list_size;
        f_service_list[serv_list_index].list_id = serv_list_index;
        f_service_list[serv_list_index].filter_count = filter_count;
        f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_GENERAL;
        f_service_list[serv_list_index].list_counter = 1;
        f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
        f_service_list[serv_list_index].list_type = serv_list->list_type;
        f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
        memcpy(&(f_service_list[serv_list_index].service_filter),
            srv_filter, (EPGE_MAX_FILTER_COUNT * sizeof(EPG_SERVICE_LIST_FILTER)));

        *serv_list = f_service_list[serv_list_index];
        EPGE_DBG(("PopulateFilteredGenereralEPGServiceList: list_size[%d] list_id[%d] filter_cnt[%d]",
            list_size, serv_list_index, filter_count));
    }

    return status;
}

static STATUS PopulateSortedFilteredGenereralEPGServiceList(_in_ UBYTE serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
    _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA *criteria)

{
    STATUS    status       = ERROR;
    USHORT    filt_index   = 0;
    UBYTE fav_filter_count = 0;
    UBYTE fav_filt_index   = 0;
    UBYTE broadcaster_filt_index   = 0;
    UBYTE ons_filt_index   = 0;
    USHORT filt_list_index = 0;
    BOOLEAN is_broadcaster_serv_subset_of_ONS = FALSE;
    SERVICE_CHANNEL_NUM  chan_num = 0;
    SERVICE_CHANNEL_NUM  fav_chan_num = 0;
    FILTER_PROPERTY_MASK serv_filter_mask = 0;
    BOOLEAN   add_to_filtered_list        = FALSE;
    SHORT     list_index       = 0;
    USHORT    max_broadcaster_services = 0;
    USHORT    max_ons_services = 0;
    USHORT    max_fav_services = 0;
    USHORT sorted_db_index = 0;
    USHORT end_index = 0;
    USHORT count = 0;
    EPG_SERVICE_LIST_SORTED_DATABASE  *sorted_db  = NULL;
    GENERAL_EPG_SERVICE_SUB_LIST    *dvb_sub_list = NULL;
    GENERAL_EPG_SERVICE_SUB_LIST    *ons_sub_list = NULL;
    GENERAL_EPG_SERVICE_SUB_LIST    *fav_sub_list = NULL;
     EPG_SERVICE_INFO epg_serv_info = {{0}};

    status = GetSortedDataBase(criteria->type, &sorted_db);

    if (OK == status)
    {
        dvb_sub_list = &f_service_list[serv_list_index].list.general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_BROADCASTER_INDEX];
        ons_sub_list = &f_service_list[serv_list_index].list.general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_ONS_INDEX];
        fav_sub_list = &f_service_list[serv_list_index].list.general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_FAV_INDEX];
        dvb_sub_list->type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER;
        ons_sub_list->type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED;
        fav_sub_list->type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV;

        while ((filt_index < filter_count) && (OK == status))
        {
            if (srv_filter[filt_index].fav_user_id_mask != USER_INFO_NONE)
            {
                fav_filt_index = filt_index;
                max_fav_services = EPGE_NV_MAX_FAV_SERVICES;
                status |= FAVOURITES_GetNewFilteredFavouriteServiceList(&fav_sub_list->filt_list.filtered_fav_list);

                if (((filt_index + 1) < EPGE_MAX_FILTER_COUNT) && (srv_filter[filt_index + 1].fav_user_id_mask != USER_INFO_NONE))
                {
                    fav_filter_count = 2;
                    filt_index += 2;
                }
                else
                {
                    fav_filter_count = 1;
                    filt_index += 1;
                }
                EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList: num of fav filter[%d]", fav_filter_count));
            }
            else if (srv_filter[filt_index].net_type == NETWORK_TYPE_MASK_BROADCASTER)
            {
                broadcaster_filt_index = filt_index;
                serv_filter_mask = serv_filter_mask | FPROP_NETWORK_TYPE_BROADCASTER_MASK;
                ++filt_index;
                max_broadcaster_services = EPGE_DVBSIM_MAX_NUM_SERVICES;
                status |= DVBSIM_GetNewFilteredBroadcasterServiceList(&dvb_sub_list->filt_list.filtered_broadcaster_list);
            }
            else if (srv_filter[filt_index].net_type == NETWORK_TYPE_MASK_OTHER)
            {
                ons_filt_index = filt_index;
                serv_filter_mask = serv_filter_mask | FPROP_NETWORK_TYPE_OTHER_MASK;
                ++filt_index;
                max_ons_services = EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
                status |= ONSIM_GetNewFilteredOtherNetworkServiceList(&ons_sub_list->filt_list.filtered_ons_list);
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG((" Sorted Service List Not Found "));
    }

    if (OK == status)
    {
        is_broadcaster_serv_subset_of_ONS = DVBSIM_IsBroadcasterServicesIncludedInStoredServices();
        EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList::is_broadcaster_serv_subset_of_ONS = %d ",
            is_broadcaster_serv_subset_of_ONS));

#ifdef EPGENGINE_SORTING_SUPPORTED
        if (! IsSingleSortedDataBase()&& (criteria->order == LIST_SORT_ORDER_DESCENDING))
        {
            end_index = SORTED_FAV_SERVICE_START_INDEX + sorted_db->fav_list_size;
            list_index = end_index -1;
        }
        else
 #endif
        {
            end_index = sorted_db->list_size;
            list_index = (criteria->order == LIST_SORT_ORDER_DESCENDING)? (end_index - 1) : 0;
        }
        while ((list_index < end_index) && (list_index >= 0))
        {
            add_to_filtered_list = FALSE;

            if ((FALSE == is_broadcaster_serv_subset_of_ONS) &&
                ((serv_filter_mask & FPROP_NETWORK_TYPE_BROADCASTER_MASK) == FPROP_NETWORK_TYPE_BROADCASTER_MASK) &&
                (sorted_db->data[list_index].belongs_to == SERVICE_BELONGS_TO_BROADCASTER))
            {
                    add_to_filtered_list = SERVICEQUERY_ProcessServiceBasedOnSlot(sorted_db->data[list_index].belongs_to,
                        sorted_db->data[list_index].main_index, &srv_filter[broadcaster_filt_index]);
            }
            else if ((sorted_db->data[list_index].belongs_to == SERVICE_BELONGS_TO_FTA) &&
                 ((serv_filter_mask & FPROP_NETWORK_TYPE_OTHER_MASK) == FPROP_NETWORK_TYPE_OTHER_MASK))
            {
                if (ONSIM_IsServiceAvailable(sorted_db->data[list_index].main_index) == TRUE)
                {
                    status = ONSIM_GetEPGServiceInfoAtIndex(sorted_db->data[list_index].main_index , &epg_serv_info, EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED);
                   if ((status == OK) && (ONSIM_IsHiddenChannel(epg_serv_info.actual_channel_num) == FALSE))
                   {
                       add_to_filtered_list = SERVICEQUERY_ProcessServiceBasedOnSlot(sorted_db->data[list_index].belongs_to,
                        sorted_db->data[list_index].main_index, &srv_filter[ons_filt_index]);
                   }
                }
            }
            else
            {   /* Before checking for FAV check whether data base for fav is common or its a seperate data base*/
#ifdef EPGENGINE_SORTING_SUPPORTED
                if (! IsSingleSortedDataBase())
                {
                    /*If FAV is different database then manuplate the indexs to point to currect location. */
                    EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList() list_index = %d end_index = %d sorted_db->fav_list_size = %d",
                        list_index,end_index,sorted_db->fav_list_size));

                    /*Check if Fav is seperate sorted data base and current counter reached to end of BAT+ONS sorted list*/
                    if (criteria->order == LIST_SORT_ORDER_DESCENDING )
                    {
                        if (list_index == (end_index - (sorted_db->fav_list_size))-1)
                        {
                            end_index =  sorted_db->list_size - sorted_db->fav_list_size;
                            list_index = end_index -1;
                        }
                    }
                    else if (list_index == (end_index - (sorted_db->fav_list_size)))
                    {
                        end_index =  SORTED_FAV_SERVICE_START_INDEX + sorted_db->fav_list_size;
                        list_index = SORTED_FAV_SERVICE_START_INDEX;
                    }
                    EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList() after changes criteria->order = %d "
                        "list_index = %d end_index = %d sorted_db->fav_list_size = %d",
                        criteria->order,list_index,end_index,sorted_db->fav_list_size));
                }
#endif /*EPGENGINE_SORTING_SUPPORTED*/

                if ((sorted_db->data[list_index].belongs_to == SERVICE_BELONGS_TO_FAVOURITE) &&
                    (fav_filter_count > 0))
            {
                add_to_filtered_list = FAVOURITES_IsServiceNeedToAddInFilteredFavouriteList(&srv_filter[fav_filt_index],
                                fav_filter_count, sorted_db->data[list_index].main_index, &chan_num);
                /*If list type is unique we  should not add the already added channel in filtered list*/
                if ((TRUE == add_to_filtered_list) &&
                    srv_filter[fav_filt_index].list_type == EPG_SERVICE_LIST_TYPE_UNIQUE)
                {
                    count = 0;

                    while (count < filt_list_index)
                    {
                        if (count < max_broadcaster_services)
                            sorted_db_index = SERVICE_INDEX(dvb_sub_list->filt_list.filtered_broadcaster_list->mark_cache_index[count]);
                        else if (count < (max_broadcaster_services + max_ons_services))
                            sorted_db_index = SERVICE_INDEX(ons_sub_list->filt_list.filtered_ons_list->mark_cache_index[count - max_broadcaster_services]);
                        else if (count < (max_broadcaster_services + max_ons_services + max_fav_services))
                            sorted_db_index = SERVICE_INDEX(fav_sub_list->filt_list.filtered_fav_list->mark_cache_index[count - (max_broadcaster_services + max_ons_services)]);

                        if (sorted_db->data[sorted_db_index].belongs_to == SERVICE_BELONGS_TO_FAVOURITE)
                        {
                            FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(sorted_db->data[sorted_db_index].main_index,
                                &fav_chan_num, NULL);

                            if (fav_chan_num == chan_num)
                            {
                                add_to_filtered_list = FALSE;
                                break;
                            }
                        }
                        ++count;
                    }
                }
            }
            }


            EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList ::add_to_filtered_list=%d filt_list_index=%d list_index=%d ",
                        add_to_filtered_list, filt_list_index, list_index));

            if (TRUE == add_to_filtered_list)
            {
                if (filt_list_index < max_broadcaster_services)
                {
                    dvb_sub_list->filt_list.filtered_broadcaster_list->mark_cache_index[filt_list_index] = list_index;
                }
                else if (filt_list_index < (max_broadcaster_services + max_ons_services))
                {
                    ons_sub_list->filt_list.filtered_ons_list->mark_cache_index[filt_list_index - max_broadcaster_services] = list_index;
                }
                else if (filt_list_index < (max_broadcaster_services + max_ons_services + max_fav_services))
                {
                    fav_sub_list->filt_list.filtered_fav_list->mark_cache_index[filt_list_index - (max_broadcaster_services + max_ons_services)] = list_index;
                }
                filt_list_index++;
            }

            list_index = (criteria->order == LIST_SORT_ORDER_DESCENDING)? (list_index - 1) : (list_index + 1);
        }
        EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList: num of filtered services [%d]", filt_list_index));
    }

    if (status == OK)
    {
        if (filt_list_index <= max_broadcaster_services)
        {
            dvb_sub_list->num_service = filt_list_index;
        }
        else if (filt_list_index <= (max_broadcaster_services + max_ons_services))
        {
            dvb_sub_list->num_service = max_broadcaster_services;
            ons_sub_list->num_service = filt_list_index - max_broadcaster_services;
        }
        else if (filt_list_index <= (max_broadcaster_services + max_ons_services + max_fav_services))
        {
            dvb_sub_list->num_service = max_broadcaster_services;
            ons_sub_list->num_service = max_ons_services;
            fav_sub_list->num_service = filt_list_index - (max_broadcaster_services + max_ons_services);
        }

        EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList: max_bat[%d] max_ons[%d] max_fav[%d]",
            dvb_sub_list->num_service, ons_sub_list->num_service, fav_sub_list->num_service));

        if (dvb_sub_list->num_service > 0)
        {
            dvb_sub_list->filt_list.filtered_broadcaster_list->in_use = TRUE;
        }
        else /*CQ 01264870: To avaoid the list corruption, sublist is pointing to NULL */
        {
            dvb_sub_list->filt_list.filtered_broadcaster_list = NULL;
            dvb_sub_list->type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_NONE;
        }

        if (ons_sub_list->num_service > 0)
        {
            ons_sub_list->filt_list.filtered_ons_list->in_use = TRUE;
        }
        else
        {
            ons_sub_list->filt_list.filtered_ons_list = NULL;
            ons_sub_list->type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_NONE;
        }

        if (fav_sub_list->num_service > 0)
        {
            fav_sub_list->filt_list.filtered_fav_list->in_use = TRUE;
        }
        else
        {
            fav_sub_list->filt_list.filtered_fav_list = NULL;
            fav_sub_list->type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_NONE;
        }

        EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList: in_use changes done"));

        f_service_list[serv_list_index].is_valid = TRUE;
        f_service_list[serv_list_index].list_size = filt_list_index;
        f_service_list[serv_list_index].num_valid_service = filt_list_index;
        f_service_list[serv_list_index].list_id = serv_list_index;
        f_service_list[serv_list_index].filter_count = filter_count;
        f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_GENERAL;
        f_service_list[serv_list_index].list_counter = 1;
        f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
        f_service_list[serv_list_index].list_type = serv_list->list_type;
        f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
        f_service_list[serv_list_index].sorted_db = sorted_db;
        EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList: ListVarible changes done"));
        memcpy(&f_service_list[serv_list_index].criteria, criteria, sizeof(LIST_SORT_CRITERIA));
        memcpy(&(f_service_list[serv_list_index].service_filter),
        srv_filter, (EPGE_MAX_FILTER_COUNT * sizeof(EPG_SERVICE_LIST_FILTER)));
        *serv_list = f_service_list[serv_list_index];
        EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList: filter changes done"));
    }

    EPGE_DBG(("PopulateSortedFilteredGenereralEPGServiceList: status [%d]",status));

    return status;
}

static void RemoveBroadcasterServicesFromCompositeList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ UBYTE filter_count, _in_ UBYTE serv_list_index, _out_ USHORT *list_size)
{
    USHORT filt_index = 0;
    ULONG net_type = 0;
    UBYTE sub_list_index = 0;
    BOOLEAN loop_brk = FALSE;
    BOOLEAN broadcaster_filter = FALSE;
    BOOLEAN ons_filter = FALSE;

    if (OK == GetGeneralSubListIndex(&f_service_list[serv_list_index].list.general_serv_list,
        GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER ,&sub_list_index))
    {
        for (filt_index = 0; (loop_brk == FALSE) && (filt_index < filter_count); filt_index++)
        {
            net_type = srv_filter[filt_index].net_type;
            switch (net_type)
            {
                case NETWORK_TYPE_MASK_BROADCASTER:
                    broadcaster_filter = TRUE;
                    if ((broadcaster_filter == TRUE) && (ons_filter == TRUE))
                    {
                        *list_size -= f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service;
                        f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_NONE;
                        f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service= 0;
                        f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list->in_use = FALSE;
                        f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list->num_services = 0;
                        f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list = NULL;
                        loop_brk = TRUE;
                    }
                    break;
                case NETWORK_TYPE_MASK_OTHER:
                    ons_filter = TRUE;
                    if ((broadcaster_filter == TRUE) && (ons_filter == TRUE))
                    {
                        *list_size -= f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service;
                        f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_NONE;
                        f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].num_service= 0;
                        f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list->in_use = FALSE;
                        f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list->num_services = 0;
                        f_service_list[serv_list_index].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list = NULL;
                        loop_brk = TRUE;
                    }
                    break;
            }
        }
    }
}

static STATUS GetFavouriteEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list,
        _out_ EPG_SERVICE_LIST_STATUS *list_status, _in_ LIST_SORT_CRITERIA   *criteria)
{
    STATUS      status              = ERROR;
    UBYTE       serv_list_index     = INVALID_SERVICE_LIST_INDEX;
    BOOLEAN     list_found          = FALSE;

    list_found = CheckIfServiceListAlreadyExist(serv_list->service_filter,
        serv_list->filter_count, serv_list->list_category,
        &serv_list_index, criteria);
    if(list_found == TRUE)
    {
        f_service_list[serv_list_index].list_counter++;
        *serv_list  = f_service_list[serv_list_index];
        status      = OK;
    }
    else
    {
        status = GetNewServiceListindex(&serv_list_index);
        if((status == OK) && (serv_list_index != INVALID_SERVICE_LIST_INDEX))
        {
            memset(&f_service_list[serv_list_index], 0, sizeof(EPG_SERVICE_LIST));

            if (LIST_SORT_TYPE_NONE == criteria->type)
            {
                status = PopulateFilteredFavouriteEPGServiceList(serv_list_index,
                            serv_list->service_filter, serv_list->filter_count, serv_list);
            }
            else
            {
                status = PopulateSortedFilteredFavouriteEPGServiceList(serv_list_index,
                            serv_list->service_filter, serv_list->filter_count, serv_list, criteria);
            }
        }

        if(status == ERROR)
        {
            *list_status = NUM_LIST_EXCEED_MAX_FAVOURITE_LIST_CAPACITY;
        }
    }
    return status;
}

#ifdef FEATURE_SKIPPED_SERVICE
static STATUS GetSkippedEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list,
        _out_ EPG_SERVICE_LIST_STATUS *list_status, _in_ LIST_SORT_CRITERIA   *criteria)
{
    STATUS      status              = ERROR;
    UBYTE       serv_list_index     = INVALID_SERVICE_LIST_INDEX;
    BOOLEAN     list_found          = FALSE;

    list_found = CheckIfServiceListAlreadyExist(serv_list->service_filter,
        serv_list->filter_count, serv_list->list_category,
        &serv_list_index, criteria);
    if(list_found == TRUE)
    {
        f_service_list[serv_list_index].list_counter++;
        *serv_list  = f_service_list[serv_list_index];
        status      = OK;
    }
    else
    {
        status = GetNewServiceListindex(&serv_list_index);
        if((status == OK) && (serv_list_index != INVALID_SERVICE_LIST_INDEX))
        {
            memset(&f_service_list[serv_list_index], 0, sizeof(EPG_SERVICE_LIST));
            status = PopulateFilteredSkippedEPGServiceList(serv_list_index,
                            serv_list->service_filter, serv_list->filter_count, serv_list);
        }
        if(status == ERROR)
        {
            *list_status = NUM_LIST_EXCEED_MAX_SKIPPED_SERVICE_LIST_CAPACITY;
        }
    }
    return status;
}
#endif /* FEATURE_SKIPPED_SERVICE */

static STATUS
    GetBlockEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria)
    {
        STATUS      status              = ERROR;
        UBYTE       serv_list_index     = INVALID_SERVICE_LIST_INDEX;
        BOOLEAN     list_found          = FALSE;

        list_found = CheckIfServiceListAlreadyExist(serv_list->service_filter,
            serv_list->filter_count, serv_list->list_category, &serv_list_index,
            criteria);

        if(list_found == TRUE)
        {
            f_service_list[serv_list_index].list_counter++;
            *serv_list  = f_service_list[serv_list_index];
            status      = OK;
        }
        else
        {
            status = GetNewServiceListindex(&serv_list_index);
            if((status == OK) && (serv_list_index != INVALID_SERVICE_LIST_INDEX))
            {
                memset(&f_service_list[serv_list_index],0,sizeof(EPG_SERVICE_LIST));
                status = PopulateFilteredBlockEPGServiceList(serv_list_index,
                    serv_list->service_filter, serv_list->filter_count, serv_list);
            }

            if(status == ERROR)
            {
                *list_status = NUM_LIST_EXCEED_MAX_BLOCK_LIST_CAPACITY;
            }
        }
        return status;
    }

static STATUS
    GetProfileEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria)
    {
        STATUS      status              = ERROR;
        UBYTE       serv_list_index     = INVALID_SERVICE_LIST_INDEX;
        BOOLEAN     list_found          = FALSE;

        list_found = CheckIfServiceListAlreadyExist(serv_list->service_filter,
            serv_list->filter_count, serv_list->list_category, &serv_list_index,
            criteria);

        if(list_found == TRUE)
        {
            f_service_list[serv_list_index].list_counter++;
            *serv_list  = f_service_list[serv_list_index];
            status      = OK;
        }
        else
        {
            status = GetNewServiceListindex(&serv_list_index);
            if((status == OK) && (serv_list_index != INVALID_SERVICE_LIST_INDEX))
            {
                memset(&f_service_list[serv_list_index],0,sizeof(EPG_SERVICE_LIST));
                status = PopulateFilteredProfileEPGServiceList(serv_list_index,
                    serv_list->service_filter, serv_list->filter_count, serv_list);
            }

            if(status == ERROR)
            {
                *list_status = NUM_LIST_EXCEED_MAX_PROFILE_SERVICE_LIST_CAPACITY;
            }
        }
        return status;
    }

static STATUS GetCategoryEPGServiceList(_in_out_ EPG_SERVICE_LIST  *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
         _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS      status              = ERROR;
    UBYTE       serv_list_index     = INVALID_SERVICE_LIST_INDEX;
    BOOLEAN     list_found          = FALSE;

     list_found = CheckIfServiceListAlreadyExist(serv_list->service_filter,
        serv_list->filter_count, serv_list->list_category, &serv_list_index,
        criteria);
    if(list_found == TRUE)
    {
        f_service_list[serv_list_index].list_counter++;
        *serv_list  = f_service_list[serv_list_index];
        status      = OK;
    }
    else
    {
        status = GetNewServiceListindex(&serv_list_index);
        if((status == OK) && (serv_list_index != INVALID_SERVICE_LIST_INDEX))
        {
            memset(&f_service_list[serv_list_index],0,sizeof(EPG_SERVICE_LIST));

            if((criteria->type == LIST_SORT_TYPE_NONE) || (criteria->type == LIST_SORT_TYPE_GENRE))
            {
                status = PopulateFilteredCategoryEPGServiceList(serv_list_index,
                            serv_list->service_filter, serv_list->filter_count, serv_list, criteria);
            }
            else
            {
                status = PopulateSortedFilteredCategoryEPGServiceList(serv_list_index,
                            serv_list->service_filter, serv_list->filter_count, serv_list, criteria);
            }
        }

        if(status == ERROR)
        {
            *list_status = NUM_LIST_EXCEED_MAX_CATEGORY_LIST_CAPACITY;
        }
    }
    return status;
}

static STATUS GetAutoFavouriteEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list,
            _out_ EPG_SERVICE_LIST_STATUS *list_status, _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = ERROR;

#ifdef FEATURE_AUTO_FAVOURITES
    UBYTE       serv_list_index     = INVALID_SERVICE_LIST_INDEX;
    BOOLEAN     list_found          = FALSE;

    list_found = CheckIfServiceListAlreadyExist(serv_list->service_filter,
        serv_list->filter_count, serv_list->list_category, &serv_list_index, criteria);
    EPGE_DBG(("GetAutoFavouriteEPGServiceList: CheckIfServiceListAlreadyExist()"
        " list_found [%d] ", list_found));

    if (list_found == TRUE)
    {
        f_service_list[serv_list_index].list_counter++;
        *serv_list  = f_service_list[serv_list_index];
        status      = OK;
    }
    else
    {
        status = GetNewServiceListindex(&serv_list_index);
        EPGE_DBG(("GetAutoFavouriteEPGServiceList: GetNewServiceListindex()"
            " serv_list_index [%d] ", serv_list_index));

        if (status == OK)
        {
            memset(&f_service_list[serv_list_index],0,sizeof(EPG_SERVICE_LIST));
            status = PopulateFilteredAutoFavouriteEPGServiceList(serv_list_index,
                            serv_list->service_filter, serv_list->filter_count,
                            serv_list, criteria);
        }

        if (status == ERROR)
        {
            *list_status = NUM_LIST_EXCEED_MAX_AUTO_FAVOURITES_LIST_CAPACITY;
        }
    }

#endif /* FEATURE_AUTO_FAVOURITES */

    EPGE_DBG(("GetAutoFavouriteEPGServiceList: status [%d]", status));
    return status;
}

static STATUS GetOtherNetworkSearchEPGServiceList(_in_out_ EPG_SERVICE_LIST    *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS      status              = ERROR;
    UBYTE       serv_list_index     = INVALID_SERVICE_LIST_INDEX;
    BOOLEAN     list_found          = FALSE;

    list_found = CheckIfServiceListAlreadyExist(serv_list->service_filter,
        serv_list->filter_count, serv_list->list_category, &serv_list_index,
        criteria);

    EPGE_DBG(("GetOtherNetworkSearchEPGServiceList: List_Found:%d", list_found));
    if(list_found == FALSE)
    {
        status = GetNewServiceListindex(&serv_list_index);
        if((status == OK) && (serv_list_index != INVALID_SERVICE_LIST_INDEX))
        {
            memset(&f_service_list[serv_list_index],0,sizeof(EPG_SERVICE_LIST));
            status = PopulateFilteredOtherNetworkSearchEPGServiceList(serv_list_index, serv_list->service_filter, serv_list->filter_count, serv_list);
        }
    }
    if((list_found == TRUE) || (status == ERROR))
    {
        *list_status = NUM_LIST_EXCEED_MAX_OTHER_NETWORK_SEARCH_LIST_CAPACITY;
    }
    return status;
}

static STATUS GetOtherNetworkStoredEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list, _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS      status              = ERROR;
    UBYTE       serv_list_index     = INVALID_SERVICE_LIST_INDEX;
    BOOLEAN     list_found          = FALSE;

    list_found = CheckIfServiceListAlreadyExist(serv_list->service_filter,
        serv_list->filter_count, serv_list->list_category, &serv_list_index,
        criteria);

    if((list_found == TRUE) && (serv_list_index != INVALID_SERVICE_LIST_INDEX))
    {
        f_service_list[serv_list_index].list_size =
            f_service_list[serv_list_index].list.other_nw_stored_list.filtered_ons_list->num_services;
        f_service_list[serv_list_index].num_valid_service =
            f_service_list[serv_list_index].list.other_nw_stored_list.filtered_ons_list->num_services;
        f_service_list[serv_list_index].list_counter++;
        *serv_list  = f_service_list[serv_list_index];
        status      = OK;
    }
    else
    {
        status = GetNewServiceListindex(&serv_list_index);
        if((status == OK) && (serv_list_index != INVALID_SERVICE_LIST_INDEX))
        {
            memset(&f_service_list[serv_list_index],0,sizeof(EPG_SERVICE_LIST));
            if(criteria->type == LIST_SORT_TYPE_NONE)
            {
                status = PopulateFilteredStoredOtherNetworkServiceList(serv_list_index,
                            serv_list->service_filter, serv_list->filter_count, serv_list);
            }
            else
            {
                status = PopulateSortedFilteredStoredOtherNetworkServiceList(serv_list_index,
                            serv_list->service_filter, serv_list->filter_count, serv_list, criteria);
            }
        }
        if(status == ERROR)
        {
            *list_status = NUM_LIST_EXCEED_MAX_OTHER_NETWORK_STORED_LIST_CAPACITY;
        }
    }
    return status;
}

#ifdef FEATURE_SKIPPED_SERVICE
static STATUS
    PopulateFilteredSkippedEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                                _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list)
    {
        STATUS              status                  = ERROR;

        status = SKIPPEDSERVICE_GetFilteredSkippedServiceList(srv_filter, filter_count, &f_service_list[serv_list_index].list.skipped_serv_list.filter_skipped_serv_list);

        if((status == OK) && (f_service_list[serv_list_index].list.skipped_serv_list.filter_skipped_serv_list != NULL))
        {
            f_service_list[serv_list_index].list_size = f_service_list[serv_list_index].list.skipped_serv_list.filter_skipped_serv_list->list_size;
            f_service_list[serv_list_index].num_valid_service = f_service_list[serv_list_index].list.skipped_serv_list.filter_skipped_serv_list->num_valid_service;
            f_service_list[serv_list_index].is_valid = TRUE;
            f_service_list[serv_list_index].filter_count = filter_count;
            f_service_list[serv_list_index].list_id = serv_list_index;
            f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_SKIPPED;
            f_service_list[serv_list_index].list_counter = 1;
            f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
            f_service_list[serv_list_index].list_type = serv_list->list_type;
            f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
            memcpy(&(f_service_list[serv_list_index].service_filter),
                srv_filter, (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
            *serv_list = f_service_list[serv_list_index];
        }
        return status;
    }
#endif /* FEATURE_SKIPPED_SERVICE */

static STATUS
    PopulateFilteredFavouriteEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                                _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list)
    {
        STATUS              status                  = ERROR;

        status = FAVOURITES_GetFilteredFavouriteServiceList(srv_filter, filter_count, &f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list);

        if((status == OK) && (f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list != NULL))
        {
            f_service_list[serv_list_index].list_size = f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list->list_size;
            f_service_list[serv_list_index].num_valid_service = f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list->num_valid_service;
            f_service_list[serv_list_index].is_valid = TRUE;
            f_service_list[serv_list_index].filter_count = filter_count;
            f_service_list[serv_list_index].list_id = serv_list_index;
            f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_FAVOURITE;
            f_service_list[serv_list_index].list_counter = 1;
            f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
            f_service_list[serv_list_index].list_type = serv_list->list_type;
            f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
            memcpy(&(f_service_list[serv_list_index].service_filter),
                srv_filter, (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
            *serv_list = f_service_list[serv_list_index];
        }
        return status;
    }

static STATUS PopulateSortedFilteredFavouriteEPGServiceList(
    _in_ USHORT serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ USHORT filter_count, _out_ EPG_SERVICE_LIST *serv_list,
    _in_ LIST_SORT_CRITERIA   *criteria)
{
    STATUS       status               = ERROR;
    EPG_SERVICE_LIST_SORTED_DATABASE  *sorted_db = NULL;
    BOOLEAN      add_to_filtered_list = FALSE;
    SHORT        list_index           = 0;
    USHORT       filtered_list_index  = 0;
    USHORT       chan_num             = 0;
    USHORT sorted_db_index = 0;
    SERVICE_CHANNEL_NUM channel_num = 0;
    USHORT count = 0;
    USHORT start_index =0;
    USHORT end_index =0;
    UBYTE user_id = 0;

    status = GetSortedDataBase(criteria->type, &sorted_db);

    status |= FAVOURITES_GetUserIDFromFavouriteUserIDMask(srv_filter[0].fav_user_id_mask, &user_id);

    status |= FAVOURITES_GetNewFilteredFavouriteServiceList(&f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list);

    if (status == OK)
    {
         end_index = sorted_db->list_size;

#ifdef EPGENGINE_SORTING_SUPPORTED
        if (! IsSingleSortedDataBase())
        {
            EPGE_DBG(("PopulateSortedFilteredFavouriteEPGServiceList() IsSingleSortedDataBase "
                "FALSE list_index = %d end_index = %d sorted_db->fav_list_size = %d",
                list_index,end_index,sorted_db->fav_list_size));
            /*Check if Fav is seperate sorted data base then update the start index and end index*/
            start_index = SORTED_FAV_SERVICE_START_INDEX;
            end_index = SORTED_FAV_SERVICE_START_INDEX + sorted_db->fav_list_size;
        }
#endif /*EPGENGINE_SORTING_SUPPORTED*/

        list_index = (criteria->order == LIST_SORT_ORDER_DESCENDING)? (end_index - 1) : start_index;

        while ((list_index < end_index)  &&  (list_index >= start_index))
        {
            if (sorted_db->data[list_index].belongs_to == SERVICE_BELONGS_TO_FAVOURITE)
            {
                add_to_filtered_list = FAVOURITES_IsServiceNeedToAddInFilteredFavouriteList(srv_filter,
                                  filter_count, sorted_db->data[list_index].main_index, &chan_num);

                if (add_to_filtered_list == TRUE &&
                    srv_filter[0].list_type == EPG_SERVICE_LIST_TYPE_UNIQUE)
                {
                    count = 0;

                    while (count < filtered_list_index)
                    {
                        sorted_db_index = SERVICE_INDEX(f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list->mark_cache_index[count]);

                        if (sorted_db->data[sorted_db_index].belongs_to == SERVICE_BELONGS_TO_FAVOURITE)
                        {
                            FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(sorted_db->data[sorted_db_index].main_index,
                                &channel_num, NULL);

                            if (channel_num == chan_num)
                            {
                                add_to_filtered_list = FALSE;
                                break;
                            }
                        }
                        ++count;
                    }
                }

                if (TRUE == add_to_filtered_list)
                {
                    f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list->mark_cache_index[filtered_list_index] = list_index;
                    filtered_list_index++;
                }
            }
            list_index = (criteria->order == LIST_SORT_ORDER_DESCENDING)? (list_index - 1) : (list_index + 1);
        }

        f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list->num_valid_service = filtered_list_index;
        f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list->list_size = filtered_list_index;
        f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list->in_use = TRUE;
        f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list->list_type = (UBYTE)srv_filter[0].list_type;
        f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list->list_sub_type = (UBYTE)srv_filter[0].list_sub_type;
        f_service_list[serv_list_index].list.favourite_serv_list.filter_fav_list->user_id = user_id;

        f_service_list[serv_list_index].is_valid = TRUE;
        f_service_list[serv_list_index].filter_count = filter_count;
        f_service_list[serv_list_index].list_id = serv_list_index;
        f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_FAVOURITE;
        f_service_list[serv_list_index].list_counter = 1;
        f_service_list[serv_list_index].list_size = filtered_list_index;
        f_service_list[serv_list_index].num_valid_service = filtered_list_index;
        f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
        f_service_list[serv_list_index].list_type = serv_list->list_type;
        f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
        f_service_list[serv_list_index].sorted_db = sorted_db;
        memcpy(&f_service_list[serv_list_index].criteria, criteria, sizeof(LIST_SORT_CRITERIA));
        memcpy(&(f_service_list[serv_list_index].service_filter), srv_filter, (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
        *serv_list = f_service_list[serv_list_index];
    }

    return status;
}

static STATUS
    PopulateFilteredBlockEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list)
    {
        STATUS              status                  = ERROR;

        status = BLOCKED_GetFilteredBlockServiceList(srv_filter, filter_count, &f_service_list[serv_list_index].list.block_serv_list.filter_block_list);

        if((status == OK) && (f_service_list[serv_list_index].list.block_serv_list.filter_block_list != NULL))
        {
            f_service_list[serv_list_index].list_size = f_service_list[serv_list_index].list.block_serv_list.filter_block_list->list_size;
            f_service_list[serv_list_index].num_valid_service = f_service_list[serv_list_index].list.block_serv_list.filter_block_list->num_valid_service;
            f_service_list[serv_list_index].is_valid = TRUE;
            f_service_list[serv_list_index].filter_count = filter_count;
            f_service_list[serv_list_index].list_id = serv_list_index;
            f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_BLOCK;
            f_service_list[serv_list_index].list_counter = 1;
            f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
            f_service_list[serv_list_index].list_type = serv_list->list_type;
            f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
            memcpy(&(f_service_list[serv_list_index].service_filter), srv_filter, (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
            *serv_list = f_service_list[serv_list_index];
        }
        return status;
    }

static STATUS
    PopulateFilteredProfileEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list)
    {
        STATUS status = ERROR;

        status = PROFILE_GetFilteredProfileServiceList(srv_filter, filter_count, &f_service_list[serv_list_index].list.profile_serv_list.filter_profile_serv_list);

        if((status == OK) && (f_service_list[serv_list_index].list.profile_serv_list.filter_profile_serv_list != NULL))
        {
            f_service_list[serv_list_index].list_size = f_service_list[serv_list_index].list.profile_serv_list.filter_profile_serv_list->list_size;
            f_service_list[serv_list_index].num_valid_service = f_service_list[serv_list_index].list.profile_serv_list.filter_profile_serv_list->num_valid_service;
            f_service_list[serv_list_index].is_valid = TRUE;
            f_service_list[serv_list_index].filter_count = filter_count;
            f_service_list[serv_list_index].list_id = serv_list_index;
            f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES;
            f_service_list[serv_list_index].list_counter = 1;
            f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
            f_service_list[serv_list_index].list_type = serv_list->list_type;
            f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
            memcpy(&(f_service_list[serv_list_index].service_filter), srv_filter, (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
            *serv_list = f_service_list[serv_list_index];
        }
        return status;
    }

static STATUS
    PopulateFilteredCategoryEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list,
                                              _in_ LIST_SORT_CRITERIA *criteria)
    {
        STATUS  status      = ERROR;

        status = DVBSIM_GetFilteredCategoryServiceList(srv_filter, &f_service_list[serv_list_index].list.category_serv_list.filter_cat_list, criteria);

        if((status == OK) && (f_service_list[serv_list_index].list.category_serv_list.filter_cat_list!= NULL))
            {
                f_service_list[serv_list_index].list_size = f_service_list[serv_list_index].list.category_serv_list.filter_cat_list->num_services;
                f_service_list[serv_list_index].num_valid_service = f_service_list[serv_list_index].list.category_serv_list.filter_cat_list->num_services;
            f_service_list[serv_list_index].filter_count = filter_count;
            f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE;
            f_service_list[serv_list_index].is_valid = TRUE;
            f_service_list[serv_list_index].list_id = serv_list_index;
            f_service_list[serv_list_index].list_counter = 1;
            f_service_list[serv_list_index].list_type = serv_list->list_type;
            f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
            f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
            memcpy(&(f_service_list[serv_list_index].service_filter),
                srv_filter, (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
            *serv_list = f_service_list[serv_list_index];
        }
        return status;
    }

static STATUS PopulateSortedFilteredCategoryEPGServiceList(_in_ USHORT serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
    _out_ EPG_SERVICE_LIST  *serv_list, _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS    status          = ERROR;
    EPG_SERVICE_LIST_SORTED_DATABASE  *sorted_db = NULL;
    SHORT     list_index           = 0;
    USHORT    filtered_list_index  = 0;
    BOOLEAN   add_to_filtered_list = FALSE;
    USHORT actual_list_size =0;

    status = GetSortedDataBase(criteria->type, &sorted_db);

    status |= DVBSIM_GetNewFilteredCategoryServiceList(&f_service_list[serv_list_index].list.category_serv_list.filter_cat_list);
    if(sorted_db != NULL)
    {
#ifdef EPGENGINE_SORTING_SUPPORTED
        if (! IsSingleSortedDataBase())
        {
            EPGE_DBG(("IsSingleSortedDataBase FALSE sorted_db->list_size = %d sorted_db->fav_list_size = %d",
                sorted_db->list_size,sorted_db->fav_list_size));

            /*Check if Fav is seperate sorted data base and current counter reached to end of BAT+ONS sorted list*/
            actual_list_size = sorted_db->list_size - sorted_db->fav_list_size;
        }
        else
#endif /*EPGENGINE_SORTING_SUPPORTED*/
        {
            actual_list_size = sorted_db->list_size;
        }

        if (OK == status)
        {
            list_index = (criteria->order == LIST_SORT_ORDER_DESCENDING)? (actual_list_size - 1) : 0;

            while ((list_index < actual_list_size)  &&  (list_index >= 0))
            {
                if(sorted_db->data[list_index].belongs_to == SERVICE_BELONGS_TO_BROADCASTER)
                {
                    add_to_filtered_list = SERVICEQUERY_ProcessServiceBasedOnSlot( sorted_db->data[list_index].belongs_to,
                            sorted_db->data[list_index].main_index, srv_filter);

                    if (add_to_filtered_list == TRUE)
                    {
                        f_service_list[serv_list_index].list.category_serv_list.filter_cat_list->mark_cache_index[filtered_list_index] = list_index;
                        filtered_list_index++;
                    }
                }
                list_index = (criteria->order == LIST_SORT_ORDER_DESCENDING)? (list_index - 1) : (list_index + 1);
            }

            f_service_list[serv_list_index].list.category_serv_list.filter_cat_list->num_services = filtered_list_index;
            f_service_list[serv_list_index].list.category_serv_list.filter_cat_list->in_use = TRUE;
            f_service_list[serv_list_index].list.category_serv_list.filter_cat_list->service_filter = *srv_filter;

            f_service_list[serv_list_index].is_valid = TRUE;
            f_service_list[serv_list_index].filter_count = filter_count;
            f_service_list[serv_list_index].list_id = serv_list_index;
            f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE;
            f_service_list[serv_list_index].list_counter = 1;
            f_service_list[serv_list_index].list_size = filtered_list_index;
            f_service_list[serv_list_index].num_valid_service = filtered_list_index;
            f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
            f_service_list[serv_list_index].list_type = serv_list->list_type;
            f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
            f_service_list[serv_list_index].sorted_db = sorted_db;
            memcpy(&f_service_list[serv_list_index].criteria, criteria, sizeof(LIST_SORT_CRITERIA));
            memcpy(&(f_service_list[serv_list_index].service_filter), srv_filter,
                (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
            *serv_list = f_service_list[serv_list_index];
        }
    }
    return status;
}

#ifdef FEATURE_AUTO_FAVOURITES
static STATUS PopulateFilteredAutoFavouriteEPGServiceList(_in_ UBYTE serv_list_index,
        _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
        _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = ERROR;

    EPGE_DBG(("PopulateFilteredAutoFavouriteEPGServiceList: serv_list_index [%d], "
        "sort_criteria (type, order) [%d, %d]", serv_list_index, criteria->type, criteria->order));

    status = AUTOFAVOURITES_GetFilteredServiceList(srv_filter, filter_count, criteria->type,
        criteria->order, &f_service_list[serv_list_index].list.auto_favourite_serv_list.filter_auto_fav_list);

    EPGE_DBG(("PopulateFilteredAutoFavouriteEPGServiceList: "
        "AUTOFAVOURITES_GetFilteredServiceList() return status [%d]", status));

    if((status == OK) && (f_service_list[serv_list_index].list.auto_favourite_serv_list.filter_auto_fav_list != NULL))
    {
        f_service_list[serv_list_index].list_size =
            f_service_list[serv_list_index].list.auto_favourite_serv_list.filter_auto_fav_list->num_services;
        f_service_list[serv_list_index].num_valid_service = f_service_list[serv_list_index].list_size;
        f_service_list[serv_list_index].filter_count = filter_count;
        f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES;
        f_service_list[serv_list_index].is_valid = TRUE;
        f_service_list[serv_list_index].list_id = serv_list_index;
        f_service_list[serv_list_index].list_counter = 1;
        f_service_list[serv_list_index].list_type = serv_list->list_type;
        f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
        f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;

        memcpy(&(f_service_list[serv_list_index].service_filter), srv_filter,
            (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));

        *serv_list = f_service_list[serv_list_index];
    }
    return status;
}
#endif /* FEATURE_AUTO_FAVOURITES */

static STATUS
    PopulateFilteredOtherNetworkSearchEPGServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list)
    {
        STATUS  status      = ERROR;

        status = ONSIM_GetFilteredOtherNetworkSearchServiceList(&srv_filter[0], &f_service_list[serv_list_index].list.other_nw_search_list.filtered_ons_list);

        if((status == OK) && (f_service_list[serv_list_index].list.other_nw_search_list.filtered_ons_list != NULL))
        {
            f_service_list[serv_list_index].list_size = f_service_list[serv_list_index].list.other_nw_search_list.filtered_ons_list->num_services;
            f_service_list[serv_list_index].num_valid_service = f_service_list[serv_list_index].list.other_nw_search_list.filtered_ons_list->num_services;
            f_service_list[serv_list_index].is_valid = TRUE;
            f_service_list[serv_list_index].list_id = serv_list_index;
            f_service_list[serv_list_index].filter_count = filter_count;
            f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH;
            f_service_list[serv_list_index].list_type = EPG_SERVICE_LIST_TYPE_AUTO;
            f_service_list[serv_list_index].list_counter = 1;
            f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
            f_service_list[serv_list_index].list_type = serv_list->list_type;
            f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
            memcpy(&(f_service_list[serv_list_index].service_filter), srv_filter, (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
            *serv_list = f_service_list[serv_list_index];
        }
        return status;
    }


static STATUS
    PopulateFilteredStoredOtherNetworkServiceList(_in_ UBYTE serv_list_index, _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                              _in_ UBYTE filter_count, _out_ EPG_SERVICE_LIST *serv_list)
    {
        STATUS  status      = ERROR;

        status = ONSIM_GetFilteredOtherNetworkStoredServiceList(&(srv_filter[0]),
                                    &f_service_list[serv_list_index].list.other_nw_stored_list.filtered_ons_list);

        if((status == OK) && (f_service_list[serv_list_index].list.other_nw_stored_list.filtered_ons_list!= NULL))
        {
            f_service_list[serv_list_index].list_size =
            f_service_list[serv_list_index].list.other_nw_stored_list.filtered_ons_list->num_services;
            f_service_list[serv_list_index].num_valid_service =
            f_service_list[serv_list_index].list.other_nw_stored_list.filtered_ons_list->num_services;
            f_service_list[serv_list_index].is_valid = TRUE;
            f_service_list[serv_list_index].list_id = serv_list_index;
            f_service_list[serv_list_index].filter_count = filter_count;
            f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED;
            f_service_list[serv_list_index].list_counter = 1;
            f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
            f_service_list[serv_list_index].list_type = serv_list->list_type;
            f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
            memcpy(&(f_service_list[serv_list_index].service_filter),
                srv_filter, (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
            *serv_list = f_service_list[serv_list_index];
        }
        return status;
    }

static STATUS PopulateSortedFilteredStoredOtherNetworkServiceList( _in_ USHORT serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
    _out_ EPG_SERVICE_LIST  *serv_list, _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS    status                = ERROR;
    EPG_SERVICE_LIST_SORTED_DATABASE  *sorted_db = NULL;
    SHORT     list_index            = 0;
    USHORT    filtered_list_index   = 0;
    BOOLEAN   add_to_filtered_list  = FALSE;
    USHORT actual_list_size = 0;

    status = GetSortedDataBase(criteria->type, &sorted_db);
    status |= ONSIM_GetNewFilteredOtherNetworkServiceList(&f_service_list[serv_list_index].list.other_nw_stored_list.filtered_ons_list);

    if(sorted_db != NULL)
    {
#ifdef EPGENGINE_SORTING_SUPPORTED
        if (! IsSingleSortedDataBase())
        {
            EPGE_DBG(("PopulateSortedFilteredStoredOtherNetworkServiceList()"
                "sorted_db->list_size = %d sorted_db->fav_list_size = %d",
                sorted_db->list_size,sorted_db->fav_list_size));
            /*Check if Fav is seperate sorted data base than this iteration should be
              over only BAT+ONS services*/
            actual_list_size = sorted_db->list_size - sorted_db->fav_list_size;
        }
        else
#endif /*EPGENGINE_SORTING_SUPPORTED*/
        {
            actual_list_size = sorted_db->list_size;
        }

        if (status == OK)
        {
            list_index = (criteria->order == LIST_SORT_ORDER_DESCENDING)? (actual_list_size - 1) : 0;

            while ((list_index < actual_list_size)  &&  (list_index >= 0))
            {
                if (sorted_db->data[list_index].belongs_to == SERVICE_BELONGS_TO_FTA)
                {
                    if (ONSIM_IsServiceAvailable(sorted_db->data[list_index].main_index) == TRUE)
                    {
                        add_to_filtered_list = SERVICEQUERY_ProcessServiceBasedOnSlot(sorted_db->data[list_index].belongs_to,
                            sorted_db->data[list_index].main_index, srv_filter);

                        if (add_to_filtered_list == TRUE)
                        {
                            f_service_list[serv_list_index].list.other_nw_stored_list.filtered_ons_list->mark_cache_index[filtered_list_index] = list_index;
                            filtered_list_index++;
                        }
                    }
                }
                list_index = (criteria->order == LIST_SORT_ORDER_DESCENDING)? (list_index - 1) : (list_index + 1);
            }

            f_service_list[serv_list_index].list.other_nw_stored_list.filtered_ons_list->num_services = filtered_list_index;
            f_service_list[serv_list_index].list.other_nw_stored_list.filtered_ons_list->in_use = TRUE;

            f_service_list[serv_list_index].is_valid = TRUE;
            f_service_list[serv_list_index].filter_count = filter_count;
            f_service_list[serv_list_index].list_id = serv_list_index;
            f_service_list[serv_list_index].list_size = filtered_list_index;
            f_service_list[serv_list_index].num_valid_service = filtered_list_index;
            f_service_list[serv_list_index].list_category = EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED;
            f_service_list[serv_list_index].list_counter = 1;
            f_service_list[serv_list_index].list_access_mode = serv_list->list_access_mode;
            f_service_list[serv_list_index].list_type = serv_list->list_type;
            f_service_list[serv_list_index].list_sub_type = serv_list->list_sub_type;
            f_service_list[serv_list_index].sorted_db = sorted_db;
            memcpy(&f_service_list[serv_list_index].criteria, criteria, sizeof(LIST_SORT_CRITERIA));
            memcpy(&(f_service_list[serv_list_index].service_filter), srv_filter,
                (EPGE_MAX_FILTER_COUNT * sizeof(EPG_SERVICE_LIST_FILTER)));
            *serv_list = f_service_list[serv_list_index];
        }
    }
    return status;
}

/*Function to get the index of existing ServiceList from ServiceList array*/
static BOOLEAN
    CheckIfServiceListAlreadyExist(_in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count, _in_ UBYTE list_cat,
                                        _out_ UBYTE *serv_list_index, _in_ LIST_SORT_CRITERIA   *criteria)
    {
        UBYTE   list_index      = 0;
        UBYTE   filt_index      = 0;
        BOOLEAN serv_list_found = FALSE;


        for(list_index =0; (list_index < EPGE_MAX_EPG_SERVICE_LIST) && (!serv_list_found); list_index++)
        {
            if(f_service_list[list_index].is_valid && f_service_list[list_index].list_category == list_cat &&
              (f_service_list[list_index].criteria.type == criteria->type) &&
              (f_service_list[list_index].criteria.order == criteria->order))
            {
                if(f_service_list[list_index].filter_count == filter_count)
                {
                    for(filt_index = 0; filt_index < filter_count; filt_index++)
                    {
                        if(f_service_list[list_index].service_filter[filt_index].filter_mask == srv_filter[filt_index].filter_mask)
                        {
                            if((f_service_list[list_index].service_filter[filt_index].serv_type_mask == srv_filter[filt_index].serv_type_mask) &&
                                (f_service_list[list_index].service_filter[filt_index].net_type == srv_filter[filt_index].net_type) &&
                                (f_service_list[list_index].service_filter[filt_index].fav_user_id_mask == srv_filter[filt_index].fav_user_id_mask) &&
                                (f_service_list[list_index].service_filter[filt_index].start_chan_num  == srv_filter[filt_index].start_chan_num) &&
                                (f_service_list[list_index].service_filter[filt_index].end_chan_num  == srv_filter[filt_index].end_chan_num) &&
                                (DVBSIM_IsEqualServiceGenreList(&(f_service_list[list_index].service_filter[filt_index].service_genre_info), &(srv_filter[filt_index].service_genre_info))) &&
                                (f_service_list[list_index].service_filter[filt_index].other_nw_source_mask == srv_filter[filt_index].other_nw_source_mask) &&
                                (f_service_list[list_index].service_filter[filt_index].num_required_serv== srv_filter[filt_index].num_required_serv) &&
                                (f_service_list[list_index].service_filter[filt_index].list_type == srv_filter[filt_index].list_type) &&
                                (f_service_list[list_index].service_filter[filt_index].list_sub_type == srv_filter[filt_index].list_sub_type) &&
                                (f_service_list[list_index].service_filter[filt_index].list_sort_type ==  srv_filter[filt_index].list_sort_type) &&
                                (f_service_list[list_index].service_filter[filt_index].epg_info_bits ==  srv_filter[filt_index].epg_info_bits) &&
                                (f_service_list[list_index].service_filter[filt_index].eit_info ==  srv_filter[filt_index].eit_info)&&
                                (TRUE == IsNetworkIdMatching (&(f_service_list[list_index].service_filter[filt_index].nw_id_info), &(srv_filter[filt_index].nw_id_info)))&&
                                (f_service_list[list_index].service_filter[filt_index].string_search_criteria ==  srv_filter[filt_index].string_search_criteria)&&
                                (f_service_list[list_index].service_filter[filt_index].access_criteria_type ==  srv_filter[filt_index].access_criteria_type)&&
                                (f_service_list[list_index].service_filter[filt_index].user_list_source ==  srv_filter[filt_index].user_list_source)&&
                                (f_service_list[list_index].service_filter[filt_index].ca_type_mask==  srv_filter[filt_index].ca_type_mask)&&
                                (f_service_list[list_index].service_filter[filt_index].delivery_type_mask ==  srv_filter[filt_index].delivery_type_mask) &&
                                (!memcmp(f_service_list[list_index].service_filter[filt_index].search_string ,srv_filter[filt_index].search_string,sizeof(srv_filter[filt_index].search_string))))
                            {
                                *serv_list_index    = list_index;
                                serv_list_found     = TRUE;
                            }
                        }
                        else
                        {
                            *serv_list_index    = INVALID_SERVICE_LIST_INDEX;
                            serv_list_found     = FALSE;
                            break;
                        }
                    }
                }
            }
        }
        EPGE_DBG(("CheckIfServiceListAlreadyExist: is_serv_list_found[%d]  serv_list_index = %d",
            serv_list_found, *serv_list_index));

        return serv_list_found;
    }

static BOOLEAN
    IsNetworkIdMatching(_in_ NETWORK_ID_FILTER_INFO *nw_info1, _in_ NETWORK_ID_FILTER_INFO *nw_info2)
    {
        UBYTE loop1_indx = 0;
        UBYTE loop2_indx = 0;
        UBYTE total_entries = 0;
        UBYTE match_count = 0;
        BOOLEAN is_matching = FALSE;

        if ((NULL != nw_info1) && (NULL != nw_info2))
        {
            /* first check if both filters has same number of n/w ids and same include option*/
            if ((nw_info1->nw_id_list_size == nw_info2->nw_id_list_size) &&
                (nw_info1->include_flag == nw_info2->include_flag))
            {
                /* update total entries to the number of elements in either of the n/w id list */
                total_entries = nw_info1->nw_id_list_size;
                /* network ids maybe in different order in both the lists. each element of one list should be comapred
                 with each element of other list for a match */
                for (loop1_indx = 0; loop1_indx < total_entries; loop1_indx++)
                {
                    for (loop2_indx = 0; loop2_indx < total_entries; loop2_indx++)
                    {
                        if (nw_info2->nw_id_list[loop2_indx] == nw_info1->nw_id_list[loop1_indx])
                        {
                            match_count++;
                            break;
                        }
                    }
                }
            }
        }
        /* if number of match count is same as number of elements in the list then return true */
        if(match_count == total_entries)
            is_matching = TRUE;

        return is_matching;
    }

/*Function to get the index of new ServiceList from ServiceList array*/
static STATUS
    GetNewServiceListindex(_out_ UBYTE *serv_list_index)
    {
        UBYTE   list_index      = 0;
        STATUS  status          = ERROR;
        BOOLEAN serv_list_found = FALSE;

        for(list_index =0; list_index < EPGE_MAX_EPG_SERVICE_LIST && !serv_list_found; list_index++)
        {
            if(!f_service_list[list_index].is_valid)
            {
                *serv_list_index    = list_index;
                serv_list_found     = TRUE;
                status = OK;
            }
        }
        return status;
    }
static BOOLEAN FindServiceInSortedGeneralEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
{
    BOOLEAN   found            = FALSE;
    USHORT    service_count    = 0;
    LIST_SET  *list            = NULL;
    USHORT    sort_index       = 0;
    USHORT    max_broadcaster_services = 0;
    USHORT    max_ons_services = 0;
    USHORT    max_fav_services = 0;

    list = &f_service_list[list_id].list;

    max_broadcaster_services = list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_BROADCASTER_INDEX].num_service;
    max_ons_services = list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_ONS_INDEX].num_service;
    max_fav_services = list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_FAV_INDEX].num_service;

    EPGE_DBG(("FindServiceInSortedGeneralEPGServiceList   Locator cache_type  = %ld  Sorted num_service=%d   = %d",locator.extra_info.cache_info.cache_type,
                    list->general_serv_list.sub_list[0].num_service, f_service_list[list_id].list_size));

    for(service_count = 0; service_count < f_service_list[list_id].list_size ; service_count++)
    {
        if (service_count < max_broadcaster_services)
        {
            sort_index = SERVICE_INDEX(list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_BROADCASTER_INDEX].filt_list.filtered_broadcaster_list->mark_cache_index[service_count]);
        }
        else if (service_count < (max_broadcaster_services + max_ons_services ))
        {
            sort_index = SERVICE_INDEX(list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_ONS_INDEX].filt_list.filtered_ons_list->mark_cache_index[service_count - max_broadcaster_services]);
        }
        else if (service_count < (max_broadcaster_services + max_ons_services  + max_fav_services))
        {
            sort_index = SERVICE_INDEX(list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_FAV_INDEX].filt_list.filtered_fav_list->mark_cache_index[service_count - max_broadcaster_services - max_ons_services]);
        }

        if((locator.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_SI) &&
            (f_service_list[list_id].sorted_db->data[sort_index].belongs_to == SERVICE_BELONGS_TO_BROADCASTER))
        {
            found = FindServiceInBroadcasterList(locator, f_service_list[list_id].sorted_db->data[sort_index].main_index);
        }
        else if((locator.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_STORED) &&
                (f_service_list[list_id].sorted_db->data[sort_index].belongs_to == SERVICE_BELONGS_TO_FTA))
        {
            found = FindServiceInOtherNetwork(locator, EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED,
                                              f_service_list[list_id].sorted_db->data[sort_index].main_index);
        }

        if(TRUE == found)
        {
            *service_index = service_count;
            break;
        }
    }

    EPGE_DBG(("FindServiceInSortedGeneralEPGServiceList  found=%d    service_index =%d ",found, *service_index));
    return found;
}


static BOOLEAN FindServiceInGeneralEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id ,
    _out_ USHORT *service_index)
{
    BOOLEAN   found = FALSE;

    if(f_service_list[list_id].criteria.type == LIST_SORT_TYPE_NONE)
    {
        found = FindServiceInUnSortedGeneralEPGServiceList(locator, list_id, service_index);
        EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInUnSortedGeneralEPGServiceList:found = %d,service_index =%d",
                    found,*service_index));
    }
    else
    {
        found = FindServiceInSortedGeneralEPGServiceList(locator, list_id, service_index);
        EPGE_DBG(("ENGAPIServiceQueryFindService::FindServiceInSortedGeneralEPGServiceList:found = %d,service_index =%d",
                    found,*service_index));
    }

    return found;
}

static BOOLEAN
    FindServiceInUnSortedGeneralEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
    {
        BOOLEAN     found               = FALSE;
        USHORT      serv_index          = 0;
        USHORT      service_count       = 0;
        LIST_SET    *list               = NULL;
        UBYTE sub_list_index = 0;

        list = &f_service_list[list_id].list;

        if(locator.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_SI)
        {
            if ( OK == GetGeneralSubListIndex(&list->general_serv_list ,GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER,
                &sub_list_index))
            {
                if(list->general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list != NULL)
                {
                    for(service_count = 0; service_count < list->general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list->num_services; service_count++)
                    {
                        serv_index  = SERVICE_INDEX(list->general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list->mark_cache_index[service_count]);
                        found = FindServiceInBroadcasterList(locator,serv_index);

                        if(found == TRUE)
                        {
                            serv_index = 0;
                            for (sub_list_index = 0; sub_list_index < MAX_NUM_GENERAL_SUB_LIST; ++sub_list_index)
                            {
                                if (list->general_serv_list.sub_list[sub_list_index].type == GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER)
                                {
                                    *service_index = (serv_index + service_count);
                                    EPGE_DBG(("FindServiceInUnSortedGeneralEPGServiceList: <LOCATOR_CACHE_TYPE_DVB_SI> loc[%d:%d:%d] list_id[%d] index[%d]",
                                        locator.loc.srv_ref.service_id,
                                        locator.loc.srv_ref.transport_stream_id,
                                        locator.loc.srv_ref.original_network_id,
                                        list_id, *service_index));
                                    break;
                                }
                                serv_index += list->general_serv_list.sub_list[sub_list_index].num_service;
                            }
                            break;
                        }
                    }
                }
            }
        }
        else
        {
            if ( OK == GetGeneralSubListIndex(&list->general_serv_list,GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED
                ,&sub_list_index))
            {
                if(list->general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list != NULL)
                {
                    for(service_count = 0; service_count < list->general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list->num_services; service_count++)
                    {
                        serv_index  = SERVICE_INDEX(list->general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list->mark_cache_index[service_count]);
                        found = FindServiceInOtherNetwork(locator, EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED, serv_index);

                        if(found == TRUE)
                        {
                            serv_index = 0;
                            for (sub_list_index = 0; sub_list_index < MAX_NUM_GENERAL_SUB_LIST; ++sub_list_index)
                            {
                                if (list->general_serv_list.sub_list[sub_list_index].type == GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED)
                                {
                                    *service_index = (serv_index + service_count);
                                    EPGE_DBG(("FindServiceInUnSortedGeneralEPGServiceList: <LOCATOR_CACHE_TYPE_DVB_FTA_STORED> loc[%d:%d:%d] list_id[%d] index[%d]",
                                        locator.loc.srv_ref.service_id,
                                        locator.loc.srv_ref.transport_stream_id,
                                        locator.loc.srv_ref.original_network_id,
                                        list_id, *service_index));
                                    break;
                                }
                                serv_index += list->general_serv_list.sub_list[sub_list_index].num_service;
                            }
                            break;
                        }
                    }
                }
            }
        }

        return found;
    }

#ifdef FEATURE_SKIPPED_SERVICE
static BOOLEAN
    FindServiceInSkippedServiceEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
    {
        BOOLEAN             found           = FALSE;
        USHORT              service_count   = 0;
        STATUS              status          = ERROR;
        SERVICE_CHANNEL_NUM pseudo_ch       = ILLEGAL_CHANNEL_NUMBER;
        SERVICE_CHANNEL_NUM channel_num     = ILLEGAL_CHANNEL_NUMBER;
        LIST_SET            *list           = NULL;
        USHORT              sort_index      = 0;

        list = &f_service_list[list_id].list;

        if (list->skipped_serv_list.filter_skipped_serv_list!= NULL)
        {
            status = SERVICEQUERY_GetPseudoChannelNumberFromServLocator(&locator, &pseudo_ch);

            if (status == OK)
            {
                for (service_count = 0; service_count < list->skipped_serv_list.filter_skipped_serv_list->list_size; service_count++)
                {
                    sort_index = SERVICE_INDEX(list->skipped_serv_list.filter_skipped_serv_list->cache_index[service_count]);
                    if (f_service_list[list_id].criteria.type != LIST_SORT_TYPE_NONE)
                    {
                        sort_index = f_service_list[list_id].sorted_db->data[sort_index].main_index;
                    }
                    SKIPPEDSERVICE_GetChannelNumberFromServiceIndex(sort_index, &channel_num, NULL);
                    if (pseudo_ch == channel_num)
                    {
                        *service_index  = service_count;
                        found           = TRUE;
                        break;
                    }
                }
            }
        }
        return found;
    }
#endif /* FEATURE_SKIPPED_SERVICE */

static BOOLEAN
    FindServiceInFavouriteEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
    {
        BOOLEAN             found           = FALSE;
        USHORT              service_count   = 0;
        STATUS              status          = ERROR;
        SERVICE_CHANNEL_NUM pseudo_ch       = ILLEGAL_CHANNEL_NUMBER;
        SERVICE_CHANNEL_NUM channel_num     = ILLEGAL_CHANNEL_NUMBER;
        LIST_SET            *list           = NULL;
        USHORT              sort_index      = 0;

        list = &f_service_list[list_id].list;

        if (list->favourite_serv_list.filter_fav_list!= NULL)
        {
            status = SERVICEQUERY_GetPseudoChannelNumberFromServLocator(&locator, &pseudo_ch);
            if (status == OK)
            {
                for (service_count = 0; service_count < list->favourite_serv_list.filter_fav_list->list_size; service_count++)
                {
                    sort_index = SERVICE_INDEX(list->favourite_serv_list.filter_fav_list->mark_cache_index[service_count]);
                    if (f_service_list[list_id].criteria.type != LIST_SORT_TYPE_NONE)
                    {
                        sort_index      = f_service_list[list_id].sorted_db->data[sort_index].main_index;
                    }
                    FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(sort_index, &channel_num, NULL);
                    if (pseudo_ch == channel_num)
                    {
                        *service_index  = service_count;
                        found           = TRUE;
                        break;
                    }
                }
            }
        }
        return found;
    }

static BOOLEAN FindServiceInSortedGeneralFavouriteEPGServiceList(
    _in_ SERVICE_CHANNEL_NUM pseudo_ch ,_in_ UBYTE list_id ,
    _out_ USHORT *service_index)
{
    USHORT     service_count = 0;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;
    BOOLEAN  found = FALSE;
    USHORT   sort_index = 0;
    USHORT  max_broadcaster_services = 0;
    USHORT  max_ons_services = 0;
    USHORT  max_fav_services = 0;
    LIST_SET *list           = NULL;

    list = &f_service_list[list_id].list;
    max_broadcaster_services = list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_BROADCASTER_INDEX].num_service;
    max_ons_services = list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_ONS_INDEX].num_service;
    max_fav_services = list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_FAV_INDEX].num_service;

    for (service_count = 0; service_count < f_service_list[list_id].list_size; ++service_count)
    {
        if (service_count < max_broadcaster_services)
        {
            sort_index = SERVICE_INDEX(list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_BROADCASTER_INDEX].filt_list.filtered_broadcaster_list->mark_cache_index[service_count]);
        }
        else if (service_count < (max_broadcaster_services + max_ons_services))
        {
            sort_index = SERVICE_INDEX(list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_ONS_INDEX].filt_list.filtered_ons_list->mark_cache_index[service_count - max_broadcaster_services]);
        }
        else if (service_count < (max_broadcaster_services + max_ons_services + max_fav_services))
        {
            sort_index = SERVICE_INDEX(list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_FAV_INDEX].filt_list.filtered_fav_list->mark_cache_index[service_count - max_broadcaster_services - max_ons_services]);
        }

        if (f_service_list[list_id].sorted_db->data[sort_index].belongs_to ==
                        SERVICE_BELONGS_TO_FAVOURITE)
        {
            FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(f_service_list[list_id].sorted_db->data[sort_index].main_index,
                    &channel_num, NULL);
            if (pseudo_ch == channel_num)
            {
                *service_index = service_count;
                found = TRUE;
                break;
            }
        }
    }

    EPGE_DBG(("FindServiceInSortedGeneralFavouriteEPGServiceList :: service_index = %d  found = %d",
            *service_index, found));
    return found;
}

static BOOLEAN
    FindServiceInSortedGeneralEPGServiceListFromChannelNumber(
        _in_ SERVICE_CHANNEL_NUM pseudo_ch ,_in_ UBYTE list_id , _out_ USHORT *service_index)
{
    USHORT     service_count = 0;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;
    BOOLEAN  found = FALSE;
    USHORT   sort_index = 0;
    USHORT  max_broadcaster_services = 0;
    USHORT  max_ons_services = 0;
    USHORT  max_fav_services = 0;
    LIST_SET *list           = NULL;
    LOCATOR locator = {0};

    list = &f_service_list[list_id].list;
    max_broadcaster_services = list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_BROADCASTER_INDEX].num_service;
    max_ons_services = list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_ONS_INDEX].num_service;
    max_fav_services = list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_FAV_INDEX].num_service;

    for (service_count = 0; service_count < f_service_list[list_id].list_size; ++service_count)
    {
        if (service_count < max_broadcaster_services)
        {
            sort_index = SERVICE_INDEX(list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_BROADCASTER_INDEX].filt_list.filtered_broadcaster_list->mark_cache_index[service_count]);
        }
        else if (service_count < (max_broadcaster_services + max_ons_services))
        {
            sort_index = SERVICE_INDEX(list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_ONS_INDEX].filt_list.filtered_ons_list->mark_cache_index[service_count - max_broadcaster_services]);
        }
        else if (service_count < (max_broadcaster_services + max_ons_services + max_fav_services))
        {
            sort_index = SERVICE_INDEX(list->general_serv_list.sub_list[GENERAL_EPG_SUB_LIST_FAV_INDEX].filt_list.filtered_fav_list->mark_cache_index[service_count - max_broadcaster_services - max_ons_services]);
        }

        if (f_service_list[list_id].sorted_db->data[sort_index].belongs_to ==
                        SERVICE_BELONGS_TO_FAVOURITE)
        {
            FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(f_service_list[list_id].sorted_db->data[sort_index].main_index,
                    &channel_num, NULL);
            if (pseudo_ch == channel_num)
            {
                *service_index = service_count;
                found = TRUE;
                break;
            }
        }
        else if (f_service_list[list_id].sorted_db->data[sort_index].belongs_to ==
                        SERVICE_BELONGS_TO_FTA)
        {
            if (OK == ONSIM_GetServiceLocatorAtIndex(f_service_list[list_id].sorted_db->data[sort_index].main_index, &locator, EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED))
            {
                if ((OK == SERVICEQUERY_GetPseudoChannelNumberFromServLocator(&locator, &channel_num)) && (channel_num == pseudo_ch))
                {
                    *service_index = service_count;
                    found = TRUE;
                    break;
                }
            }
        }
    }

    EPGE_DBG(("FindServiceInSortedGeneralEPGServiceListFromChannelNumber :: service_index = %d  found = %d",
            *service_index, found));
    return found;
}


static BOOLEAN FindServiceInGeneralFavouriteEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
{
    BOOLEAN found = FALSE;
    USHORT service_count = 0;
    STATUS status = ERROR;
    SERVICE_CHANNEL_NUM pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;
    UBYTE sub_list_index = 0;
    FILTERED_FAVOURITE_LIST *gen_fav_list = NULL;

    *service_index = 0;
    for (sub_list_index = 0; sub_list_index < MAX_NUM_GENERAL_SUB_LIST; ++sub_list_index)
    {
        if (f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].type == GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV)
        {
            break;
        }
        *service_index += f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].num_service;
    }

    EPGE_DBG(("FindServiceInGeneralFavouriteEPGServiceList: sub_list_index[%d]",
        sub_list_index));

    if (sub_list_index < MAX_NUM_GENERAL_SUB_LIST)
    {
        gen_fav_list = f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_fav_list;

        if(gen_fav_list!= NULL)
        {
            EPGE_DBG(("FindServiceInGeneralFavouriteEPGServiceList: num_fav[%d] list_size[%d]",
                gen_fav_list->num_valid_service, gen_fav_list->list_size));
            status = SERVICEQUERY_GetPseudoChannelNumberFromServLocator(&locator, &pseudo_ch);
            EPGE_DBG(("FindServiceInGeneralFavouriteEPGServiceList loc[%d:%d:%d] pseudo_ch[%d] statu[%d]",
                locator.loc.srv_ref.service_id, locator.loc.srv_ref.transport_stream_id, locator.loc.srv_ref.original_network_id,
                pseudo_ch, status));

            if(status == OK)
            {
                for(service_count = 0; service_count < gen_fav_list->list_size; ++service_count)
                {
                    FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(
                        SERVICE_INDEX(gen_fav_list->mark_cache_index[service_count]),
                        &channel_num, NULL);
                    if(pseudo_ch == channel_num)
                    {
                        *service_index  += service_count;
                        found           = TRUE;
                        break;
                    }
                }
            }
        }
    }
    else
    {
        *service_index = 0;
        EPGE_ERROR_DBG(("FindServiceInGeneralFavouriteEPGServiceList: fav_sub_list not found"));
    }

    EPGE_DBG(("FindServiceInGeneralFavouriteEPGServiceList: found[%d] index[%d]",
        found, *service_index));

    return found;
}

static BOOLEAN
    FindServiceInBlockEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
    {
        BOOLEAN             found           = FALSE;
        USHORT              service_count   = 0;
        STATUS              status          = ERROR;
        SERVICE_CHANNEL_NUM pseudo_ch       = ILLEGAL_CHANNEL_NUMBER;
        SERVICE_CHANNEL_NUM channel_num     = ILLEGAL_CHANNEL_NUMBER;
        LIST_SET            *list           = NULL;

        list = &f_service_list[list_id].list;
        if(list->block_serv_list.filter_block_list!= NULL)
        {
            status = SERVICEQUERY_GetPseudoChannelNumberFromServLocator(&locator, &pseudo_ch);
            if(status == OK)
            {
                for(service_count = 0; service_count < list->block_serv_list.filter_block_list->list_size; service_count++)
                {
                    BLOCKED_GetChannelNumberFromServiceIndex(service_count , &channel_num, list->block_serv_list.filter_block_list);
                    if(pseudo_ch == channel_num)
                    {
                        *service_index  = service_count;
                        found           = TRUE;
                        break;
                    }
                }
            }
        }
        return found;
    }

static BOOLEAN FindServiceInAutoFavEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
{
    BOOLEAN             found           = FALSE;
    USHORT              service_count   = 0;
    STATUS              status          = ERROR;
    SERVICE_CHANNEL_NUM pseudo_ch       = ILLEGAL_CHANNEL_NUMBER;
    LIST_SET            *list           = NULL;

    list = &f_service_list[list_id].list;
    if (list->auto_favourite_serv_list.filter_auto_fav_list != NULL)
    {
        status = SERVICEQUERY_GetPseudoChannelNumberFromServLocator(&locator, &pseudo_ch);
        if (status == OK)
        {
            for (service_count = 0; service_count < list->auto_favourite_serv_list.filter_auto_fav_list->num_services;
                 service_count++)
            {
                if (pseudo_ch ==
                    f_service_list[list_id].list.auto_favourite_serv_list.filter_auto_fav_list->channel_num[service_count])
                {
                    *service_index  = service_count;
                    found           = TRUE;
                    break;
                }
            }
        }
    }
    return found;
}

static BOOLEAN
    FindServiceInProfileEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
    {
        BOOLEAN             found           = FALSE;
        USHORT              service_count   = 0;
        STATUS              status          = ERROR;
        SERVICE_CHANNEL_NUM pseudo_ch       = ILLEGAL_CHANNEL_NUMBER;
        SERVICE_CHANNEL_NUM channel_num     = ILLEGAL_CHANNEL_NUMBER;
        LIST_SET            *list           = NULL;

        list = &f_service_list[list_id].list;
        if(list->profile_serv_list.filter_profile_serv_list!= NULL)
        {
            status = SERVICEQUERY_GetPseudoChannelNumberFromServLocator(&locator, &pseudo_ch);
            if(status == OK)
            {
                for(service_count = 0; service_count < list->profile_serv_list.filter_profile_serv_list->list_size; service_count++)
                {
                    PROFILE_GetChannelNumberFromServiceIndex(service_count , &channel_num, list->profile_serv_list.filter_profile_serv_list);
                    if(pseudo_ch == channel_num)
                    {
                        *service_index  = service_count;
                        found           = TRUE;
                        break;
                    }
                }
            }
        }
        return found;
    }

static BOOLEAN
    FindServiceInCategoryEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
    {
        BOOLEAN     found                   = FALSE;
        USHORT      serv_index              = 0;
        USHORT      service_count           = 0;
        LIST_SET    *list                   = NULL;

        list = &f_service_list[list_id].list;
        if (list->category_serv_list.filter_cat_list != NULL)
        {
            if (locator.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_SI)
            {
                for (service_count = 0; service_count < f_service_list[list_id].list_size; service_count++)
                {
                    serv_index  = SERVICE_INDEX(list->category_serv_list.filter_cat_list->mark_cache_index[service_count]);
                    if (f_service_list[list_id].criteria.type != LIST_SORT_TYPE_NONE)
                    {
                        serv_index = f_service_list[list_id].sorted_db->data[serv_index].main_index;
                    }

                    found = FindServiceInBroadcasterList(locator, serv_index);
                    if(found == TRUE)
                    {
                        *service_index = service_count;
                        break;
                    }
                }
            }
        }
        return found;
    }

static BOOLEAN
    FindServiceInOtherNetworkSearchEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
    {
        BOOLEAN     found                   = FALSE;
        USHORT      serv_index              = 0;
        USHORT      service_count           = 0;
        LIST_SET    *list                   = NULL;

        list = &f_service_list[list_id].list;
        if(list->other_nw_search_list.filtered_ons_list != NULL)
        {
            for(service_count = 0; service_count < list->other_nw_search_list.filtered_ons_list->num_services; service_count++)
            {
                serv_index  = SERVICE_INDEX(list->other_nw_search_list.filtered_ons_list->mark_cache_index[service_count]);

                found = FindServiceInOtherNetwork(locator, EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH, serv_index);
                if(found == TRUE)
                {
                    *service_index = service_count;
                    break;
                }
            }
        }
        return found;
    }

static BOOLEAN
    FindServiceInOtherNetworkStoredEPGServiceList(_in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index)
    {
        BOOLEAN found = FALSE;
        USHORT serv_index = 0;
        USHORT service_count = 0;
        LIST_SET *list = NULL;

        list = &f_service_list[list_id].list;
        if (list->other_nw_stored_list.filtered_ons_list != NULL)
        {
            for (service_count = 0; service_count < list->other_nw_stored_list.filtered_ons_list->num_services; service_count++)
            {
                serv_index  = SERVICE_INDEX(list->other_nw_stored_list.filtered_ons_list->mark_cache_index[service_count]);
                if (f_service_list[list_id].criteria.type != LIST_SORT_TYPE_NONE)
                {
                    serv_index      = f_service_list[list_id].sorted_db->data[serv_index].main_index;
                }

                found = FindServiceInOtherNetwork(locator, EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED, serv_index);
                if( found == TRUE)
                {
                    *service_index = service_count;
                    break;
                }
            }
        }
        return found;
    }

static BOOLEAN
    FindServiceInBroadcasterList(_in_ LOCATOR locator, _in_ USHORT serv_index)
    {
        STATUS  status                  = ERROR;
        BOOLEAN found                   = FALSE;
        LOCATOR service_loc             = {0};

        status = DVBSIM_GetServiceLocatorAtIndex(serv_index, &service_loc);

        if(status == OK)
        {
            found = APPBASE_CompareDVBServiceRef(&locator.loc.srv_ref, &service_loc.loc.srv_ref);
        }
        return found;
    }

static BOOLEAN
    FindServiceInOtherNetwork(_in_ LOCATOR locator, _in_ EPG_SERVICE_LIST_CATEGORY list_cat, _in_ USHORT serv_index)
    {
        STATUS  status                  = ERROR;
        BOOLEAN found                   = FALSE;
        LOCATOR service_loc             = {0};

        status = ONSIM_GetServiceLocatorAtIndex(serv_index, &service_loc, (ULONG) list_cat);

        if(status == OK)
        {
            found = APPBASE_CompareDVBServiceRef(&locator.loc.srv_ref,&service_loc.loc.srv_ref);
        }
        return found;
    }

static STATUS GetActualIndexFromFilteredListIndex(_in_ UBYTE list_id, _in_ USHORT service_index, _out_ USHORT *serv_index,
    _out_ SERVICE_BELONGS_TO *belong_to, _in_ EPG_SERVICE_LIST_CATEGORY list_cat, _out_ USHORT *fav_nv_slot, _out_ USHORT *ch_num)
{
    STATUS              status                  = ERROR;
    BOOLEAN             ch_found                = FALSE;
    SERVICE_CHANNEL_NUM channel_num             = ILLEGAL_CHANNEL_NUMBER;

    switch (list_cat)
    {
    case  EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
        {
          service_index = SERVICE_INDEX(f_service_list[list_id].list.favourite_serv_list.filter_fav_list->mark_cache_index[service_index]);
          /*If sort type is set, then retreive the actual service index from sort list*/
          if (f_service_list[list_id].criteria.type != LIST_SORT_TYPE_NONE)
          {
              service_index = f_service_list[list_id].sorted_db->data[service_index].main_index;
          }
          status = FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(service_index, &channel_num, NULL);
          if ((status == OK) && (channel_num != ILLEGAL_CHANNEL_NUMBER))
          {
          *fav_nv_slot = service_index;
        }
          else
          {
            status = ERROR;
          }
        }
        break;

    case EPG_SERVICE_LIST_CATEGORY_BLOCK:
        {
          status = BLOCKED_GetChannelNumberFromServiceIndex(service_index ,&channel_num,
                        f_service_list[list_id].list.block_serv_list.filter_block_list);
        }
        break;

    case EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES:
        {
            channel_num = f_service_list[list_id].list.auto_favourite_serv_list.filter_auto_fav_list->channel_num[service_index];
            EPGE_DBG(("GetActualIndexFromFilteredListIndex: EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES - channel_num [%d]", channel_num));
            status = OK;
        }
        break;

    case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
        {
          status = PROFILE_GetChannelNumberFromServiceIndex(service_index ,&channel_num,
                        f_service_list[list_id].list.profile_serv_list.filter_profile_serv_list);
        }
        break;

#ifdef FEATURE_SKIPPED_SERVICE
    case EPG_SERVICE_LIST_CATEGORY_SKIPPED:
        {
          status = SKIPPEDSERVICE_GetChannelNumberFromServiceIndex(service_index ,&channel_num,
                        &(f_service_list[list_id].list.skipped_serv_list.filter_skipped_serv_list->user_id));
        }
        break;
#endif /* FEATURE_SKIPPED_SERVICE */

    default:
        break;
    }

    if (status == OK)
    {
        if (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)channel_num))
        {
            *serv_index = ONSIM_GetSlotIndexFromChannelNumber(channel_num, FALSE);
            *belong_to  = SERVICE_BELONGS_TO_FTA;
        }
        else
        {
            DVBSIM_CheckIfPseudoChIsInTable(channel_num, &ch_found, serv_index, FALSE);
            *belong_to  = SERVICE_BELONGS_TO_BROADCASTER;
            if ((CLIENT_IsBATServicesSubsetOfOtherNetwork() == TRUE) && (ch_found == FALSE))
            {
                *serv_index = ONSIM_GetSlotIndexFromChannelNumber(channel_num, FALSE);
                *belong_to  = SERVICE_BELONGS_TO_FTA;
            }
            else if ((channel_num != ILLEGAL_CHANNEL_NUMBER) && (ch_found == FALSE))
            {
                *belong_to = SERVICE_BELONGS_TO_NONE;
            }
        }
    }
    *ch_num = channel_num;
    return status;
}

static void GetActualIndexFromCategoryListIndex(_in_ UBYTE list_id, _in_ USHORT service_index, _out_ USHORT *serv_index,
    _out_ SERVICE_BELONGS_TO *belong_to)
{
    /*If sort type is set, then retreive the actual main index from sort database*/
    if(f_service_list[list_id].criteria.type != LIST_SORT_TYPE_NONE)
    {
        service_index = SERVICE_INDEX(f_service_list[list_id].list.category_serv_list.filter_cat_list->mark_cache_index[service_index]);
        *serv_index = f_service_list[list_id].sorted_db->data[service_index].main_index;
    }
    else
    {
        *serv_index   = SERVICE_INDEX(f_service_list[list_id].list.category_serv_list.filter_cat_list->mark_cache_index[service_index]);
    }

    *belong_to    = SERVICE_BELONGS_TO_BROADCASTER;
}

static void GetActualIndexFromStoredListIndex(_in_ UBYTE list_id, _in_ USHORT service_index, _out_ USHORT *serv_index,
    _out_ SERVICE_BELONGS_TO *belong_to)
{
    /*If sort type is set, then retreive the actual main index from sort list*/
    if(f_service_list[list_id].criteria.type != LIST_SORT_TYPE_NONE)
    {
        service_index = SERVICE_INDEX(f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list->mark_cache_index[service_index]);
        *serv_index = f_service_list[list_id].sorted_db->data[service_index].main_index;
    }
    else
    {
        *serv_index  = SERVICE_INDEX(f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list->mark_cache_index[service_index]);
    }
    *belong_to   = SERVICE_BELONGS_TO_FTA;
}

static STATUS getGeneralEpgServiceSubList(_in_ UBYTE list_id, _in_ USHORT serv_index,
    _out_ GENERAL_EPG_SERVICE_SUB_LIST **gen_sub_list, _out_ USHORT *list_serv_index)
{
    STATUS status = ERROR;
    GENERAL_EPG_SERVICE_SUB_LIST *gen_epg_sub_list = NULL;
    USHORT count = 0;

    EPGE_DBG(("getGeneralEpgServiceSubList  serv_index = %d ",  serv_index));

    gen_epg_sub_list = f_service_list[list_id].list.general_serv_list.sub_list;
    *list_serv_index = 0;

    for (count = 0; count < MAX_NUM_GENERAL_SUB_LIST; ++count)
    {
        if (serv_index < gen_epg_sub_list[count].num_service)
        {
            *list_serv_index = serv_index;
            *gen_sub_list = &gen_epg_sub_list[count];
            status = OK;
            break;
        }
        serv_index -= gen_epg_sub_list[count].num_service;
    }
    return status;
}

static STATUS  GetServiceQueryInfoFromGeneralServiceList(_in_ UBYTE list_id,
    _in_ USHORT service_index, _out_ SERVICE_BELONGS_TO *type,
    _out_ USHORT *serv_index, _out_ USHORT *list_serv_index,
    _out_ GENERAL_EPG_SERVICE_SUB_LIST **sub_list,
    _out_ SERVICE_CHANNEL_NUM *channel_number)

{
    STATUS status = OK;
    GENERAL_EPG_SERVICE_SUB_LIST *gen_sub_list = NULL;
    SERVICE_CHANNEL_NUM chan_num = 0;
    BOOLEAN ch_found = FALSE;
    USHORT nv_fav_index = 0;

    EPGE_DBG(("GetServiceQueryInfoFromGeneralServiceList: list_id[%d] serv_index[%d]",
        list_id, service_index));
    *type = SERVICE_BELONGS_TO_NONE;
    status = getGeneralEpgServiceSubList(list_id,service_index,&gen_sub_list,list_serv_index);

    if (OK == status)
    {
        *sub_list = gen_sub_list;
        EPGE_DBG(("GetServiceQueryInfoFromGeneralServiceList: sub_list_type[%d]",
            gen_sub_list->type));

        switch(gen_sub_list->type)
        {
            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER:
            {
                *serv_index = SERVICE_INDEX(gen_sub_list->filt_list.filtered_broadcaster_list->mark_cache_index[*list_serv_index]);
                *type = SERVICE_BELONGS_TO_BROADCASTER;
            }
                break;

            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED:
            {
                *serv_index = SERVICE_INDEX(gen_sub_list->filt_list.filtered_ons_list->mark_cache_index[*list_serv_index]);
                *type = SERVICE_BELONGS_TO_FTA;
            }
                break;
            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV:
            {
                nv_fav_index = SERVICE_INDEX(gen_sub_list->filt_list.filtered_fav_list->mark_cache_index[*list_serv_index]);
                FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(nv_fav_index, &chan_num, NULL);
                DVBSIM_CheckIfPseudoChIsInTable(chan_num, &ch_found, serv_index, FALSE);

                if (TRUE == ch_found)
                {
                    *type  = SERVICE_BELONGS_TO_BROADCASTER;
                }
                else
                {
                    *serv_index = ONSIM_GetSlotIndexFromChannelNumber(chan_num, FALSE);

                    if (INVALID_ONS_SERVICE_INDEX != *serv_index)
                        *type  = SERVICE_BELONGS_TO_FTA;
                    else
                    {
                        *type  = SERVICE_BELONGS_TO_NONE;
                        *channel_number = chan_num;
                    }
                }
            }
                break;

            default:
                EPGE_ERROR_DBG(("GetServiceQueryInfoFromGeneralServiceList: Invalid sub table"));
                status = ERROR;
                    break;
        }
    }
    EPGE_DBG(("GetServiceQueryInfoFromGeneralServiceList: type[%d] index[%d] status[%d]",
        *type, *serv_index, status));

    return status;
}

static STATUS GetServiceQueryInfoFromSortedDGeneralServiceList(_in_ UBYTE list_id,
    _in_ USHORT service_index, _out_ SERVICE_BELONGS_TO *type,
    _out_ USHORT *serv_index, _out_ BOOLEAN *is_fav_chan,
    _out_ USHORT *fav_nv_slot, _out_ SERVICE_CHANNEL_NUM *channel_number)
{
    STATUS status = ERROR;
    GENERAL_EPG_SERVICE_SUB_LIST *gen_sub_list = NULL;
    USHORT  list_serv_index = 0;
    SERVICE_CHANNEL_NUM chan_num = 0;
    BOOLEAN ch_found = 0;

    *type = SERVICE_BELONGS_TO_NONE;
    status = getGeneralEpgServiceSubList(list_id, service_index, &gen_sub_list, &list_serv_index);

    EPGE_DBG((" GetServiceQueryInfoFromSortedDGeneralServiceList status = %d  \
        gen_sub_list->type = %d service_index =%d list_serv_index=%d ",status,
        gen_sub_list->type, service_index, list_serv_index));

    if (OK == status)
    {
        switch(gen_sub_list->type)
        {
            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER:
                {
                    *serv_index = SERVICE_INDEX(gen_sub_list->filt_list.filtered_broadcaster_list->mark_cache_index[list_serv_index]);
                }
                break;

            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED:
                {
                    *serv_index = SERVICE_INDEX(gen_sub_list->filt_list.filtered_ons_list->mark_cache_index[list_serv_index]);
                }
                break;

            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV:
                {
                    *serv_index = SERVICE_INDEX(gen_sub_list->filt_list.filtered_fav_list->mark_cache_index[list_serv_index]);
                }
                break;

            default:
                break;
        }

        if(OK == status)
        {
            list_serv_index = *serv_index;
            *serv_index = f_service_list[list_id].sorted_db->data[list_serv_index].main_index;
            *type = f_service_list[list_id].sorted_db->data[list_serv_index].belongs_to;

            if(*type == SERVICE_BELONGS_TO_FAVOURITE)
            {
                *is_fav_chan = TRUE;
                *fav_nv_slot = *serv_index;
                FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(*serv_index, &chan_num, NULL);
                DVBSIM_CheckIfPseudoChIsInTable(chan_num, &ch_found, serv_index, FALSE);

                if (TRUE == ch_found)
                {
                    *type  = SERVICE_BELONGS_TO_BROADCASTER;
                }
                else
                {
                    *serv_index = ONSIM_GetSlotIndexFromChannelNumber(chan_num, FALSE);

                    if (INVALID_ONS_SERVICE_INDEX != *serv_index)
                        *type  = SERVICE_BELONGS_TO_FTA;
                    else
                    {
                        *type  = SERVICE_BELONGS_TO_NONE;
                        *channel_number = chan_num;
                    }
                }
            }
        }
    }
    return status;
}

static void  GetServiceQueryInfoFromGeneralServiceListAtIndex(_in_ UBYTE list_id,
    _in_ USHORT service_index, _out_ SERVICE_BELONGS_TO *type,
    _out_ USHORT *serv_index, _out_ USHORT *fav_nv_slot,
    _out_ BOOLEAN *is_fav_chan, _out_ SERVICE_CHANNEL_NUM *channel_number)
{
    STATUS  status = OK;
    GENERAL_EPG_SERVICE_SUB_LIST *gen_sub_list = NULL;
    USHORT list_serv_index = 0;

    if (f_service_list[list_id].criteria.type == LIST_SORT_TYPE_NONE)
    {
        status = GetServiceQueryInfoFromGeneralServiceList(list_id, service_index,
            type, serv_index, &list_serv_index, &gen_sub_list, channel_number);

        if (OK == status)
        {
            *is_fav_chan = (gen_sub_list->type == GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV) ? TRUE : FALSE;

            if (*is_fav_chan)
            {
                *fav_nv_slot = SERVICE_INDEX(gen_sub_list->filt_list.filtered_fav_list->mark_cache_index[list_serv_index]);
            }
        }
    }
    else
    {
        status = GetServiceQueryInfoFromSortedDGeneralServiceList(list_id, service_index,
                    type, serv_index, is_fav_chan, fav_nv_slot, channel_number);
    }
}

static void AssignFavouriteChannelNumber(_in_ USHORT fav_nv_slot, _in_ UBYTE user_id,
    _in_out_ EPG_SERVICE_INFO *serv_info)
{
    USHORT fav_chan_num = 0;

    serv_info->actual_channel_num = serv_info->pseudo_ch;

    if(OK == CLIENT_GetStartFavouriteChannelNumber(&fav_chan_num))
    {
	if(TRUE == CLIENT_IsFavPseudoNumberRangeDifferent())
	{
       	serv_info->pseudo_ch = (fav_chan_num + (fav_nv_slot ));
	}
	else
	{
		serv_info->pseudo_ch = (fav_chan_num + (fav_nv_slot - (user_id * ENGAPIFavouritesUserMaxNumOfFavServices())));
	}
    }
    EPGE_DBG(("AssignFavouriteChannelNumber: actual channel num[%d] pseudo[%d]",
        serv_info->actual_channel_num, serv_info->pseudo_ch));
}

static STATUS GetGeneralSubListIndex (_in_ GENERAL_EPG_SERVICE_LIST *general_serv_list,
    _in_ GENERAL_EPG_SERVICE_LIST_SUB_TYPE sublist_type, _out_ UBYTE *list_index)
{
    STATUS status = ERROR;
    UBYTE filt_index = 0;

    for(filt_index = 0; filt_index < MAX_NUM_GENERAL_SUB_LIST; ++filt_index)
    {
        if (general_serv_list->sub_list[filt_index].type == sublist_type)
        {
            *list_index = filt_index;
            status = OK;
            break;
        }
    }
    EPGE_DBG(("GetGeneralSubListIndex: sublist_type[%d] sub_list_index[%d] status[%d]",
        sublist_type, *list_index, status));
    return status;
}

static STATUS ValidateSortListQuery(_in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = ERROR;
#ifdef EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED
        if ((criteria->type == LIST_SORT_TYPE_ALPHABET) &&
        (f_sdt_table_load_status == TRUE) &&
        (FALSE == IsSortedListAvailable(criteria->type)))
        {
            f_sdt_table_load_status = FALSE;
            SERVICEQUERY_CreateSortedServiceDatebase(SORT_ACTION_NONE);
        }
#endif
    return status;

}

static void GetFilterPropertyStatusMask(_in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
            _out_ ULONG *filter_property_mask)
{
    USHORT count = 0;

    EPGE_DBG(("GetFilterPropertyStatusMask"));

    *filter_property_mask = FPROP_NONE;

    if (NULL != srv_filter)
    {
        for (count = 0; count < filter_count; ++count)
        {
            /* Get other network service filter property */
            if ((srv_filter[count].net_type == NETWORK_TYPE_MASK_OTHER) &&
                (srv_filter[count].other_nw_source_mask == OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED) &&
                (srv_filter[count].fav_user_id_mask != USER_INFO_NONE))
            {
                *filter_property_mask |= FPROP_ONSIM_FAV_LIST_MASK;
            }
            else if (srv_filter[count].net_type == NETWORK_TYPE_MASK_OTHER)
            {
                *filter_property_mask |= FPROP_NETWORK_TYPE_OTHER_MASK;
            }

            /* Get BAT service filter property */
            if ((srv_filter[count].net_type == NETWORK_TYPE_MASK_BROADCASTER) &&
                (srv_filter[count].fav_user_id_mask != USER_INFO_NONE))
            {
                *filter_property_mask |= FPROP_BROADCASTER_FAV_LIST_MASK;
            }
            else if (srv_filter[count].net_type == NETWORK_TYPE_MASK_BROADCASTER)
            {
                *filter_property_mask |= FPROP_NETWORK_TYPE_BROADCASTER_MASK;
            }

            /* Get other network source type */
            if (srv_filter[count].other_nw_source_mask == OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH)
                *filter_property_mask |= FPROP_ONIT_SERVICE_LIST_SOURCE_SEARCH_MASK;
            else if (srv_filter[count].other_nw_source_mask == OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED)
                *filter_property_mask |= FPROP_ONIT_SERVICE_LIST_SOURCE_STORED_MASK;

            /*left shift by one is required because first bit is used for block information in USER_INFO_MASK*/
            if (((srv_filter[count].fav_user_id_mask << 1) & USER_INFO_FAV_ID_ALL_MASK) ==
                    USER_INFO_FAV_ID_ALL_MASK)
            {
                *filter_property_mask |= FPROP_FAV_ALL_USER_MASK;
            }

            if ((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_BLOCK_SERVICE) == DVB_SERVICE_FILTER_MASK_BLOCK_SERVICE)
                *filter_property_mask |= FPROP_BLOCKED_LIST_MASK;

            if ((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_USER_LIST_SOURCE) == DVB_SERVICE_FILTER_MASK_USER_LIST_SOURCE)
            {
                if(srv_filter[count].user_list_source == USER_LIST_SOURCE_TYPE_BLOCK)
                    *filter_property_mask |= FPROP_BLOCKED_LIST_MASK;
                if(srv_filter[count].user_list_source == USER_LIST_SOURCE_TYPE_PROFILE_SERVICE)
                    *filter_property_mask |= FPROP_PROFILE_SERVICE_MASK;
                if(srv_filter[count].user_list_source == USER_LIST_SOURCE_TYPE_AUTO_FAV)
                    *filter_property_mask |= FPROP_AUTO_FAV_LIST_MASK;
#ifdef FEATURE_SKIPPED_SERVICE
                if(srv_filter[count].user_list_source == USER_LIST_SOURCE_TYPE_SKIPPED_SERVICE)
                    *filter_property_mask |= FPROP_SKIPPED_LIST_MASK;
#endif /* FEATURE_SKIPPED_SERVICE */
            }

            if ((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_AUTO_FAV_SERVICE) == DVB_SERVICE_FILTER_MASK_AUTO_FAV_SERVICE)
            {
                if((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_FAVOURITE_GROUP) == 0)
                {
                    /* Auto Favourite list create takes user_id as input. So if user_id
                    is not set from EPG, it is explicitly set to 1*/
                    srv_filter[count].fav_user_id_mask = 1;
                }

                *filter_property_mask |= FPROP_AUTO_FAV_LIST_MASK;
            }

            /* Get list type property */
            if ((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_LIST_TYPE) == DVB_SERVICE_FILTER_MASK_LIST_TYPE)
            {
                if (srv_filter[count].list_type == EPG_SERVICE_LIST_TYPE_AUTO)
                    *filter_property_mask |= FPROP_AUTO_LIST_TYPE_MASK;

                if (srv_filter[count].list_type == EPG_SERVICE_LIST_TYPE_UNIQUE)
                    *filter_property_mask |= FPROP_UNIQUE_LIST_MASK;

                if (srv_filter[count].list_type == EPG_SERVICE_LIST_TYPE_MANUAL)
                    *filter_property_mask |= FPROP_MANUAL_LIST_MASK;

                if (srv_filter[count].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_VALID)
                    *filter_property_mask |= FPROP_LIST_SUB_TYPE_VALID_MASK;

                if (srv_filter[count].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL)
                    *filter_property_mask |= FPROP_LIST_SUB_TYPE_ALL_MASK;

                if(srv_filter[count].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID)
                    *filter_property_mask |= FPROP_LIST_SUB_TYPE_INVALID_MASK;
            }

            /* Get service genre property */
            if ((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY)== DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY)
                *filter_property_mask |=  FPROP_SERVICE_CATEGORY_MASK;

            /* Get service filter property */
            if (((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_TYPE) == DVB_SERVICE_FILTER_MASK_SERVICE_TYPE) &&
                (srv_filter[count].serv_type_mask != SERV_TYPE_MASK_ALL))
                *filter_property_mask |= FPROP_SERVICE_FILTER_MASK;

            if  (((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_START_CHANNEL) == DVB_SERVICE_FILTER_MASK_START_CHANNEL) ||
                ((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_END_CHANNEL) == DVB_SERVICE_FILTER_MASK_END_CHANNEL))
                *filter_property_mask |= FPROP_SERVICE_FILTER_MASK;

            if ((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE) == DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE )
                *filter_property_mask |=  FPROP_SATELLITE_ID_MASK;

            if ((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_STRING_TYPE) == DVB_SERVICE_FILTER_MASK_STRING_TYPE )
                *filter_property_mask |=  FPROP_SEARCH_STRING_MASK;

            if ((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_ACCESS_CRITERIA_TYPE) == DVB_SERVICE_FILTER_MASK_ACCESS_CRITERIA_TYPE)
                *filter_property_mask |= FPROP_ACCESS_CRITERIA_MASK;

            if  (((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_CA_TYPE) == DVB_SERVICE_FILTER_MASK_CA_TYPE) &&
                (srv_filter[count].ca_type_mask != CA_TYPE_MASK_ALL))
                *filter_property_mask |= FPROP_CA_TYPE_FILTER_MASK;
            if (((srv_filter[count].filter_mask & DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE) == DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE) &&
                (srv_filter[count].delivery_type_mask != SERVICE_DELIVERY_TYPE_NONE))
                *filter_property_mask |= FPROP_DELIVERY_TYPE_MASK;
        }
        EPGE_DBG(("GetFilterPropertyStatusMask: Mask[0x%x]",
            *filter_property_mask));
    }
}

static BOOLEAN GetGeneralEPGServiceListProp(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
                    _out_ EPG_SERVICE_LIST *serv_list)
{
    BOOLEAN is_gen_srv_list = TRUE;

    EPGE_DBG(("GetGeneralEPGServiceListProp"));

    if (filter_prop_mask != FPROP_NONE)
    {
        /* If any one of the below list category is matched, we need to go with
         * general service list. But there is some set of rule for general list.
         * Rule-1: <BAT>
         * Rule-2: <BAT + ONS>
         * Rule-3: <BAT + ONS + BAT_FAV>
         * Rule-4: <BAT + ONS + ONS_FAV>
         * Rule-5: <ONS + BAT_FAV>
         * Rule-6: <ONS + ONS_FAV>
         */
        if (TRUE == is_gen_srv_list)
        {
            GetEPGServiceListType(filter_prop_mask, serv_list);
        }
    }
    serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
    EPGE_DBG(("GetGeneralEPGServiceListProp: list_mode[%d] is_gen_srv_list[%d]",
        serv_list->list_access_mode, is_gen_srv_list));

    return is_gen_srv_list;
}

static BOOLEAN IsFavEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
                    _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA *criteria)
{
    BOOLEAN status = FALSE;

    EPGE_DBG(("IsFavEPGSerivceList"));

    if (filter_prop_mask != FPROP_NONE)
    {
        /* step-1: Is any one of the compositor filter is set for favourite ? */
        if (((filter_prop_mask & FPROP_BROADCASTER_FAV_LIST_MASK) == FPROP_BROADCASTER_FAV_LIST_MASK) ||
            (((filter_prop_mask & FPROP_ONSIM_FAV_LIST_MASK) == FPROP_ONSIM_FAV_LIST_MASK) &&
            ((filter_prop_mask & FPROP_ONIT_SERVICE_LIST_SOURCE_STORED_MASK) == FPROP_ONIT_SERVICE_LIST_SOURCE_STORED_MASK)))
        {
            /*step-2: Is this composite filter only for favourite ?*/
            if (((filter_prop_mask & FPROP_NETWORK_TYPE_OTHER_MASK) != FPROP_NETWORK_TYPE_OTHER_MASK) &&
                ((filter_prop_mask & FPROP_NETWORK_TYPE_BROADCASTER_MASK) != FPROP_NETWORK_TYPE_BROADCASTER_MASK))
            {
                status = TRUE;
                /*step-3: Is favourite LCN enabled ?*/
                if (FALSE == CLIENT_IsFavouriteLCNSupportEnabled())
                {
                    if(criteria->type == LIST_SORT_TYPE_NONE)
                    {
                        serv_list->list_access_mode = LIST_ACCESS_MODE_READ_WRITE;
                    }
                    else
                    {
                        serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
                    }
                }
                else
                {
                    if ((filter_prop_mask & FPROP_MANUAL_LIST_MASK) == FPROP_MANUAL_LIST_MASK)
                    {
                        if (FALSE == ONSIM_IsOtherNetworkServicesSupported())
                        {
                            /* Rule-1: <FAV + MANUAL + (SERVICE_FILTERED or SATELLITE ID or SEARCH STRING)> */
                            if (((filter_prop_mask & FPROP_SERVICE_FILTER_MASK) == FPROP_SERVICE_FILTER_MASK) ||
                                ((filter_prop_mask & FPROP_SATELLITE_ID_MASK) == FPROP_SATELLITE_ID_MASK) ||
                                ((filter_prop_mask & FPROP_SEARCH_STRING_MASK) == FPROP_SEARCH_STRING_MASK) ||
                                ((filter_prop_mask & FPROP_ACCESS_CRITERIA_MASK) == FPROP_ACCESS_CRITERIA_MASK) ||
                                ((filter_prop_mask & FPROP_CA_TYPE_FILTER_MASK) == FPROP_CA_TYPE_FILTER_MASK) ||
                                ((filter_prop_mask & FPROP_DELIVERY_TYPE_MASK) == FPROP_DELIVERY_TYPE_MASK))
                            {
                                serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
                            }
                            /* Rule-2: <FAV + MANUAL + SERVICE_NOT_FILTERED>*/
                            else
                                serv_list->list_access_mode = LIST_ACCESS_MODE_READ_WRITE;
                        }
                        else
                        {
                            /* Rule-3: <BAT_FAV + ONS_FAV + MANUAL + SERVICE_FILTERED>*/
                            if (((filter_prop_mask & FPROP_BROADCASTER_FAV_LIST_MASK) == FPROP_BROADCASTER_FAV_LIST_MASK) &&
                                ((filter_prop_mask & FPROP_ONSIM_FAV_LIST_MASK) == FPROP_ONSIM_FAV_LIST_MASK) &&
                                ((filter_prop_mask & FPROP_SERVICE_FILTER_MASK) == FPROP_SERVICE_FILTER_MASK) &&
                                ((filter_prop_mask & FPROP_CA_TYPE_FILTER_MASK) == FPROP_CA_TYPE_FILTER_MASK))
                            {
                                serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
                            }
                            /* Rule-4: <BAT_FAV + ONS_FAV + MANUAL + ONLY VALID SERVICE> */
                            else if (((filter_prop_mask & FPROP_BROADCASTER_FAV_LIST_MASK) == FPROP_BROADCASTER_FAV_LIST_MASK) &&
                                ((filter_prop_mask & FPROP_ONSIM_FAV_LIST_MASK) == FPROP_ONSIM_FAV_LIST_MASK) &&
                                ((filter_prop_mask & FPROP_LIST_SUB_TYPE_VALID_MASK) == FPROP_LIST_SUB_TYPE_VALID_MASK))
                            {
                                serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
                            }
                            /* Rule-5: <SATELLITE ID or SEARCH STRING> */
                            else if (((filter_prop_mask & FPROP_SATELLITE_ID_MASK) == FPROP_SATELLITE_ID_MASK) ||
                                ((filter_prop_mask & FPROP_SEARCH_STRING_MASK) == FPROP_SEARCH_STRING_MASK) ||
                                ((filter_prop_mask & FPROP_ACCESS_CRITERIA_MASK) == FPROP_ACCESS_CRITERIA_MASK) ||
                                ((filter_prop_mask & FPROP_DELIVERY_TYPE_MASK) == FPROP_DELIVERY_TYPE_MASK))
                            {
                                serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
                            }
                            /* Rule-6: <BAT_FAV + ONS_FAV + MANUAL + SERVICE_NOT_FILTERED>*/
                            else if (((filter_prop_mask & FPROP_BROADCASTER_FAV_LIST_MASK) == FPROP_BROADCASTER_FAV_LIST_MASK) &&
                                ((filter_prop_mask & FPROP_ONSIM_FAV_LIST_MASK) == FPROP_ONSIM_FAV_LIST_MASK))
                            {
                                serv_list->list_access_mode = LIST_ACCESS_MODE_READ_WRITE;
                            }
                            else
                            {
                                /* Rule-6: <BAT_FAV or ONS_FAV + MANUAL> */
                                serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
                            }
                        }
                    }
                    else if ((filter_prop_mask & FPROP_UNIQUE_LIST_MASK) == FPROP_UNIQUE_LIST_MASK)
                    {
                        /* Rule-5: <FAV + UNIQUE>*/
                        serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
                    }
                    else if ((filter_prop_mask & FPROP_AUTO_LIST_TYPE_MASK) == FPROP_AUTO_LIST_TYPE_MASK)
                    {
                        /* Rule-6: <FAV + AUTO>*/
                        serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
                    }
                }
            }
        }

        if (TRUE == status)
        {
            GetEPGServiceListType(filter_prop_mask, serv_list);
        }
    }
    EPGE_DBG(("IsFavEPGSerivceList: list_mode[%d] status[%d]",
        serv_list->list_access_mode, status));

    return status;
}

static BOOLEAN IsBlockedEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
                    _out_ EPG_SERVICE_LIST *serv_list)
{
    BOOLEAN status = FALSE;

    EPGE_DBG(("IsBlockedEPGSerivceList"));

    if ((filter_prop_mask & FPROP_BLOCKED_LIST_MASK) == FPROP_BLOCKED_LIST_MASK)
    {
        status = TRUE;
        if ((filter_prop_mask & FPROP_MANUAL_LIST_MASK) == FPROP_MANUAL_LIST_MASK)
        {
            if (((filter_prop_mask & FPROP_SERVICE_FILTER_MASK) == FPROP_SERVICE_FILTER_MASK) ||
                ((filter_prop_mask & FPROP_SATELLITE_ID_MASK) == FPROP_SATELLITE_ID_MASK) ||
                ((filter_prop_mask & FPROP_SEARCH_STRING_MASK) == FPROP_SEARCH_STRING_MASK) ||
                ((filter_prop_mask & FPROP_ACCESS_CRITERIA_MASK) == FPROP_ACCESS_CRITERIA_MASK) ||
                ((filter_prop_mask & FPROP_CA_TYPE_FILTER_MASK) == FPROP_CA_TYPE_FILTER_MASK) ||
                ((filter_prop_mask & FPROP_DELIVERY_TYPE_MASK) == FPROP_DELIVERY_TYPE_MASK))
            {
                /* Rule-1: <BLOCKED + SERVICE_FILTERED + MANUAL>*/
                serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
            }
            else
            {
                /* Rule-2: <BLOCKED + SERVICE_NOT_FILTERED + MANUAL>*/
                serv_list->list_access_mode = LIST_ACCESS_MODE_READ_WRITE;
            }
        }
        else if ((filter_prop_mask & FPROP_AUTO_LIST_TYPE_MASK) == FPROP_AUTO_LIST_TYPE_MASK)
        {
            /* Rule-3: <BLOCKED + AUTO>*/
            serv_list->list_access_mode = LIST_ACCESS_MODE_READ_WRITE;
        }
        else if ((filter_prop_mask & FPROP_UNIQUE_LIST_MASK) == FPROP_UNIQUE_LIST_MASK)
        {
            /* Rule-4: <BLOCKED + UNIQUE>*/
            serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
        }
    }

    if (TRUE == status)
    {
        GetEPGServiceListType(filter_prop_mask, serv_list);
    }

    EPGE_DBG(("IsBlockedEPGSerivceList: list_mode[%d] status[%d]",
        serv_list->list_access_mode, status));

    return status;
}

static BOOLEAN IsProfileEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
                    _out_ EPG_SERVICE_LIST *serv_list)
{
    BOOLEAN status = FALSE;
    EPGE_DBG(("IsProfileEPGSerivceList"));
    if ((filter_prop_mask & FPROP_PROFILE_SERVICE_MASK) == FPROP_PROFILE_SERVICE_MASK)
    {
        status = TRUE;
        if ((filter_prop_mask & FPROP_AUTO_LIST_TYPE_MASK) == FPROP_AUTO_LIST_TYPE_MASK)
        {
            serv_list->list_access_mode = LIST_ACCESS_MODE_READ_WRITE;
        }
    }
    if (TRUE == status)
    {
        GetEPGServiceListType(filter_prop_mask, serv_list);
    }
    EPGE_DBG(("IsProfileEPGSerivceList: list_mode[%d] status[%d]",
        serv_list->list_access_mode, status));
    return status;
}

#ifdef FEATURE_SKIPPED_SERVICE
static BOOLEAN IsSkippedEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
                    _out_ EPG_SERVICE_LIST *serv_list)
{
    BOOLEAN is_skipped = FALSE;
    EPGE_DBG(("IsSkippedEPGSerivceList"));
    if ((filter_prop_mask & FPROP_SKIPPED_LIST_MASK) == FPROP_SKIPPED_LIST_MASK)
    {
        is_skipped = TRUE;
        if ((filter_prop_mask & FPROP_AUTO_LIST_TYPE_MASK) == FPROP_AUTO_LIST_TYPE_MASK)
        {
            serv_list->list_access_mode = LIST_ACCESS_MODE_READ_WRITE;
        }
    }
    if (TRUE == is_skipped)
    {
        GetEPGServiceListType(filter_prop_mask, serv_list);
    }
    EPGE_DBG(("IsSkippedEPGSerivceList: list_mode[%d] is_skipped[%d]",
        serv_list->list_access_mode, is_skipped));
    return is_skipped;
}
#endif /* FEATURE_SKIPPED_SERVICE */

static BOOLEAN IsServiceGenreEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
                    _out_ EPG_SERVICE_LIST *serv_list)
{
    BOOLEAN status = FALSE;

    EPGE_DBG(("IsServiceGenreEPGSerivceList"));

    if (filter_prop_mask != FPROP_NONE)
    {
        if (((filter_prop_mask & FPROP_NETWORK_TYPE_OTHER_MASK) == FPROP_NETWORK_TYPE_OTHER_MASK ) ||
            ((filter_prop_mask & FPROP_ONSIM_FAV_LIST_MASK) == FPROP_ONSIM_FAV_LIST_MASK) ||
            ((filter_prop_mask & FPROP_BROADCASTER_FAV_LIST_MASK) == FPROP_BROADCASTER_FAV_LIST_MASK) ||
            ((filter_prop_mask & FPROP_AUTO_FAV_LIST_MASK) == FPROP_AUTO_FAV_LIST_MASK) ||
            ((filter_prop_mask & FPROP_BLOCKED_LIST_MASK) == FPROP_BLOCKED_LIST_MASK))
        {
           status = FALSE;
        }
        else if ((filter_prop_mask & FPROP_SERVICE_CATEGORY_MASK) == FPROP_SERVICE_CATEGORY_MASK)
        {
            status = TRUE;
            serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
        }
    }

    if (TRUE == status)
    {
        GetEPGServiceListType(filter_prop_mask, serv_list);
    }

    EPGE_DBG(("IsServiceGenreEPGSerivceList: list_mode[%d] status[%d]",
        serv_list->list_access_mode, status));

    return status;
}

static BOOLEAN IsOtherNetworkSearchEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
                    _out_ EPG_SERVICE_LIST *serv_list)
{
    BOOLEAN status = FALSE;

    EPGE_DBG(("IsOtherNetworkSearchEPGSerivceList"));

    if (filter_prop_mask != FPROP_NONE)
    {
        if (((filter_prop_mask & FPROP_NETWORK_TYPE_OTHER_MASK) == FPROP_NETWORK_TYPE_OTHER_MASK) &&
            ((filter_prop_mask & FPROP_ONIT_SERVICE_LIST_SOURCE_SEARCH_MASK) == FPROP_ONIT_SERVICE_LIST_SOURCE_SEARCH_MASK))
        {
            serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
            status = TRUE;
        }
    }

    if (TRUE == status)
    {
        GetEPGServiceListType(filter_prop_mask, serv_list);
    }

    EPGE_DBG(("IsOtherNetworkSearchEPGSerivceList: list_mode[%d] status[%d]",
        serv_list->list_access_mode, status));

    return status;
}

static BOOLEAN IsOtherNetworkStoredEPGSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
                    _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA *criteria)
{
    BOOLEAN status = FALSE;

    EPGE_DBG(("IsOtherNetworkStoredEPGSerivceList"));

    if (filter_prop_mask != FPROP_NONE)
    {
        if (((filter_prop_mask & FPROP_NETWORK_TYPE_OTHER_MASK) == FPROP_NETWORK_TYPE_OTHER_MASK) &&
            ((filter_prop_mask & FPROP_ONIT_SERVICE_LIST_SOURCE_STORED_MASK) == FPROP_ONIT_SERVICE_LIST_SOURCE_STORED_MASK))
        {
            /* Rule: NO-BAT-FILTER + NO-BAT_FAV-FILTER + NO-ONS_FAV-FILTER */
            if (((filter_prop_mask & FPROP_NETWORK_TYPE_BROADCASTER_MASK) != FPROP_NETWORK_TYPE_BROADCASTER_MASK) &&
                ((filter_prop_mask & FPROP_BROADCASTER_FAV_LIST_MASK) != FPROP_BROADCASTER_FAV_LIST_MASK) &&
                ((filter_prop_mask & FPROP_ONSIM_FAV_LIST_MASK) != FPROP_ONSIM_FAV_LIST_MASK)&&
                ((filter_prop_mask & FPROP_SERVICE_CATEGORY_MASK) != FPROP_SERVICE_CATEGORY_MASK))
            {
                /* Step 1: SATELLITE ID or SEARCH STRING */
                if (((filter_prop_mask & FPROP_SATELLITE_ID_MASK) == FPROP_SATELLITE_ID_MASK) ||
                    ((filter_prop_mask & FPROP_SEARCH_STRING_MASK) == FPROP_SEARCH_STRING_MASK) ||
                    ((filter_prop_mask & FPROP_ACCESS_CRITERIA_MASK) == FPROP_ACCESS_CRITERIA_MASK))
                {
                    serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
                }
                /* Step 2: NO SORT */
                else if(criteria->type == LIST_SORT_TYPE_NONE)
                {
                    serv_list->list_access_mode = LIST_ACCESS_MODE_READ_WRITE;
                }
                else
                {
                    serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
                }
                status = TRUE;
            }
        }
    }

    if (TRUE == status)
    {
        GetEPGServiceListType(filter_prop_mask, serv_list);
    }

    EPGE_DBG(("IsOtherNetworkSearchEPGSerivceList: list_mode[%d] status[%d]",
        serv_list->list_access_mode, status));

    return status;
}


static BOOLEAN IsAutoFavouriteSerivceList(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
                    _out_ EPG_SERVICE_LIST *serv_list)
{
    BOOLEAN status = FALSE;

    EPGE_DBG(("IsAutoFavouriteSerivceList"));

    if (filter_prop_mask != FPROP_NONE)
    {
        if ((filter_prop_mask & FPROP_AUTO_FAV_LIST_MASK) == FPROP_AUTO_FAV_LIST_MASK)
        {
            serv_list->list_access_mode = LIST_ACCESS_MODE_READ_ONLY;
            status = TRUE;
        }
    }

    if (TRUE == status)
    {
        GetEPGServiceListType(filter_prop_mask, serv_list);
    }

    EPGE_DBG(("IsAutoFavouriteSerivceList: list_mode[%d] status[%d]",
        serv_list->list_access_mode, status));

    return status;
}

static STATUS BlockedFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
             _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
             _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = OK;

    if ((criteria->type != LIST_SORT_TYPE_NONE) ||
        ((filter_prop_mask & FPROP_SERVICE_CATEGORY_MASK) == FPROP_SERVICE_CATEGORY_MASK))
    {
        status = ERROR;
        EPGE_DBG(("BlockedFilterErrorValidation: Sorting is not supported for Blocked list"));
    }

    EPGE_DBG(("BlockedFilterErrorValidation: status[%d]",
        status));
    return status;
}

static STATUS ProfileServiceFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
             _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
             _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = OK;

    if ((criteria->type != LIST_SORT_TYPE_NONE) ||
        ((filter_prop_mask & FPROP_MANUAL_LIST_MASK) == FPROP_MANUAL_LIST_MASK) ||
        ((filter_prop_mask & FPROP_UNIQUE_LIST_MASK) == FPROP_UNIQUE_LIST_MASK))
    {
        status = ERROR;
    }

    EPGE_DBG(("ProfileServiceFilterErrorValidation: status[%d]", status));
    return status;
}

#ifdef FEATURE_SKIPPED_SERVICE
static STATUS SkippedServiceFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
             _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
             _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = OK;

    if ((criteria->type != LIST_SORT_TYPE_NONE) ||
        ((filter_prop_mask & FPROP_MANUAL_LIST_MASK) == FPROP_MANUAL_LIST_MASK) ||
        ((filter_prop_mask & FPROP_UNIQUE_LIST_MASK) == FPROP_UNIQUE_LIST_MASK))
    {
        status = ERROR;
    }

    EPGE_DBG(("SkippedServiceFilterErrorValidation: status[%d]", status));
    return status;
}
#endif /* FEATURE_SKIPPED_SERVICE */

static STATUS AutoFavFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
             _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
             _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = OK;

    if (((filter_prop_mask & FPROP_MANUAL_LIST_MASK) == FPROP_MANUAL_LIST_MASK) ||
        ((filter_prop_mask & FPROP_SERVICE_CATEGORY_MASK) == FPROP_SERVICE_CATEGORY_MASK))
    {
        status = ERROR;
        EPGE_DBG(("AutoFavFilterErrorValidation: Manual List is not supported for AutoFav list"));
    }

    EPGE_DBG(("AutoFavFilterErrorValidation: status[%d]", status));
    return status;
}

static STATUS OtherNetworkSearchErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
             _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
             _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = OK;

    if (criteria->type != LIST_SORT_TYPE_NONE)
    {
        status = ERROR;
        EPGE_DBG(("OtherNetworkSearchErrorValidation: Sorting is not supported for Search list"));
    }

    EPGE_DBG(("OtherNetworkSearchErrorValidation: status[%d]",
        status));
    return status;
}

static STATUS FavFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
             _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
             _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS  status = OK;
    SHORT fav_cnt = 0;
    SHORT first_fav_index = INVALID_INDEX;

    EPGE_DBG(("FavFilterErrorValidation"));

    if ((((filter_prop_mask & FPROP_ONSIM_FAV_LIST_MASK) == FPROP_ONSIM_FAV_LIST_MASK) ||
        ((filter_prop_mask & FPROP_BROADCASTER_FAV_LIST_MASK) == FPROP_BROADCASTER_FAV_LIST_MASK))&&
        ((filter_prop_mask & FPROP_MANUAL_LIST_MASK) == FPROP_MANUAL_LIST_MASK) &&
        (CLIENT_IsFavouriteLCNSupportEnabled() == FALSE))
    {
        status = ERROR;
    }
    else if ((((filter_prop_mask & FPROP_ONSIM_FAV_LIST_MASK) == FPROP_ONSIM_FAV_LIST_MASK) ||
            ((filter_prop_mask & FPROP_BROADCASTER_FAV_LIST_MASK) == FPROP_BROADCASTER_FAV_LIST_MASK)) &&
            ((filter_prop_mask & FPROP_FAV_ALL_USER_MASK) == FPROP_FAV_ALL_USER_MASK) &&
             (CLIENT_IsFavouriteLCNSupportEnabled() == TRUE))
    {
        status = ERROR;
        EPGE_DBG(("FavFilterErrorValidation: All used is not supported"));
    }
    else if ((criteria->type != LIST_SORT_TYPE_NONE) &&
             (filter_prop_mask & FPROP_MANUAL_LIST_MASK) == FPROP_MANUAL_LIST_MASK)
    {
        status = ERROR;
        EPGE_DBG(("FavFilterErrorValidation: Sorting is not supported for manual"));
    }

    for (fav_cnt = 0; fav_cnt < filter_count; ++fav_cnt)
    {
        if (srv_filter[fav_cnt].fav_user_id_mask != USER_INFO_NONE)
        {
            if (first_fav_index == INVALID_INDEX)
            {
                first_fav_index = fav_cnt;
            }
            else
            {
                if ((first_fav_index != INVALID_INDEX) && (first_fav_index != (fav_cnt - 1)))
                {
                    status = ERROR;
                    break;
                }
            }
        }
    }

    EPGE_DBG(("FavFilterErrorValidation: status[%d]", status));

    return status;
}

static void GetEPGServiceListType(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
            _out_ EPG_SERVICE_LIST *serv_list)
{
    if ((filter_prop_mask & FPROP_LIST_SUB_TYPE_VALID_MASK) == FPROP_LIST_SUB_TYPE_VALID_MASK)
        serv_list->list_sub_type= EPG_SERVICE_LIST_SUB_TYPE_VALID;
    else if ((filter_prop_mask & FPROP_LIST_SUB_TYPE_ALL_MASK) == FPROP_LIST_SUB_TYPE_ALL_MASK)
        serv_list->list_sub_type = EPG_SERVICE_LIST_SUB_TYPE_ALL;
    else if ((filter_prop_mask & FPROP_LIST_SUB_TYPE_INVALID_MASK) == FPROP_LIST_SUB_TYPE_INVALID_MASK)
        serv_list->list_sub_type = EPG_SERVICE_LIST_SUB_TYPE_INVALID;

    if ((filter_prop_mask & FPROP_AUTO_LIST_TYPE_MASK) == FPROP_AUTO_LIST_TYPE_MASK)
        serv_list->list_type = EPG_SERVICE_LIST_TYPE_AUTO;
    else if((filter_prop_mask & FPROP_MANUAL_LIST_MASK) == FPROP_MANUAL_LIST_MASK)
        serv_list->list_type = EPG_SERVICE_LIST_TYPE_MANUAL;
    else if((filter_prop_mask & FPROP_UNIQUE_LIST_MASK) == FPROP_UNIQUE_LIST_MASK)
        serv_list->list_type = EPG_SERVICE_LIST_TYPE_UNIQUE;

    EPGE_DBG(("GetEPGServiceListType: list_type[%d] sub_list_type[%d]",
        serv_list->list_type, serv_list->list_sub_type));
}

static STATUS ValidateSortCriteria(_in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS  status = OK;

    if ((criteria->type == LIST_SORT_TYPE_NONE && criteria->order != LIST_SORT_ORDER_NONE) ||
         (criteria->type != LIST_SORT_TYPE_NONE && criteria->order == LIST_SORT_ORDER_NONE))
    {
        status = ERROR;
        EPGE_DBG(("ValidateSortCriteria: Invalid Sort Criteria"));
    }

    EPGE_DBG(("ValidateSortCriteria: status[%d]",
        status));

    return status;
}

static STATUS GetServiceListProperty(_in_out_ EPG_SERVICE_LIST *serv_list,
            _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS  status = OK;
    ULONG  filter_property_mask = FPROP_NONE;

    EPGE_ENTRY_DBG(("GetServiceListProperty"));

    if (NULL == serv_list)
    {
        EPGE_EXIT_DBG(("GetServiceListProperty"));
        return ERROR;
    }

    GetFilterPropertyStatusMask(serv_list->service_filter,
        serv_list->filter_count, &filter_property_mask);

#ifdef FEATURE_SKIPPED_SERVICE
    if (TRUE == IsSkippedEPGSerivceList(filter_property_mask, serv_list))
    {
        serv_list->list_category = EPG_SERVICE_LIST_CATEGORY_SKIPPED;

        if (ERROR == SkippedServiceFilterErrorValidation(filter_property_mask,
               serv_list->service_filter, serv_list->filter_count, criteria))
        {
            EPGE_DBG(("GetServiceListProperty: SkippedServiceFilterErrorValidation Failed"));
            status = ERROR;
        }
        EPGE_DBG(("GetServiceListProperty: EPG_SERVICE_LIST_CATEGORY_SKIPPED"));
    } else
#endif /* FEATURE_SKIPPED_SERVICE */
    if (TRUE == IsProfileEPGSerivceList(filter_property_mask, serv_list))
    {
        serv_list->list_category = EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES;

        if (ERROR == ProfileServiceFilterErrorValidation(filter_property_mask,
               serv_list->service_filter, serv_list->filter_count, criteria))
        {
            EPGE_DBG(("GetServiceListProperty: ProfileServiceFilterErrorValidation Failed"));
            status = ERROR;
        }
        EPGE_DBG(("GetServiceListProperty: EPG_SERVICE_LIST_CATEGORY_BLOCK"));
    }
    else if (TRUE == IsServiceGenreEPGSerivceList(filter_property_mask, serv_list))
    {
        serv_list->list_category = EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE;
        EPGE_DBG(("GetServiceListProperty: EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE"));
    }
    else if (TRUE == IsOtherNetworkSearchEPGSerivceList(filter_property_mask, serv_list))
    {
        serv_list->list_category = EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH;

        if (ERROR == OtherNetworkSearchErrorValidation(filter_property_mask,
               serv_list->service_filter, serv_list->filter_count, criteria))
        {
            EPGE_DBG(("GetServiceListProperty: OtherNetworkSearchValidation Failed"));
            status = ERROR;
        }
        EPGE_DBG(("GetServiceListProperty: EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH"));
    }
    else if (TRUE == IsAutoFavouriteSerivceList(filter_property_mask, serv_list))
    {
        serv_list->list_category = EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES;

        if (ERROR == AutoFavFilterErrorValidation(filter_property_mask,
               serv_list->service_filter, serv_list->filter_count, criteria))
        {
            EPGE_DBG(("GetServiceListProperty: AutoFavFilterErrorValidation Failed"));
            status = ERROR;
        }

        EPGE_DBG(("GetServiceListProperty: EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES"));
    }
    else if (TRUE == IsFavEPGSerivceList(filter_property_mask, serv_list, criteria))
    {
        serv_list->list_category = EPG_SERVICE_LIST_CATEGORY_FAVOURITE;

        if (ERROR == FavFilterErrorValidation(filter_property_mask,
               serv_list->service_filter, serv_list->filter_count, criteria))
        {
            EPGE_DBG(("GetServiceListProperty: FavValidation Failed"));
            status = ERROR;
        }

        EPGE_DBG(("GetServiceListProperty: EPG_SERVICE_LIST_CATEGORY_FAVOURITE"));
    }
    else if (TRUE == IsBlockedEPGSerivceList(filter_property_mask, serv_list))
    {
        serv_list->list_category = EPG_SERVICE_LIST_CATEGORY_BLOCK;

        if (ERROR == BlockedFilterErrorValidation(filter_property_mask,
               serv_list->service_filter, serv_list->filter_count, criteria))
        {
            EPGE_DBG(("GetServiceListProperty: BlockedValidation Failed"));
            status = ERROR;
        }
        EPGE_DBG(("GetServiceListProperty: EPG_SERVICE_LIST_CATEGORY_BLOCK"));
    }
    else if (TRUE == IsOtherNetworkStoredEPGSerivceList(filter_property_mask,
    serv_list, criteria))
    {
        serv_list->list_category = EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED;
        EPGE_DBG(("GetServiceListProperty: EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED"));
    }
    else
    {
        GetGeneralEPGServiceListProp(filter_property_mask, serv_list);
        serv_list->list_category  = EPG_SERVICE_LIST_CATEGORY_GENERAL;

        if (ERROR == FavFilterErrorValidation(filter_property_mask,
                        serv_list->service_filter, serv_list->filter_count,
                        criteria))
        {
            EPGE_DBG(("GetServiceListProperty: FavValidation Failed"));
            status = ERROR;
        }
        EPGE_DBG(("GetServiceListProperty: EPG_SERVICE_LIST_CATEGORY_GENERAL"));
    }

    status |= ValidateSortCriteria(criteria);

     EPGE_DBG(("GetServiceListProperty: status[%d] ListMode[%d] ListType[%d] ListSubType[%d] ListCategory[%d]",
        status, serv_list->list_access_mode, serv_list->list_type, serv_list->list_sub_type, serv_list->list_category));
    EPGE_EXIT_DBG(("GetServiceListProperty"));

    return status;
}

static BOOLEAN isFavouriteFilterSet(_in_ UBYTE list_id)
{
    ULONG filter_property_mask = FPROP_NONE;
    BOOLEAN is_fav_list = FALSE;

    GetFilterPropertyStatusMask(f_service_list[list_id].service_filter,
            f_service_list[list_id].filter_count,
            &filter_property_mask);

    if (((filter_property_mask & FPROP_ONSIM_FAV_LIST_MASK) == FPROP_ONSIM_FAV_LIST_MASK) ||
        ((filter_property_mask & FPROP_BROADCASTER_FAV_LIST_MASK) == FPROP_BROADCASTER_FAV_LIST_MASK))
    {
        is_fav_list = TRUE;
    }

    EPGE_DBG(("isFavouriteFilterSet: status[%d]",
        is_fav_list));

    return is_fav_list;
}

static void PrintEPGSerivceFilterDump(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                _in_ USHORT filter_count)
{
#ifdef _DEBUG
    USHORT filter_index = 0;
    EPGE_DBG(("PrintEPGSerivceFilterDump"));

    for (filter_index = 0; filter_index < filter_count; ++filter_index)
    {
        EPGE_DBG(("~~~~~~~~~~~~~~~~~~~~~~~~filter index = %d~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",filter_index));

        EPGE_DBG(("servTypeMask[0x%x] netType[%d] Genre[%d] startChanNum[%d] endChanNum[%d]",
                    srv_filter[filter_index].serv_type_mask, srv_filter[filter_index].net_type, srv_filter[filter_index].service_genre_info,
                    srv_filter[filter_index].start_chan_num, srv_filter[filter_index].end_chan_num));

        EPGE_DBG(("numReqSer[%d] groupSortID[%d] favUserIDMask[%d] onsSourceMask[0x%x]",
                    srv_filter[filter_index].num_required_serv, srv_filter[filter_index].group_sort_id,
                    srv_filter[filter_index].fav_user_id_mask, srv_filter[filter_index].other_nw_source_mask));

        EPGE_DBG((" caTypeMask[0x%x]",srv_filter[filter_index].ca_type_mask));

        EPGE_DBG(("userListSource[%d] ", srv_filter[filter_index].user_list_source));

        EPGE_DBG(("eitInfo[%d] listSortType[%d] listType[%d] listSubType[%d] epg_info_bits[%lu] filterMask[0x%x]",
                    srv_filter[filter_index].eit_info, srv_filter[filter_index].list_sort_type,
                    srv_filter[filter_index].list_type, srv_filter[filter_index].list_sub_type, srv_filter[filter_index].epg_info_bits, srv_filter[filter_index].filter_mask));
        EPGE_DBG(("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~"));
    }
#endif
}

static void PrintEPGSerivceListStatisticDump(_in_ EPG_SERVICE_LIST *epg_ser_list,
                _out_ USHORT list_count)
{
#ifdef _DEBUG
    USHORT list_index = 0;
    EPGE_DBG(("PrintEPGSerivceListStatisticDump"));
    for (list_index = 0; list_index < list_count; ++list_index)
    {
        EPGE_DBG(("~~~~~~~~~~~~~~~~~~~~~~~~List index = %d~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",list_index));

        EPGE_DBG(("isValid[%d] listID[%d] filterCount[%d] listCate[%d] listType[%d] listSubType[%d]",
                epg_ser_list[list_index].is_valid, epg_ser_list[list_index].list_id, epg_ser_list[list_index].filter_count,
                epg_ser_list[list_index].list_category, epg_ser_list[list_index].list_type, epg_ser_list[list_index].list_sub_type));
        EPGE_DBG(("listCounter[%d] listSize[%d] numOfValidSer[%d] listMode[%d]",
                epg_ser_list[list_index].list_counter, epg_ser_list[list_index].list_size, epg_ser_list[list_index].num_valid_service,
                epg_ser_list[list_index].list_access_mode));

        EPGE_DBG(("Sort Criteria Type = [%d] Sort Criteria Order = [%d]",
            epg_ser_list->criteria.type, epg_ser_list->criteria.order));

        PrintEPGSerivceFilterDump(epg_ser_list[list_index].service_filter, epg_ser_list[list_index].filter_count);
        EPGE_DBG(("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~"));
    }
#endif
}

#if (defined _DEBUG || defined EPGENGINE_CHANNEL_NO_BASED_SORTING_SUPPORTED)
static STATUS GetChannelNumberAtIndex(_in_ SORT_DATA  *data,_out_ SERVICE_CHANNEL_NUM *chan_num)
{
    STATUS status = ERROR;
    LOCATOR service_locator = {0};
    SERVICE_CHANNEL_NUM fav_start_chan_num = 0;
    USHORT channel_number = ILLEGAL_CHANNEL_NUMBER;

    switch (data->belongs_to)
    {
        case SERVICE_BELONGS_TO_FAVOURITE :
            status = FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(
                        data->main_index, &channel_number, NULL);
            break;

        case SERVICE_BELONGS_TO_BROADCASTER :
            status = DVBSIM_GetServiceLocatorAtIndex(data->main_index, &service_locator);
            break;

        case SERVICE_BELONGS_TO_FTA :
            status = ONSIM_GetServiceLocatorAtIndex(data->main_index, &service_locator,
                        EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED);
            break;

        default :
            break;
    }

    if (status == OK)
    {
        if (data->belongs_to == SERVICE_BELONGS_TO_FAVOURITE)
        {
            if (TRUE == CLIENT_IsFavouriteLCNSupportEnabled())
            {
                if (OK == CLIENT_GetStartFavouriteChannelNumber(&fav_start_chan_num))
                {
                    *chan_num = data->main_index + fav_start_chan_num;
                    status  = OK;
                }
            }
            else
            {
                *chan_num = channel_number;
            }
        }
        else
        {
            status = SERVICEQUERY_GetPseudoChannelNumberFromServLocator(&service_locator , chan_num);
        }
    }

    return status;
}
#endif

/************************LIST CREATION *************************************************************/

static void RemoveDvbCharecter(_in_ UBYTE* str, _out_ UBYTE* cleanName)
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
                break;
                default:
                EPGE_ERROR_DBG(("ERROR ****"));
                break;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR ****"));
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
            cleanName[j] = str[i];
            i++;
            j++;
        }
    }
    cleanName[j]= '\0';
}


#ifdef EPGENGINE_SORTING_SUPPORTED

static STATUS GetFreeSortedDataBaseIndex(_in_ LIST_SORT_TYPE list_type , _out_ UBYTE *db_index)
{
    STATUS status     = ERROR;
    UBYTE  list_index = 0;
    USHORT list_max_size = EPGE_MAX_SORTED_LIST;

    for (list_index = 0; list_index < list_max_size; list_index++)
    {
        if ((f_sorted_list[list_index].list_sort_type == LIST_SORT_TYPE_NONE)|| (f_sorted_list[list_index].list_sort_type == list_type))
        {
            *db_index = list_index;
            status = OK;
            break;
        }
    }

    EPGE_DBG(("GetFreeSortedDataBaseIndex: status[%d] freeIndex[%d]",
        status, list_index));

    return status;
}

static void SortServiceList(_in_ LIST_SORT_TYPE sort_type,UBYTE list_type_mask, _in_ USHORT db_index,
        _in_ CompareService comp_func)
{
    USHORT main_index = 0;
    USHORT list_size = 0;
    USHORT start_index = 0;
    USHORT end_index = 0;
    USHORT bat_end_index=0;

    EPGE_DBG(("SortServiceList: sortType[%d] dbIndex[%d]listTypeMask[0x%x]",
        sort_type, db_index,list_type_mask));

    if (list_type_mask == LIST_TYPE_MASK_ALL)
    {
        /*If BAT services are subset of Other network, no need to sort BAT services*/
        if (FALSE == CLIENT_IsBATServicesSubsetOfOtherNetwork())
            InitDVBSortServiceList(&main_index, &f_sorted_list[db_index]);

        InitONSSortServiceList(&main_index, &f_sorted_list[db_index]);
        InitFavouriteSortServiceList(&main_index, &f_sorted_list[db_index]);

        f_sorted_list[db_index].list_size = list_size = main_index;
        f_sorted_list[db_index].list_sort_type = sort_type;
        end_index = list_size - 1;
        EPGE_DBG(("LIST_TYPE_MASK_ALL SortServiceList  list size = %d ", list_size));
    }
    else if (list_type_mask == (LIST_TYPE_MASK_BROADCASTER_SERVICES | LIST_TYPE_MASK_ONS))
    {
        /*If BAT services are subset of Other network, no need to sort BAT services*/
        if (FALSE == CLIENT_IsBATServicesSubsetOfOtherNetwork())
        {
            InitDVBSortServiceList(&main_index, &f_sorted_list[db_index]);

            /* Check, If  ONS has to be  appened to BAT  */
            if (TRUE == CLIENT_IsONSAppendedToBATInNonSingleSortedDataBase())
            {
                /* Remember the Number of services that are present in BAT   */
                bat_end_index = ( (main_index >= 1) ? main_index - 1: 0 );
            }
        }
        InitONSSortServiceList(&main_index, &f_sorted_list[db_index]);

        f_sorted_list[db_index].list_size = list_size = main_index;
        f_sorted_list[db_index].list_sort_type = sort_type;
        end_index = list_size - 1;

        /* Check, If  ONS has to be  appened to BAT  */
        if (TRUE == CLIENT_IsONSAppendedToBATInNonSingleSortedDataBase())
        {
            /* Override the end_index as number of Bat services so that "sort" function will just sort the BAT services only  */
            end_index  = bat_end_index;
        }

        EPGE_DBG(("(LIST_TYPE_MASK_BROADCASTER_SERVICES | LIST_TYPE_MASK_ONS) SortServiceList  list size = %d ",
            list_size));
    }
    else if (list_type_mask == LIST_TYPE_MASK_FAV)
    {
        main_index = SORTED_FAV_SERVICE_START_INDEX;

        InitFavouriteSortServiceList(&main_index, &f_sorted_list[db_index]);

        list_size = f_sorted_list[db_index].fav_list_size;
        f_sorted_list[db_index].list_size += list_size;
        f_sorted_list[db_index].list_sort_type = sort_type;
        start_index = SORTED_FAV_SERVICE_START_INDEX;
        end_index = start_index + list_size - 1;

        EPGE_DBG(("LIST_TYPE_MASK_FAVSortServiceList  list size = %d f_sorted_list[db_index].list_size= %d fav_list_size = %d",
            list_size,f_sorted_list[db_index].list_size,f_sorted_list[db_index].fav_list_size));
    }
    else
    {
        EPGE_ERROR_DBG(("Invalid list_type_mask !!"));
    }

    if ((list_size >1) && end_index)
    {
        EPGE_DBG(("SortServiceList: Before sorting start_index = %d end_index = %d",start_index,end_index));
        PrintNameList(db_index, start_index, end_index);
        Sort(&f_sorted_list[db_index], start_index, end_index, comp_func);
        EPGE_DBG(("SortServiceList: after sorting"));
        PrintNameList(db_index, start_index, end_index);
    }
}

static void InitDVBSortServiceList(_in_out_ USHORT *main_index,
        _out_ EPG_SERVICE_LIST_SORTED_DATABASE *sorted_list)
{
    USHORT start_index = 0;
    USHORT end_index = 0;
#ifdef FEATURE_HYBRID_SERVICE_LIST
    STATUS status = ERROR;
    EPG_SERVICE_INFO serv_info = {0};
#endif

    end_index = DVBSIM_GetNumberOfService();

    for (start_index = 0; start_index < end_index; ++start_index)
    {
#ifdef FEATURE_HYBRID_SERVICE_LIST
        status = DVBSIM_GetStartAndEndIndex(&start_index, &end_index);
        if (OK != status)
        {
            break;
        }
        DVBSIM_GetEPGServiceInfoAtIndex(start_index, &serv_info);
        if(!( (HYBRID_SERVICE == serv_info.hybrid_serv_info.delivery_type_mask) &&
              (SERVICE_DELIVERY_TYPE_IP == serv_info.hybrid_serv_info.delivery_type) )
           )
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
        {
            sorted_list->data[(*main_index)].belongs_to = SERVICE_BELONGS_TO_BROADCASTER;
            sorted_list->data[(*main_index)].main_index = start_index;
            ++*main_index;
        }
    }

    EPGE_DBG(("InitDVBSortServiceList   end_index = %d and main Index = %d",
        end_index, *main_index));
}

static void InitONSSortServiceList(_in_out_ USHORT *main_index,
        _out_ EPG_SERVICE_LIST_SORTED_DATABASE *sorted_list)
{
    USHORT svc_index = 0;
    SDBM_FILTERED_LIST filtered_list = {0};
    EPG_SERVICE_LIST_FILTER epg_filter = {0};
    LIST_SORT_CRITERIA sort_criteria = {0};
    STATUS status = ERROR;

    USHORT *cache_index  = NULL;
    USHORT num_of_stored_services = 0;

    num_of_stored_services = ONSIM_GetNumberOfStoredServices();

    if (0 < num_of_stored_services)
    {
        cache_index = (USHORT *)APIMalloc(num_of_stored_services * sizeof(USHORT));

        if (NULL != cache_index)
        {
            epg_filter.serv_type_mask = SERV_TYPE_MASK_ALL;
            epg_filter.list_type = EPG_SERVICE_LIST_TYPE_AUTO;
            epg_filter.list_sub_type = EPG_SERVICE_LIST_SUB_TYPE_ALL;

            filtered_list.cache_index = cache_index;
            filtered_list.num_services = num_of_stored_services;

            status = ONSIM_CreateFilteredList(&filtered_list, &epg_filter,
                &sort_criteria);

            if (OK == status)
            {
                for (svc_index = 0; svc_index < filtered_list.num_services;
                    ++svc_index)
                {
                    sorted_list->data[(*main_index)].belongs_to =
                        SERVICE_BELONGS_TO_FTA;
                    sorted_list->data[(*main_index)++].main_index =
                        cache_index[svc_index];
                }
            }
            APIFree(cache_index);
        }
    }

    EPGE_DBG(("InitONSSortServiceList Number of ONS services = %d main Index = %d",
        num_of_stored_services,*main_index));

}

 static void InitFavouriteSortServiceList(_in_out_ USHORT *main_index,
        _out_ EPG_SERVICE_LIST_SORTED_DATABASE *sorted_list)
{
    USHORT fav_index = 0;
    FAVOURITE_SLOTS  fav_slots = {0};

    FAVOURITES_GetNumberOfFavourites(&fav_slots);
    for (fav_index = 0; fav_index < fav_slots.no_of_favourite; ++fav_index)
    {
        sorted_list->data[(*main_index)].belongs_to = SERVICE_BELONGS_TO_FAVOURITE;
        sorted_list->data[(*main_index)].main_index = fav_slots.slots[fav_index];
        ++*main_index;
    }
    sorted_list->fav_list_size = fav_slots.no_of_favourite;

    EPGE_DBG((" InitFavouriteSortServiceList Favourite services = %d and main Index = %d",
        fav_slots.no_of_favourite,*main_index));

}

static void PrintNameList(USHORT db_index, USHORT first, USHORT last)
{
#ifdef _DEBUG
    USHORT count =0;
    USHORT size = MAX_SERVICE_NAME_LEN;
    UBYTE serv_name[MAX_SERVICE_NAME_LEN] = {0};
    SERVICE_CHANNEL_NUM  chan_no = 0;
    USHORT list_max_size = EPGE_MAX_SORTED_LIST;

    EPGE_DBG(("Print Sorted Database List"));

    if (db_index < list_max_size)
    {
        for (count = first; count <= last; count++)
        {
            size = MAX_SERVICE_NAME_LEN;
            SERVICEQUERY_GetServiceNameAtIndex(&f_sorted_list[db_index].data[count], serv_name,&size);
            EPGE_DBG(("PrintNameList   index = %d service name = %s size %d ",count,serv_name,size));
            GetChannelNumberAtIndex(&f_sorted_list[db_index].data[count],&chan_no);

            EPGE_DBG(("loop[%d] index[%d] belongs_to[%d] ch[%d] Name[%s]",
                count,
                f_sorted_list[db_index].data[count].main_index,
                f_sorted_list[db_index].data[count].belongs_to,
                chan_no,
                serv_name));
        }
    }
#endif
}

static void PushToStack( _in_ USHORT  index_a, _in_ USHORT  index_b)
{
    if (f_sort_stack.top == STACKSIZE)
    {
        EPGE_ERROR_DBG((" Stack is FULL  PUSH  FAILED "));
    }
    else
    {
        f_sort_stack.top++;
        f_sort_stack.stack[f_sort_stack.top].low  = index_a;
        f_sort_stack.stack[f_sort_stack.top].high = index_b;
    }
}

static void PopFromStack(_out_ USHORT  *index_a, _out_ USHORT  *index_b)
{
    if (f_sort_stack.top == -1)
    {
        EPGE_ERROR_DBG((" Stack is empty POP FAILED "));
    }
    else
    {
        *index_a = f_sort_stack.stack[f_sort_stack.top].low;
        *index_b = f_sort_stack.stack[f_sort_stack.top].high;
        f_sort_stack.top--;
    }
}

/* This is heart of Sorting logic If sorting is less the size of MAX_THRESH Insertion sort is used id it is
greater than it Quick Sort is Used */

static void Sort(_in_out_ EPG_SERVICE_LIST_SORTED_DATABASE *sort_list, _in_ USHORT index_p,
    _in_ USHORT index_q, _in_ CompareService cmp)
{
    USHORT first       = 0 ;
    USHORT last        = 0 ;
    USHORT splitpoint  = 0 ;
    BOOLEAN loop       = FALSE;

    f_sort_stack.top = -1;

    PushToStack(index_p, index_q);
    while (f_sort_stack.top != -1)
    {
        loop = FALSE;
        PopFromStack(&first, &last);
        while (loop == FALSE)
        {
            EPGE_DBG((" Sort:: first %d last %d ",first,last));
            if (last-first > MAX_THRESH)
            {
                Qsort(sort_list, first, last, &splitpoint, cmp);
                EPGE_DBG((" Sort:: first %d last %d splitpoint %d ",first,last,splitpoint));
                /* push the right side into the stack */
                if ((last - splitpoint) < (splitpoint - first))
                {
                    PushToStack(first, splitpoint-1);
                    first = splitpoint + 1;
                }
                else if (splitpoint > 0)   /* push the left hand side in stack */
                {
                    PushToStack(splitpoint + 1, last);
                    last = splitpoint - 1;
                }
            }
            else
            {
                InsertionSort(sort_list, first, last, cmp);
                loop = TRUE;
            }
        }
    }
}

static void Qsort(_in_ EPG_SERVICE_LIST_SORTED_DATABASE *sort_list, _in_ USHORT first,
    _in_ USHORT last, _out_ USHORT *split, _in_ CompareService cmp)
{
    USHORT  i   = 0;
    USHORT  j   = 0;
    USHORT  mid = 0;
    SORT_DATA    pivot = {0};

    mid = (first + last)/2;

    SwapData(sort_list, first, mid);
    pivot = sort_list->data[first];

    i = first+1;
    j = last;

    while (i < j)
    {
        while ((i < last) && cmp(&(sort_list->data[i]), &pivot) <= 0)
        i++;
        while ((j > first) && cmp(&(sort_list->data[j]), &pivot) > 0)
        j--;
        if (i < j)
        {
           SwapData(sort_list, i, j);
        }
    }

    SwapData(sort_list, j, first);
    *split = j;
}

static void InsertionSort(_in_ EPG_SERVICE_LIST_SORTED_DATABASE *sort_list, _in_ USHORT first,
   _in_ USHORT last, _in_ CompareService cmp)
{
    USHORT loop        = 0;
    USHORT pivot       = 0;
    SORT_DATA  l_data  ={0};

    for (loop = first;loop <= last;loop++)
    {
        l_data = sort_list->data[loop];
        pivot  = loop;
        while ((pivot > first) && ( cmp(&(sort_list->data[pivot-1]), &l_data) > 0))
        {
            sort_list->data[pivot] = sort_list->data[pivot-1];
            pivot--;
        }
        sort_list->data[pivot] = l_data ;
    }
}

static void SwapData(_out_ EPG_SERVICE_LIST_SORTED_DATABASE *sort_list, _in_ USHORT index_a, _in_ USHORT index_b)
{
    SORT_DATA  temp = {0};

    temp = sort_list->data[index_a];
    sort_list->data[index_a] = sort_list->data[index_b];
    sort_list->data[index_b] = temp;
}

#ifdef EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED
static SHORT StringCmp(UBYTE* str1, UBYTE* str2)
{
    UBYTE src                         = 0;
    UBYTE desc                        = 0;
    UBYTE cleanName1[MAX_SERVICE_NAME_LEN]  = {0};
    UBYTE cleanName2[MAX_SERVICE_NAME_LEN]  = {0};

    RemoveDvbCharecter(str1,cleanName1);
    RemoveDvbCharecter(str2,cleanName2);

    while ((cleanName1[src] !='\0') && (cleanName2[desc] !='\0'))
    {
        /* This comparision is Case insensitive So both the charecter should be the UpperCase for comparision */
        cleanName1[src]  = toupper( (int) cleanName1[src]);
        cleanName2[desc] = toupper( (int) cleanName2[desc]);
        if (cleanName1[src] != cleanName2[desc])
        {
            break;
        }
        src++;
        desc++;
    }
    return (cleanName1[src] - cleanName2[desc]);
}

static COMPARE_STATUS CompareServiceName(_in_ SORT_DATA  *index1, _in_ SORT_DATA  *index2)
{
    STATUS   status                       = ERROR;
    UBYTE    serv_name1[MAX_SERVICE_NAME_LEN]   = {0};
    UBYTE    serv_name2[MAX_SERVICE_NAME_LEN]   = {0};
    USHORT   size                         = MAX_SERVICE_NAME_LEN;
    SHORT    ret_status                   = 0;
    COMPARE_STATUS comp_status            = COMPARE_STATUS_EQUAL;

    status  = SERVICEQUERY_GetServiceNameAtIndex(index1, serv_name1, &size);
    size    = MAX_SERVICE_NAME_LEN;
    status |= SERVICEQUERY_GetServiceNameAtIndex(index2, serv_name2, &size);

    if (status == OK)
    {
        ret_status = StringCmp(serv_name1, serv_name2);
        if (ret_status < 0)
        {
           comp_status = COMPARE_STATUS_SMALLER;
        }
        else if (ret_status > 0)
        {
           comp_status = COMPARE_STATUS_GREATER;
        }
    }

    EPGE_DBG(("CompareServiceName:: Service name1  = %s Service name2 %s comp_status %d status %d",
         serv_name1, serv_name2, comp_status,status));
    return comp_status;
}

static void CreateServiceNameDatabase(void)
{
    STATUS status= 0;
    USHORT name_index = 0;
    USHORT num_of_broadcaster_servs = 0;
    LOCATOR service_locator = {0};
    USHORT size = 0;

    memset(f_serv_name_cache, 0x00, (EPGE_DVBSIM_MAX_NUM_SERVICES * sizeof(SERVICE_NAME)));
    num_of_broadcaster_servs = DVBSIM_GetNumberOfService();
    /* This functionality needs to be supported for FEATURE_HYBRID_SERVICE_LIST. As of now there
    is no requirement of Alphabet sorting for FEATURE_HYBRID_SERVICE_LIST, so it is not handled. Once
    we have any project with this requirement it needs to be handled properly. */
    /* Refer to InitDVBSortServiceList for more information on how to handle hybrid service list. */
    for(name_index = 0 ; name_index < num_of_broadcaster_servs; name_index++)
    {
        status = DVBSIM_GetServiceLocatorAtIndex(name_index, &service_locator);
        if (status == OK)
        {
            size = MAX_SERVICE_NAME_LEN;
            ENGAPIDvbSimGetServiceName(&service_locator, f_serv_name_cache[name_index], &size);
            f_serv_name_cache[name_index][MAX_SERVICE_NAME_LEN - 1] = '\0';
        }
    }
}

static BOOLEAN IsSortedListAvailable(LIST_SORT_TYPE list_sort_type)
{
    UBYTE   list_index      = 0;
    BOOLEAN serv_list_found = FALSE;

    for (list_index = 0; (list_index < EPGE_MAX_EPG_SERVICE_LIST) && (!serv_list_found); list_index++)
    {
        if (f_service_list[list_index].is_valid &&
        (f_service_list[list_index].criteria.type == list_sort_type))
        {
            serv_list_found = TRUE;
            break;
        }
    }
    EPGE_DBG(("IsSortedListAvailable: serv_list_found[%d]",serv_list_found));
    return serv_list_found;
}

#endif

#ifdef EPGENGINE_CHANNEL_NO_BASED_SORTING_SUPPORTED
COMPARE_STATUS CompareServiceNumber(_in_ SORT_DATA  *index1, _in_ SORT_DATA *index2)
{
    STATUS  status                          = ERROR;
    SERVICE_CHANNEL_NUM service_chan_num_1  = 0;
    SERVICE_CHANNEL_NUM service_chan_num_2  = 0;
    COMPARE_STATUS comp_status              = COMPARE_STATUS_EQUAL;

    status = GetChannelNumberAtIndex(index1 ,&service_chan_num_1);
    status |=GetChannelNumberAtIndex(index2 ,&service_chan_num_2);

    if (status == OK)
    {
        if (service_chan_num_1 < service_chan_num_2)
        {
            comp_status = COMPARE_STATUS_SMALLER;
        }
        else if (service_chan_num_1 > service_chan_num_2)
        {
            comp_status = COMPARE_STATUS_GREATER;
        }
    }
    EPGE_DBG(("CompareServiceNumber:: service_chan_num_1= %d   service_chan_num_2 = %d comp_status = %d status %d",
            service_chan_num_1, service_chan_num_2, comp_status,status));
    return comp_status;
}

#endif /*EPGENGINE_CHANNEL_NO_BASED_SORTING_SUPPORTED*/

#endif /*EPGENGINE_SORTING_SUPPORTED*/

static void PrintServiceList(EPG_SERVICE_LIST *serv_list)
{
#ifdef _DEBUG
    USHORT count = 0;
    STATUS status = ERROR;
    EPG_SERVICE_INFO serv_info = {0};

    EPGE_DBG(("---PrintServiceList---ENTRY"));

    for (count = 0; count <= serv_list->list_size; count++)
    {
        status  = ENGAPIServiceQueryGetServiceInfoAtIndex (serv_list->list_id,
                    count, &serv_info);

        EPGE_DBG(("PrintNameList   index = %d pseudo_ch: %d, actual_channel_num: %d ",
            count,serv_info.pseudo_ch,serv_info.actual_channel_num));
    }
    EPGE_DBG(("---PrintServiceList---END"));
#endif
}

/*Mathod finds the service in fav EPG service list with respect to input param pseudo_ch and
returns the correspondig service_index*/
static BOOLEAN FindServiceInFavEPGServiceListFromChannelNumber(
    _in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ UBYTE list_id , _out_ USHORT *service_index)
{
    LIST_SET *list = NULL;
    BOOLEAN found = FALSE;
    USHORT sort_index = 0;
    USHORT service_count = 0;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;

    EPGE_DBG(("FindServiceInFavEPGServiceListFromChannelNumber: pseudo_ch[%d]",pseudo_ch));

    list = &f_service_list[list_id].list;

    if (list->favourite_serv_list.filter_fav_list!= NULL)
    {
        for (service_count = 0; service_count < list->favourite_serv_list.filter_fav_list->list_size;
            service_count++)
        {
            sort_index = SERVICE_INDEX(list->favourite_serv_list.filter_fav_list->mark_cache_index[service_count]);
            if (f_service_list[list_id].criteria.type != LIST_SORT_TYPE_NONE)
            {
                sort_index = f_service_list[list_id].sorted_db->data[sort_index].main_index;
            }
            FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(sort_index,
                &channel_num, NULL);
            if (pseudo_ch == channel_num)
            {
                *service_index  = service_count;
                found = TRUE;
                break;
            }
        }
    }
    EPGE_DBG(("FindServiceInFavEPGServiceListFromChannelNumber : returned : found[%d]",found));
    return found;
}

/*Mathod finds the service in block EPG service list with respect to input param pseudo_ch and
returns the correspondig service_index*/
static BOOLEAN FindServiceInBlockEPGServiceListFromChannelNumber(
    _in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ UBYTE list_id , _out_ USHORT *service_index)
{
    LIST_SET *list = NULL;
    BOOLEAN found = FALSE;
    USHORT service_count = 0;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;

    EPGE_DBG(("FindServiceInBlockEPGServiceListFromChannelNumber: pseudo_ch[%d]",pseudo_ch));

    list = &f_service_list[list_id].list;

    if (list->block_serv_list.filter_block_list!= NULL)
    {
        for (service_count = 0; service_count < list->block_serv_list.filter_block_list->list_size;
            service_count++)
        {
            BLOCKED_GetChannelNumberFromServiceIndex(service_count, &channel_num, list->block_serv_list.filter_block_list);
            if (pseudo_ch == channel_num)
            {
                *service_index  = service_count;
                found = TRUE;
                break;
            }
        }
    }
    EPGE_DBG(("FindServiceInBlockEPGServiceListFromChannelNumber : returned : found[%d]",found, service_index));
    return found;
}

/*Method checks whether LCN support is enabled or not. and if the LCN support is enabled then
it gets the actual_chan_num and serv_loc of that channel and returns channel found status*/
static BOOLEAN IsFavLCNChannel(_in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id,
    _out_ SERVICE_CHANNEL_NUM *actual_chan_num, _out_ LOCATOR *serv_loc)
{
    STATUS status = ERROR;
    BOOLEAN ch_found = FALSE;
    BOOLEAN find_nearest_serv = FALSE;
    USHORT slot_index = 0;
    UBYTE user_id = 0;

    status = GetUserIDFromListID(list_id, &user_id);

    if ((OK == status) && (TRUE == FAVOURITES_IsFavLCN(chan_num, user_id, &slot_index)))
    {
        status = FAVOURITES_GetActualChannelNumber(slot_index, actual_chan_num,
            find_nearest_serv, &ch_found);
        if (status == OK)
        {
            ch_found = TRUE;
            status = DVBSIM_GetServiceLocatorFromActualChannelNumber(*actual_chan_num,
                serv_loc, find_nearest_serv);
        }
    }
    return ch_found;
}

static USHORT MarkFirstNNonStoredItems(_in_ UBYTE list_id, _in_ USHORT size)
{
    EPG_SERVICE_LIST_CATEGORY list_cat = EPG_SERVICE_LIST_CATEGORY_NONE;
    EPG_SERVICE_INFO    epg_serv_info  = {{0}};
    USHORT marked_services      = 0;
    USHORT list_size            = 0;
    USHORT service_index        = 0;
    USHORT slot                 = 0;
    USHORT mark_unmark_result   = LIST_MARK_FAIL;
    BOOLEAN is_stored = TRUE;
    STATUS status = ERROR;

    list_cat = f_service_list[list_id].list_category;
    list_size   = f_service_list[list_id].list_size;

    EPGE_DBG(("MarkFirstNNonStoredItems: List ID[%d] List Cat[%d] List Size[%d] Req.Size[%d]",
        list_id, list_cat, list_size, size));

    if ((list_size > 0) && (f_service_list[list_id].is_valid == TRUE)
        && (f_service_list[list_id].criteria.type == LIST_SORT_TYPE_NONE)
        && (list_cat == EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH))
    {
        for (service_index = 0; service_index < list_size; service_index++)
        {
            status = ENGAPIServiceQueryGetServiceInfoAtIndex(list_id,
                service_index, &epg_serv_info);

            if (status == OK)
            {
                is_stored = ENGAPIOnSimIsOtherNetworkServiceStored(
                    &epg_serv_info.serv_locator, 0, &slot);

                if (is_stored == FALSE)
                {
                    mark_unmark_result = MarkUnmarkService(service_index,
                        list_id, LIST_MARK_TYPE_MARKED);

                    if (mark_unmark_result == LIST_MARK_SUCCESS)
                    {
                        marked_services++;

                        if (marked_services == size)
                        {
                            EPGE_DBG(("MarkFirstNNonStoredItems: Size Reached Marked Service Count[%d]",
                                marked_services));
                            break;
                        }
                    }
                }
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MarkFirstNNonStoredItems::List category does not supported"));
    }

    return marked_services;
}

static BOOLEAN GetServiceMarkedState(_in_ USHORT service_index,
    _in_ UBYTE list_id)
{
    BOOLEAN     is_marked_service   = FALSE;
    USHORT      mark_cache_index    = 0;
    LIST_SET    *list               = NULL;
    EPG_SERVICE_LIST_CATEGORY list_cat = EPG_SERVICE_LIST_CATEGORY_NONE;

    EPGE_DBG(("GetServiceMarkedState: Service Index[%d] List ID[%d]",
        service_index, list_id));

    if ((f_service_list[list_id].list_size > 0)
        && (service_index < f_service_list[list_id].list_size)
        && (f_service_list[list_id].is_valid == TRUE))
    {
        list = &f_service_list[list_id].list;
        list_cat = f_service_list[list_id].list_category;

        EPGE_DBG(("GetServiceMarkedState: List Category[%d]", list_cat));

        switch (list_cat)
        {
            case EPG_SERVICE_LIST_CATEGORY_GENERAL:
            {
                mark_cache_index = FindCacheIndexInGenServiceListAtIndex(service_index,
                    list_id);
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            {
                mark_cache_index = list->favourite_serv_list.filter_fav_list->mark_cache_index[service_index];
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            {
                mark_cache_index = list->block_serv_list.filter_block_list->mark_cache_index[service_index];
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES:
            {
                mark_cache_index = list->auto_favourite_serv_list.filter_auto_fav_list->channel_num[service_index];
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE:
            {
                mark_cache_index = list->category_serv_list.filter_cat_list->mark_cache_index[service_index];
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH:
            {
                mark_cache_index = list->other_nw_search_list.filtered_ons_list->mark_cache_index[service_index];
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            {
                mark_cache_index = list->other_nw_stored_list.filtered_ons_list->mark_cache_index[service_index];
            }
                break;

            default:
                EPGE_ERROR_DBG(("GetServiceMarkedState:: List category does not supported"));
                break;

        }
    }

    is_marked_service = GET_MARK_STATE(mark_cache_index);

    EPGE_DBG(("GetServiceMarkedState: Catch Ixt[%d] at[%d] Marked State[%d]",
        mark_cache_index, service_index, is_marked_service));

    return is_marked_service;
}

static USHORT FindCacheIndexInGenServiceListAtIndex(_in_ USHORT service_index,
    _in_ UBYTE list_id)
{
    STATUS status = ERROR;
    GENERAL_EPG_SERVICE_SUB_LIST *gen_epg_sub_list = NULL;
    USHORT list_service_idx = 0;
    USHORT mark_cache_index = 0;

    EPGE_DBG(("FindCacheIndexInGenServiceListAtIndex: Service Index[%d] List ID[%d]",
        service_index, list_id));

    status = getGeneralEpgServiceSubList(list_id, service_index,
        &gen_epg_sub_list, &list_service_idx);

    if (status == OK)
    {
        switch ( gen_epg_sub_list->type )
        {
            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER:
            {
                mark_cache_index = gen_epg_sub_list->filt_list.filtered_broadcaster_list->mark_cache_index[list_service_idx];
            }
                break;

            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED:
            {
                mark_cache_index = gen_epg_sub_list->filt_list.filtered_ons_list->mark_cache_index[list_service_idx];
            }
                break;

            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV:
            {
                mark_cache_index = gen_epg_sub_list->filt_list.filtered_fav_list->mark_cache_index[list_service_idx];
            }
                break;

            default:
                EPGE_ERROR_DBG(("FindCacheIndexInGenServiceListAtIndex:: List category does not supported"));
                break;
        }

        EPGE_DBG(("FindCacheIndexInGenServiceListAtIndex: Catch Index[%d] At[%d]",
            mark_cache_index, list_service_idx));
    }

    return mark_cache_index;
}

static USHORT MarkUnmarkService(_in_ USHORT service_index, _in_ UBYTE list_id,
    _in_ UBYTE mark_id)
{
    STATUS   status = ERROR;
    LIST_SET *list  = NULL;
    EPG_SERVICE_LIST_CATEGORY list_cat = EPG_SERVICE_LIST_CATEGORY_NONE;
    USHORT mark_cache_index     = 0;
    USHORT mark_unmark_result   = LIST_MARK_FAIL;
    USHORT list_size            = 0;

    list = &f_service_list[list_id].list;
    list_cat = f_service_list[list_id].list_category;
    list_size   = f_service_list[list_id].list_size;

    EPGE_DBG(("MarkUnmarkService: Service Index[%d] List ID[%d] List Size[%d] Mark ID[%d]",
        service_index, list_id, list_size, mark_id));

    if ((list != NULL) && (service_index < list_size))
    {
        switch (list_cat)
        {
            case EPG_SERVICE_LIST_CATEGORY_GENERAL:
            {
                status = MarkUnmarkServiceInGeneralServiceList(service_index,
                    list_id, mark_id);
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            {
                mark_cache_index = SET_MARK_STATE(list->favourite_serv_list.filter_fav_list->mark_cache_index[service_index],
                    mark_id);
                list->favourite_serv_list.filter_fav_list->mark_cache_index[service_index] = mark_cache_index;
                status = OK;
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            {
                mark_cache_index = SET_MARK_STATE(list->block_serv_list.filter_block_list->mark_cache_index[service_index],
                    mark_id);
                list->block_serv_list.filter_block_list->mark_cache_index[service_index] = mark_cache_index;
                status = OK;
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES:
            {
                mark_cache_index = SET_MARK_STATE(list->auto_favourite_serv_list.filter_auto_fav_list->channel_num[service_index],
                    mark_id);
                list->auto_favourite_serv_list.filter_auto_fav_list->channel_num[service_index] = mark_cache_index;
                status = OK;
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE:
            {
                mark_cache_index = SET_MARK_STATE(list->category_serv_list.filter_cat_list->mark_cache_index[service_index],
                    mark_id);
                list->category_serv_list.filter_cat_list->mark_cache_index[service_index] = mark_cache_index;
                status = OK;
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH:
            {
                mark_cache_index = SET_MARK_STATE(list->other_nw_search_list.filtered_ons_list->mark_cache_index[service_index],
                    mark_id);
                list->other_nw_search_list.filtered_ons_list->mark_cache_index[service_index] = mark_cache_index;
                status = OK;
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            {
                mark_cache_index = SET_MARK_STATE(list->other_nw_stored_list.filtered_ons_list->mark_cache_index[service_index],
                    mark_id);
                list->other_nw_stored_list.filtered_ons_list->mark_cache_index[service_index] = mark_cache_index;
                status = OK;
            }
                break;

            default:
                EPGE_ERROR_DBG(("MarkUnmarkService:: List category does not supported"));
                break;
        }

        EPGE_DBG(("MarkUnmarkService: Catch Index[%d] At[%d]", mark_cache_index,
            service_index));
    }

    if (status == OK)
    {
        mark_unmark_result = LIST_MARK_SUCCESS;
    }

    return mark_unmark_result;
}

static STATUS MarkUnmarkServiceInGeneralServiceList(_in_ USHORT service_index,
    _in_ UBYTE list_id, _in_ UBYTE mark_id)
{
    STATUS status = ERROR;
    GENERAL_EPG_SERVICE_SUB_LIST *gen_epg_sub_list = NULL;
    USHORT list_service_idx = 0;
    USHORT mark_cache_index = 0;
    BOOLEAN is_fav_filter   = TRUE;

    is_fav_filter = IsGeneralListHasFavFilter(list_id);

    EPGE_DBG(("MarkUnmarkServiceInGeneralServiceList: Service Index[%d] List ID[%d] Mark ID[%d] Fav Filter[%d]",
        service_index, list_id, mark_id, is_fav_filter));

    if (TRUE != is_fav_filter)
    {
        status = getGeneralEpgServiceSubList(list_id, service_index,
            &gen_epg_sub_list, &list_service_idx);

        if (status == OK)
        {
            switch (gen_epg_sub_list->type)
            {
                case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER:
                {
                    mark_cache_index = SET_MARK_STATE(gen_epg_sub_list->filt_list.filtered_broadcaster_list->mark_cache_index[list_service_idx],
                        mark_id);
                    gen_epg_sub_list->filt_list.filtered_broadcaster_list->mark_cache_index[list_service_idx] = mark_cache_index;
                }
                    break;

                case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED:
                {
                    mark_cache_index = SET_MARK_STATE(gen_epg_sub_list->filt_list.filtered_ons_list->mark_cache_index[list_service_idx],
                        mark_id);
                    gen_epg_sub_list->filt_list.filtered_ons_list->mark_cache_index[list_service_idx] = mark_cache_index;
                }
                    break;

                default:
                    EPGE_ERROR_DBG(("MarkUnmarkServiceInGeneralServiceList:: List category does not supported"));
                    status = ERROR;
                    break;
            }
        }
    }

    return status;
}

static USHORT MarkUnmarkAllService(_in_ UBYTE list_id, _in_ UBYTE mark_id)
{
    USHORT  service_index       = 0;
    USHORT  list_size           = 0;
    USHORT  mark_unmark_count   = 0;
    USHORT  mark_unmark_result  = LIST_MARK_FAIL;

    list_size = f_service_list[list_id].list_size;

    EPGE_DBG(("MarkUnmarkAllService: List ID[%d] List Size[%d] Mark ID[%d]",
        list_id, list_size, mark_id));

    if ((list_size > 0) && (f_service_list[list_id].is_valid == TRUE)
        && (f_service_list[list_id].criteria.type == LIST_SORT_TYPE_NONE))
    {
        for (service_index = 0; service_index < list_size; service_index++)
        {
            mark_unmark_result = MarkUnmarkService(service_index, list_id,
                mark_id);

            if (mark_unmark_result == LIST_MARK_SUCCESS)
            {
                mark_unmark_count++;
            }
        }
    }

    return mark_unmark_count;
}

static STATUS CopyToFavouriteList(_in_ UBYTE dst_list_id, _in_ UBYTE src_list_id,
    _in_ USHORT oper_mask, _out_ USHORT *num_copied_services)
{
    STATUS  status          = ERROR;
    UBYTE   dst_list_type   = EPG_SERVICE_LIST_TYPE_NONE;
    UBYTE   src_list_type   = EPG_SERVICE_LIST_TYPE_NONE;
    UBYTE   src_user_id     = ILLEGAL_USER_ID;
    UBYTE   dst_user_id     = ILLEGAL_USER_ID;
    USHORT  service_index   = 0;
    USHORT  mark_cache_index     = 0;
    EPG_SERVICE_LIST_CATEGORY src_list_cat = EPG_SERVICE_LIST_CATEGORY_NONE;

    src_list_cat    = f_service_list[src_list_id].list_category;

    EPGE_DBG(("CopyToFavouriteList: Src.List Cat[%d]", src_list_cat));

    if (num_copied_services != NULL)
    {
        switch (src_list_cat)
        {
            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            {
                src_user_id = f_service_list[src_list_id].list.favourite_serv_list.filter_fav_list->user_id;
                dst_user_id = f_service_list[dst_list_id].list.favourite_serv_list.filter_fav_list->user_id;

                dst_list_type   = f_service_list[dst_list_id].list_type;
                src_list_type   = f_service_list[src_list_id].list_type;

                EPGE_DBG(("CopyToFavouriteList: Dst.List Type[%d] Src.List Type[%d] Dst.User ID[%d] Src.User ID[%d]",
                    dst_list_type, src_list_type, dst_user_id, src_user_id));

                if ((dst_list_type == src_list_type) && (dst_user_id != src_user_id) &&
                    (src_user_id != ALL_USER_ID) && (dst_user_id != ALL_USER_ID))
                {
                    for (service_index = 0; service_index < f_service_list[src_list_id].list.favourite_serv_list.filter_fav_list->list_size;
                        service_index++)
                    {
                        mark_cache_index = f_service_list[src_list_id].list.favourite_serv_list.filter_fav_list->mark_cache_index[service_index];

                        EPGE_DBG(("CopyToFavouriteList: Catch Index[%d] At[%d]",
                            mark_cache_index, service_index));

                        status = CopyService(dst_list_id, src_list_id, oper_mask,
                            service_index, mark_cache_index, num_copied_services);

                        if (status == ERROR)
                        {
                            EPGE_DBG(("CopyToFavouriteList: Service Copy failed"));
                            break;
                        }
                    }
                }
                else
                {
                    EPGE_DBG(("CopyToFavouriteList: Failed to copy services"));
                }
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_GENERAL:
            {
                status = CopyServicesFromGenericList(dst_list_id, src_list_id,
                    oper_mask, num_copied_services);
            }
                break;

            default:
                EPGE_ERROR_DBG(("CopyToFavouriteList:: List category does not supported"));
                break;
        }

        EPGE_DBG(("CopyToFavouriteList: Copied Services Count[%d]", *num_copied_services));
    }

    return status;
}

static STATUS CopyToBlockedList(_in_ UBYTE dst_list_id,
    _in_ UBYTE src_list_id, _in_ USHORT oper_mask, _out_ USHORT *num_copied_services)
{
    STATUS  status          = ERROR;
    EPG_SERVICE_LIST_TYPE       dst_list_type   = f_service_list[dst_list_id].list_type;
    EPG_SERVICE_LIST_TYPE       src_list_type   = f_service_list[src_list_id].list_type;
    EPG_SERVICE_LIST_CATEGORY   src_list_cat    = f_service_list[src_list_id].list_category;

    EPGE_DBG(("CopyToBlockedList: SrcList Cat[%d] DstList Type[%d] SrcList Type[%d]",
        src_list_cat, dst_list_type, src_list_type));

    if ((dst_list_type == src_list_type) && (num_copied_services != NULL))
    {
        switch (src_list_cat)
        {
            case EPG_SERVICE_LIST_CATEGORY_GENERAL:
            {
                status = CopyServicesFromGenericList(dst_list_id, src_list_id,
                    oper_mask, num_copied_services);
            }
                break;

            default:
                EPGE_ERROR_DBG(("CopyToBlockedList:: List category does not supported"));
                break;
        }
    }

    return status;
}

static STATUS CopyToOnsStoredList(_in_ UBYTE source_list_id,
    _in_ USHORT oper_mask, _out_ USHORT  *copied_services)
{
    STATUS  status = ERROR;
    UBYTE   src_list_cat    = f_service_list[source_list_id].list_category;

    EPGE_DBG(("CopyToOnsStoredList: SrcList cat[%d]", src_list_cat));

    if ((copied_services != NULL)
        && (src_list_cat == EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH))
    {
        *copied_services = ONSIM_CopyServices(
            f_service_list[source_list_id].list.other_nw_search_list.filtered_ons_list,
            oper_mask);

        status = OK;
    }

    return status;
}

static STATUS CopyServicesFromGenericList(_in_ UBYTE dst_list_id,
    _in_ UBYTE src_list_id, _in_ USHORT oper_mask, _out_ USHORT *num_copied_services)
{
    STATUS  status          = ERROR;
    USHORT  serv_index      = 0;
    USHORT  list_serv_index = 0;
    USHORT  mark_cache_index     = 0;
    GENERAL_EPG_SERVICE_SUB_LIST *gen_epg_sub_list = NULL;
    BOOLEAN is_fav_filter   = TRUE;
    UBYTE   sub_list_type   = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_NONE;

    is_fav_filter = IsGeneralListHasFavFilter(src_list_id);

    EPGE_DBG(("CopyServicesFromGenericList: FavFilterInGenericList[%d]",
        is_fav_filter));

    if (TRUE != is_fav_filter)
    {
        for (serv_index = 0; serv_index < f_service_list[src_list_id].list_size; serv_index++)
        {
            status = getGeneralEpgServiceSubList(src_list_id,
                serv_index, &gen_epg_sub_list, &list_serv_index);

            if (status == OK)
            {
                sub_list_type = gen_epg_sub_list->type;

                EPGE_DBG(("CopyServicesFromGenericList: SubList Type[%d]",
                    sub_list_type));

                switch (sub_list_type)
                {
                    case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER:
                    {
                        mark_cache_index = gen_epg_sub_list->filt_list.filtered_broadcaster_list->mark_cache_index[list_serv_index];

                        EPGE_DBG(("CopyServicesFromGenericList: Catch Index[%d] At[%d]",
                            mark_cache_index, list_serv_index));

                        status = CopyService(dst_list_id, src_list_id, oper_mask,
                            serv_index, mark_cache_index, num_copied_services);

                        if (status == ERROR)
                        {
                            EPGE_DBG(("CopyServicesFromGenericList: Service Copy failed"));
                            break;
                        }
                    }
                        break;

                    case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED:
                    {
                        mark_cache_index = gen_epg_sub_list->filt_list.filtered_ons_list->mark_cache_index[list_serv_index];

                        status = CopyService(dst_list_id, src_list_id, oper_mask,
                            serv_index, mark_cache_index, num_copied_services);

                        if (status == ERROR)
                        {
                            EPGE_DBG(("CopyServicesFromGenericList: Service Copy failed"));
                            break;
                        }
                    }
                        break;

                    default:
                        EPGE_ERROR_DBG(("CopyServicesFromGenericList:: List category does not supported"));
                        status = ERROR;
                        break;
                }
            }
        }
    }

    return status;
}

static BOOLEAN IsGeneralListHasFavFilter(_in_ UBYTE list_id)
{
    BOOLEAN has_fav_filter  = FALSE;
    USHORT  filter_index    = 0;

    if (CLIENT_IsFavouriteLCNSupportEnabled() == TRUE)
    {
        for (filter_index = 0; filter_index < f_service_list[list_id].filter_count; filter_index++)
        {
            if (f_service_list[list_id].service_filter[filter_index].fav_user_id_mask != 0)
            {
                has_fav_filter = TRUE;
                break;
            }
        }
    }

    return has_fav_filter;
}

static STATUS CopyService(_in_ UBYTE dst_list_id, _in_ UBYTE src_list_id,
    _in_ USHORT oper_mask, _in_ USHORT src_svc_index, _in_ USHORT mark_cache_index,
    _out_ USHORT *num_copied_services)
{
    STATUS                  status          = OK;
    EPG_SERVICE_INFO        serv_info       = {{0}};
    EPG_SERVICE_LIST_TYPE   dst_list_type   = EPG_SERVICE_LIST_TYPE_NONE;
    USHORT                  dst_svc_index   = INVALID_SERVICE_INDEX;
    BOOLEAN                 is_marked       = FALSE;

    if (mark_cache_index != INVALID_CACHE_INDEX)
    {
        is_marked = IS_SERVICE_MARKED(mark_cache_index);

        if ((IS_ALL_COPY(oper_mask))
            || ((IS_ONLY_MARKED_COPY(oper_mask)) && (is_marked == TRUE)))
        {
            status = ENGAPIServiceQueryGetServiceInfoAtIndex(src_list_id,
                src_svc_index, &serv_info);

            dst_list_type = f_service_list[dst_list_id].list_type;

            EPGE_DBG(("CopyService: Dst.List Type[%d]", dst_list_type));

            if (dst_list_type == EPG_SERVICE_LIST_TYPE_MANUAL)
            {
                dst_svc_index = ENGAPIServiceQueryGetFirstFreeSlot(dst_list_id);
            }
            else
            {
                dst_svc_index =  f_service_list[dst_list_id].list_size;
            }

            if ((dst_svc_index != INVALID_SERVICE_INDEX) && (status == OK))
            {
                status = ENGAPIServiceQueryAddService(dst_list_id, dst_svc_index,
                    &serv_info.serv_locator, serv_info.actual_channel_num);

                EPGE_DBG(("CopyService: ENGAPIServiceQueryAddService status[%d]",
                    status));

                if (status == OK)
                {
                    (*num_copied_services)++;
                }
            }
        }
    }

    return status;
}

static STATUS GetUserIDFromListID (_in_ UBYTE list_id, _out_ UBYTE *user_id)
{
    STATUS status = ERROR;
    UBYTE count = 0;
    GENERAL_EPG_SERVICE_SUB_LIST *gen_epg_sub_list = NULL;

    switch(f_service_list[list_id].list_category)
    {
        case EPG_SERVICE_LIST_CATEGORY_GENERAL:
        {
            for (count = 0; count < MAX_NUM_GENERAL_SUB_LIST; ++count)
            {
                gen_epg_sub_list = &(f_service_list[list_id].list.general_serv_list.sub_list[count]);
                if (gen_epg_sub_list->type == GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV)
                {
                    *user_id = gen_epg_sub_list->filt_list.filtered_fav_list->user_id;
                    status = OK;
                    break;
                }
            }
        }
          break;
        case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
        {
            *user_id = f_service_list[list_id].list.favourite_serv_list.filter_fav_list->user_id;
            status = OK;
        }
          break;
        default:
            EPGE_ERROR_DBG(("GetUserIDFromListID::Invalid Category"));
            break;
    }

    EPGE_DBG(("GetUserIDFromListID:: list id = %d  user id = %d, status %d",
                list_id, *user_id, status));

    return status;
}

static BOOLEAN FindServiceByValidChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
    _in_ UBYTE list_id , _out_ USHORT *service_index)
{
    STATUS status = ERROR;
    BOOLEAN is_found = FALSE;
    LOCATOR serv_loc = {0};
    BOOLEAN find_nearest_serv = FALSE;
    SERVICE_CHANNEL_NUM actual_chan_num = ILLEGAL_CHANNEL_NUMBER;

    switch(f_service_list[list_id].list_category)
    {
        case EPG_SERVICE_LIST_CATEGORY_GENERAL:
            if ((IsFavLCNChannel(chan_num, list_id, &actual_chan_num, &serv_loc) == TRUE)
                && (TRUE == isFavouriteFilterSet(list_id)))
            {
                if(f_service_list[list_id].criteria.type == LIST_SORT_TYPE_NONE)
                {
                    is_found = FindServiceInGeneralFavouriteEPGServiceList(serv_loc,
                        list_id, service_index);
                }
                else
                {
                    is_found = FindServiceInSortedGeneralFavouriteEPGServiceList(
                        actual_chan_num, list_id, service_index);
                }
            }
            else
            {
                status = DVBSIM_GetServiceLocatorFromActualChannelNumber(
                    chan_num, &serv_loc, find_nearest_serv);
                if (OK == status)
                {
                    is_found = ENGAPIServiceQueryFindService(serv_loc, list_id, service_index);
                }
            }
            break;

        case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            /*When FAV LCN is enabled, and a service is queried with channel number, the channel
            number should be LCN number and not the actual channel number. If the channel
            number is not LCN in FAV list, then the project does not have LCN support.*/
            if (IsFavLCNChannel(chan_num, list_id, &actual_chan_num, &serv_loc) == TRUE)
            {
                is_found = FindServiceInFavouriteEPGServiceList(serv_loc, list_id,
                    service_index);
            }
            else if (FALSE == CLIENT_IsFavouriteLCNSupportEnabled())
            {
                status = DVBSIM_GetServiceLocatorFromActualChannelNumber(
                    chan_num, &serv_loc, find_nearest_serv);
                if (OK == status)
                {
                    is_found = ENGAPIServiceQueryFindService(serv_loc, list_id, service_index);
                }
            }
            break;

        case EPG_SERVICE_LIST_CATEGORY_BLOCK:
        case EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE:
        case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH:
        case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
        case EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES:
        case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
            status = DVBSIM_GetServiceLocatorFromActualChannelNumber(chan_num,
                &serv_loc, find_nearest_serv);
            if (OK == status)
            {
                is_found = ENGAPIServiceQueryFindService(serv_loc, list_id, service_index);
            }
            break;

        default:
            EPGE_ERROR_DBG(("FindServiceByValidChannelNumber: Invalid list category"));
    }

    EPGE_DBG(("FindServiceByValidChannelNumber:: service_index = %d, is_found %d",
                *service_index, is_found));
    return is_found;
}


static BOOLEAN FindServiceByInvalidChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id , _out_ USHORT *service_index)
{
    BOOLEAN is_found = FALSE;
    switch(f_service_list[list_id].list_category)
    {
        case EPG_SERVICE_LIST_CATEGORY_GENERAL:
            is_found = FindServiceInGeneralEPGServiceListFromChannelNumber(chan_num,
                list_id, service_index);
            break;
        case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            is_found = FindServiceInFavEPGServiceListFromChannelNumber(chan_num,
                list_id, service_index);
            break;
        case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            is_found = FindServiceInBlockEPGServiceListFromChannelNumber(chan_num,
                list_id, service_index);
            break;
        default:
            EPGE_ERROR_DBG(("FindServiceByInvalidChannelNumber: Invalid list category"));
    }

    EPGE_DBG(("FindServiceByInvalidChannelNumber:: service_index = %d, is_found %d",
                *service_index, is_found));

    return is_found;
}

static void DestroyGeneralEPGServiceList(_in_ UBYTE list_id)
{
    USHORT sub_list_index = 0;

    EPGE_DBG(("DestroyGeneralEPGServiceList:list_id[%d]", list_id));

    for(sub_list_index = 0;sub_list_index < MAX_NUM_GENERAL_SUB_LIST; ++sub_list_index)
    {
        switch(f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].type)
        {
            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER:
                if(f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list!= NULL)
                {
                    f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list->num_services = 0;
                    f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list->in_use = FALSE;
                    f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_broadcaster_list = NULL;
                }
                else
                {
                    EPGE_ERROR_DBG(("DestroyGeneralEPGServiceList::Sub List type %d is NULL",
                            f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].type));
                }
                break;
            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED:
                if(f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list != NULL)
                {
                    f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list->num_services = 0;
                    f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list->in_use = FALSE;
                    f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list = NULL;
                }
                else
                {
                    EPGE_ERROR_DBG(("DestroyGeneralEPGServiceList::Sub List type %d is NULL",
                            f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].type));
                }
                break;
            case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV:
                if (f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_fav_list != NULL)
                {
                    f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_fav_list->num_valid_service = 0;
                    f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_fav_list->in_use = FALSE;
                    f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_fav_list = NULL;
                }
                else
                {
                    EPGE_ERROR_DBG(("DestroyGeneralEPGServiceList::Sub List type %d is NULL",
                            f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].type));
                }
                break;
            default:
                EPGE_ERROR_DBG(("DestroyGeneralEPGServiceList::Sub List type does not match"));
                break;
        }
        f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].num_service = 0;
        f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].type = GENERAL_EPG_SERVICE_LIST_SUB_TYPE_NONE;
    }
}

/*[ULive01264002]In FindService, we use the actual channel number & locator from the service object passed by EPG but
 in FindServiceByValidChannelNumber, we extract the actual channel number & locator from the pseudo channel number to find the service index*/
static BOOLEAN FindService(_in_ EPG_SERVICE_INFO *serv_info, _in_ UBYTE list_id, _out_ USHORT *service_index)
{
    USHORT channel_index = 0;
    UBYTE user_id = 0;
    BOOLEAN is_found = FALSE;

    switch(f_service_list[list_id].list_category)
    {
        case EPG_SERVICE_LIST_CATEGORY_GENERAL:
            if ((TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(serv_info->pseudo_ch)) &&
                  (TRUE == isFavouriteFilterSet(list_id)))
            {
                if(f_service_list[list_id].criteria.type == LIST_SORT_TYPE_NONE)
                {
                    is_found = FindServiceInGeneralFavouriteEPGServiceList(serv_info->serv_locator,
                        list_id, service_index);
                }
                else
                {
                    is_found = FindServiceInSortedGeneralFavouriteEPGServiceList(
                        serv_info->actual_channel_num, list_id, service_index);
                }
            }
            else
            {
                is_found = ENGAPIServiceQueryFindService(serv_info->serv_locator, list_id, service_index);
            }
            break;

        case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            /*When FAV LCN is enabled, and a service is queried with channel number, the channel
            number should be LCN number and not the actual channel number. If the channel
            number is not LCN in FAV list, then the project does not have LCN support.*/
            user_id = f_service_list[list_id].list.favourite_serv_list.filter_fav_list->user_id;
            if(TRUE == CLIENT_IsFavPseudoNumberRangeDifferent())
	    {
		 channel_index = serv_info->pseudo_ch;
	    }
	    else
	    {
              channel_index = serv_info->pseudo_ch + (user_id * ENGAPIFavouritesUserMaxNumOfFavServices());
	    }

            if (TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(channel_index))
            {
                is_found = FindServiceInFavouriteEPGServiceList(serv_info->serv_locator, list_id,
                        service_index);
            }
            else if (FALSE == CLIENT_IsFavouriteLCNSupportEnabled())
            {
                is_found = ENGAPIServiceQueryFindService(serv_info->serv_locator, list_id, service_index);
            }
            break;

        case EPG_SERVICE_LIST_CATEGORY_BLOCK:
        case EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE:
        case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH:
        case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
        case EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES:
        case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                is_found = ENGAPIServiceQueryFindService(serv_info->serv_locator, list_id, service_index);
            break;

        default:
            EPGE_ERROR_DBG(("FindService Invalid list category"));
    }

    EPGE_DBG(("FindService: service_index = %d, is_found %d",
                  *service_index, is_found));
    return is_found;
}

static STATUS RemoveAllOtherNetworkStoredServices(_in_ UBYTE list_id)
{
    STATUS status = ERROR;
    USHORT removed_services = 0;
    USHORT filter_index = 0;

    for (filter_index = 0; filter_index < f_service_list[list_id].filter_count; filter_index++)
    {
        if ((((f_service_list[list_id].service_filter[filter_index].filter_mask) &
            DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE) ==
            DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE) &&
            (f_service_list[list_id].service_filter[filter_index].delivery_type_mask != 0))
        {
            MarkUnmarkAllService(list_id, LIST_MARK_TYPE_MARKED);
            status = ONSIM_RemoveServices(f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list,
                REMOVE_ONLY_MARKED_SERVICES, &removed_services);
        }
        else
        {
            status = ONSIM_RemoveServices(f_service_list[list_id].list.other_nw_stored_list.filtered_ons_list,
                REMOVE_ALL_SERVICES, &removed_services);
            EPGE_DBG(("RemoveAllOtherNetworkStoredServices::ONSIM_RemoveServices :status=%d ",status));
        }
    }
    return status;
}

static BOOLEAN FindServiceInGeneralEPGServiceListFromChannelNumber(
    _in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id , _out_ USHORT *service_index)
{
    BOOLEAN found = FALSE;
    USHORT serv_idx = 0;
    UBYTE sub_list_index = 0;

    if (f_service_list[list_id].criteria.type == LIST_SORT_TYPE_NONE)
    {
        for (sub_list_index = 0; sub_list_index < MAX_NUM_GENERAL_SUB_LIST; ++sub_list_index)
        {
            switch (f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].type)
            {
                case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED:
                        FindONSServiceInGeneralEPGServiceListFromChannelNumber(
                            list_id, sub_list_index, chan_num, &serv_idx, &found);
                        break;

                case GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV:
                        FindFavServiceInGeneralEPGServiceListFromChannelNumber(
                            list_id, sub_list_index, chan_num, &serv_idx, &found);
                        break;

                default:
                    break;
            }

            if (found)
            {
                break;
            }
            else
            {
                serv_idx += f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].num_service;
            }
        }
    }
    else
    {
        found = FindServiceInSortedGeneralEPGServiceListFromChannelNumber(chan_num,
                    list_id, &serv_idx);
    }

    if (found)
    {
        *service_index = serv_idx;
    }

    EPGE_DBG(("FindServiceInGeneralEPGServiceListFromChannelNumber : returned : found[%d]",found));
    return found;
}

static void FindONSServiceInGeneralEPGServiceListFromChannelNumber(
    _in_ UBYTE list_id, _in_ UBYTE sub_list_index, _in_ SERVICE_CHANNEL_NUM chan_num,
    _in_ USHORT *serv_idx, _out_ BOOLEAN *found)
{
    FILTERED_ONS_STORED_LIST *gen_ons_list = NULL;
    USHORT service_count = 0;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;
    LOCATOR locator = {0};

    gen_ons_list = f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_ons_list;

    if (gen_ons_list != NULL)
    {
        for (service_count = 0; service_count < (f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].num_service); service_count++)
        {
            if (OK == ONSIM_GetServiceLocatorAtIndex(gen_ons_list->mark_cache_index[service_count], &locator, EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED))
            {
                if ((OK == SERVICEQUERY_GetPseudoChannelNumberFromServLocator(&locator, &channel_num)) && (channel_num == chan_num))
                {
                    (*serv_idx) += service_count;
                    *found = TRUE;
                    break;
                }
            }
        }

    }
}

static void FindFavServiceInGeneralEPGServiceListFromChannelNumber(
    _in_ UBYTE list_id, _in_ UBYTE sub_list_index, _in_ SERVICE_CHANNEL_NUM chan_num,
    _in_ USHORT *serv_idx, _out_ BOOLEAN *found)
{
    FILTERED_FAVOURITE_LIST *gen_fav_list = NULL;
    USHORT service_count = 0;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;

    gen_fav_list = f_service_list[list_id].list.general_serv_list.sub_list[sub_list_index].filt_list.filtered_fav_list;

    if (gen_fav_list!= NULL)
    {
        for(service_count = 0; service_count < gen_fav_list->list_size; service_count++)
        {
            if (OK == FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(SERVICE_INDEX(gen_fav_list->mark_cache_index[service_count]),&channel_num, NULL))
            {
                if(chan_num == channel_num)
                {
                    *serv_idx  += service_count;
                    *found = TRUE;
                    break;
                }
            }
        }
    }
}
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

STATUS ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc,
                                                            _out_  EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    BOOLEAN ch_found = FALSE;
    USHORT srv_index;
    ULONG cache_type = LOCATOR_CACHE_TYPE_DVB_SI;
    USHORT category = EPG_SERVICE_LIST_CATEGORY_NONE;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServLocator"));
    if (serv_loc == NULL || serv_info == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator Invalid Parameter"));
        EPGE_EXIT_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServLocator"));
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
            DVBSIM_CheckIfServRefIsInTable (serv_loc, &ch_found, &srv_index);
            if (ch_found == TRUE)
            {
                status = DVBSIM_GetEPGServiceInfoAtIndex(srv_index, serv_info);
                EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator: serv_index = %d",
                    srv_index));
            }
            else if (ONSIM_IsOtherNetworkServicesSupported() == TRUE)
            {
                serv_loc->extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
                category = EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED;

                ONSIM_CheckIfServiceLocatorIsInTable(serv_loc, &ch_found, &srv_index);
                if (ch_found == TRUE)
                {
                    status = ONSIM_GetEPGServiceInfoAtIndex(srv_index, serv_info, (ULONG)category);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator: serv_index = %d",
                        srv_index));
                }
            }
            break;

        case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
        case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
            if (cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH)
            {
                category = EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH;
            }
            else
            {
                category = EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED;
            }

            ONSIM_CheckIfServiceLocatorIsInTable(serv_loc, &ch_found, &srv_index);
            if (ch_found == TRUE)
            {
                status = ONSIM_GetEPGServiceInfoAtIndex(srv_index, serv_info, (ULONG)category);
                EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator::ONSIM_GetEPGServiceInfoAtIndex:status = %d, serv_index=%d",status,srv_index));
            }
            break;

        default:
            EPGE_ERROR_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServLocator::Locator cache type does not match"));
            break;
    }

    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator return status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServLocator"));
    return status;
}

STATUS ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc,
                                                             _out_  DVB_SERVICE_INFO *dvb_service_info)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO epg_service_info = {{0}};
	USHORT length = RECORD_REPLAY_DESC_LEN;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator"));
    ENGAPIDvbSimGetPrivateEPGInfoBits(&(epg_service_info.serv_locator), RECORD_REPLAY_DESC,
                                          &(dvb_service_info->record_replay_info), &length);
    status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(serv_loc, &epg_service_info);
    if (status == OK)
    {
        dvb_service_info->pseudo_ch = epg_service_info.pseudo_ch;
        dvb_service_info->service_genre = epg_service_info.service_genre;
        dvb_service_info->serv_type = epg_service_info.serv_type;
        dvb_service_info->serv_info = epg_service_info.serv_info;
        dvb_service_info->serv_ref = epg_service_info.serv_locator.loc.srv_ref;
    }

    EPGE_DBG(("ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator return status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator"));
    return status;
}

STATUS SERVICEQUERY_GetPrimaryServiceLocatorAtIndex(
    _in_out_ LOCATOR *locator, _in_ USHORT primary_srv_index)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetPrimaryServiceLocatorAtIndex"));

    if (locator != NULL)
    {
        status = DVBSIM_GetServiceLocatorAtIndex(primary_srv_index, locator);
    }
    EPGE_DBG(("SERVICEQUERY_GetPrimaryServiceLocatorAtIndex: status [%d]",status));
    EPGE_EXIT_DBG(("SERVICEQUERY_GetPrimaryServiceLocatorAtIndex"));
    return status;
}

BOOLEAN SERVICEQUERY_IsHybridSecondaryService(_in_ LOCATOR *locator,
    _out_ USHORT *primary_srv_index)
{
    BOOLEAN is_hyb_sec_srv = FALSE;
#ifdef FEATURE_HYBRID_SERVICE_LIST
    STATUS status = ERROR;
    EPG_SERVICE_INFO epg_serv_info = {{0}};

    EPGE_ENTRY_DBG(("SERVICEQUERY_IsHybridSecondaryService"));

    if ((locator != NULL) && (primary_srv_index != NULL))
    {
        status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(locator,
            &epg_serv_info);
        if ((status == OK) &&
            (epg_serv_info.hybrid_serv_info.delivery_type_mask == HYBRID_SERVICE) &&
            (epg_serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP))
        {
            is_hyb_sec_srv = TRUE;
            *primary_srv_index = epg_serv_info.hybrid_serv_info.alternate_index;
        }
    }
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
    EPGE_DBG(("SERVICEQUERY_IsHybridSecondaryService : returned : is_hyb_sec_srv [%d]",
        is_hyb_sec_srv));
    EPGE_EXIT_DBG(("SERVICEQUERY_IsHybridSecondaryService"));
    return is_hyb_sec_srv;
}


STATUS SERVICEQUERY_GetEPGServiceFilterFromDVBServiceListFilter(
    _in_ DVB_SERVICE_FILTER* dvb_serv_filter,
    _out_ EPG_SERVICE_LIST_FILTER *epg_serv_filter)
{
    STATUS  status = ERROR;
    int nw_id_num = 0;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter"));

    if((epg_serv_filter != NULL)&&(dvb_serv_filter != NULL))
    {
        epg_serv_filter->serv_type_mask = dvb_serv_filter->serv_type_mask;
        epg_serv_filter->net_type = dvb_serv_filter->net_type_mask;

        memcpy(epg_serv_filter->service_genre_info.genre_list,
            dvb_serv_filter->service_genre_info.genre_list,
            dvb_serv_filter->service_genre_info.genre_list_size);

        epg_serv_filter->delivery_type_mask = dvb_serv_filter->delivery_type_mask;
        epg_serv_filter->service_genre_info.genre_list_size =
            dvb_serv_filter->service_genre_info.genre_list_size;
        epg_serv_filter->service_genre_info.exclude =
            dvb_serv_filter->service_genre_info.exclude;

        epg_serv_filter->start_chan_num = dvb_serv_filter->start_chan_num;
        epg_serv_filter->end_chan_num = dvb_serv_filter->end_chan_num;
        epg_serv_filter->num_required_serv = dvb_serv_filter->num_required_serv;
        epg_serv_filter->group_sort_id = dvb_serv_filter->group_sort_id;
        epg_serv_filter->fav_user_id_mask = dvb_serv_filter->fav_user_id_mask;
        epg_serv_filter->other_nw_source_mask = dvb_serv_filter->other_nw_source_mask;
        epg_serv_filter->filter_mask = dvb_serv_filter->filter_mask;
        epg_serv_filter->nw_id_info.nw_id_list_size =
            dvb_serv_filter->nw_id_info.nw_id_list_size;

        epg_serv_filter->nw_id_info.include_flag =
            dvb_serv_filter->nw_id_info.include_flag;

        for (nw_id_num = 0;
            nw_id_num < epg_serv_filter->nw_id_info.nw_id_list_size;
            nw_id_num++)
        {
            epg_serv_filter->nw_id_info.nw_id_list[nw_id_num] =
                dvb_serv_filter->nw_id_info.nw_id_list[nw_id_num];
        }

        epg_serv_filter->string_search_criteria =
            dvb_serv_filter->string_search_criteria;
        epg_serv_filter->access_criteria_type = dvb_serv_filter->access_criteria_type;
        epg_serv_filter->ca_type_mask = dvb_serv_filter->ca_type_mask;
        memcpy((void*)epg_serv_filter->search_string,
            (void*)dvb_serv_filter->search_string,
            sizeof(dvb_serv_filter->search_string));

        status = OK;
    }
    EPGE_EXIT_DBG(("SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter"));

    return status;
}

static STATUS GetONSStoredServiceNameBySlot(_in_ USHORT slot_index,
    _out_ UBYTE *service_name, _in_out_  USHORT *size)
{
    STATUS status = ERROR;

    status = ONSIM_GetStoredServiceNameBySlot(slot_index, service_name, size);

    return status;
}

