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
*  File Name           :  dp_servicequery.c                                   *
*  Author              :  Devendhiran Subbaiah                                *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>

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
#include "sqlite3.h"
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif
#include "clientdef.h"

#include "system_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_internal.h"
#include "service_db_cfg.h"
#include "service_api.h"

#include "dbutil.h"

/* For Logger */
#include "applog.h"


#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_SERVICEQUERY_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/********************INTERNAL MACROS*******************************************/

/********************INTERNAL ENUMERATIONS*************************************/

/********************INTERNAL STRUCTURES***************************************/

/******************** Internal function prototypes ***************************/
static void PrintEPGSerivceFilterDump(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
        _in_ USHORT filter_count);

static void AssignFavouriteChannelNumber(_in_ USHORT fav_nv_slot,
        _in_ UBYTE user_id, _in_out_ EPG_SERVICE_INFO *serv_info);

static SERVICE_CHANNEL_NUM GetFavouriteChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id);

static BOOLEAN FindServiceByInvalidChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id,
        _out_ USHORT *service_index);

static BOOLEAN FindServiceByValidChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
        _in_ UBYTE list_id, _out_ USHORT *service_index);

/* Filter input validation methods */
static STATUS GetServiceListProperty(_in_out_ EPG_SERVICE_LIST *serv_list,
        _in_ LIST_SORT_CRITERIA *criteria);

static STATUS ValidateSortCriteria(_in_ LIST_SORT_CRITERIA *criteria);

static void GetEPGServiceListType(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _out_ EPG_SERVICE_LIST *serv_list);

static STATUS FavFilterErrorValidation(_in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
        _in_ LIST_SORT_CRITERIA *criteria);

static STATUS OtherNetworkSearchErrorValidation(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
        _in_ LIST_SORT_CRITERIA *criteria);

static STATUS AutoFavFilterErrorValidation(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
        _in_ LIST_SORT_CRITERIA *criteria);

static STATUS ProfileServiceFilterErrorValidation(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
        _in_ LIST_SORT_CRITERIA *criteria);

static STATUS BlockedFilterErrorValidation(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _in_ EPG_SERVICE_LIST_FILTER *srv_filter ,_in_ UBYTE filter_count,
        _in_ LIST_SORT_CRITERIA *criteria);

static BOOLEAN IsAutoFavouriteSerivceList(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN IsOtherNetworkStoredEPGSerivceList(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA *criteria);

static BOOLEAN IsOtherNetworkSearchEPGSerivceList(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN IsServiceGenreEPGSerivceList(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN IsProfileEPGSerivceList(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN IsBlockedEPGSerivceList(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _out_ EPG_SERVICE_LIST *serv_list);

static BOOLEAN IsFavEPGSerivceList(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _out_ EPG_SERVICE_LIST *serv_list, _in_ LIST_SORT_CRITERIA *criteria);

static BOOLEAN GetGeneralEPGServiceListProp(
        _in_ FILTER_PROPERTY_MASK filter_prop_mask,
        _out_ EPG_SERVICE_LIST *serv_list);

static void GetFilterPropertyStatusMask(
        _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
        _out_ ULONG *filter_property_mask);

/****************************External Functions Exposed************************/
STATUS ENGAPIServiceQueryGetEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list,
        _out_ EPG_SERVICE_LIST_STATUS *list_status,
        _in_ LIST_SORT_CRITERIA *criteria)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetEPGServiceList"));
    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList: "));

    PrintEPGSerivceFilterDump(serv_list->service_filter,
            serv_list->filter_count);

    GetServiceListProperty(serv_list, criteria);
    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList: category[%d]",
            serv_list->list_category));

    status = SERVICEQUERY_GetEPGServiceList(serv_list, list_status, criteria);
    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceList: SERVICEQUERY_GetEPGServiceList: "
            "status[%d] list_id[%d]", status, serv_list->list_id));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetEPGServiceList"));
    return status;
}

/* TODO: Need to assign favourite LCN */
STATUS ENGAPIServiceQueryGetServiceInfoAtIndex(_in_ UBYTE list_id,
        _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    SLM_RECORD slm_record = {0};

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex"));

    EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex: list_id[%d] "
            "service_index[%d]", list_id, service_index));

    status = DBUTIL_GetServiceInfoAtIndex(list_id, service_index, serv_info);
    EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex: "
        "DBUTIL_GetServiceInfoAtIndex: status[%d]", status));

    // Need to fill for Hybrid info

    // Need to validate assigning fav LCN
    if (TRUE == CLIENT_IsFavouriteLCNSupportEnabled())
    {
        status = DBUTIL_GetListDetailsFromListId(list_id, &slm_record);

        EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex: fav_ser nv_slot[%d] list_category:%u, general_list_type:0x%X",
                    service_index,
                    slm_record.list_category,
                    (SERVICEQUERY_GetFilteredGeneralListType(list_id))));

        if ((OK == status) &&
            ( (slm_record.list_category == EPG_SERVICE_LIST_CATEGORY_FAVOURITE) ||
              ((slm_record.list_category == EPG_SERVICE_LIST_CATEGORY_GENERAL) &&
              (((SERVICEQUERY_GetFilteredGeneralListType(list_id)) & GENERAL_LIST_SUB_TYPE_MASK_FAV) > 0))))
        {
            /* If service is not available in BAT/ONS then fill invalid info */
            if ( !(serv_info->serv_user_info & USER_INFO_SERVICE_AVAILABLE))
            {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
                serv_info->serv_user_info |= FAVOURITES_GetUserIDMaskFromUserID(slm_record.user_id);
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

                SERVICEQUERY_GetEPGServiceInfoForInvalidService(serv_info->actual_channel_num, serv_info);
            }
            AssignFavouriteChannelNumber(service_index, slm_record.user_id, serv_info);
        }
    }
    EPGE_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex: status[%d] "
            "ch_no[%d]", status, serv_info->actual_channel_num));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetServiceInfoAtIndex"));
    return status;
}

BOOLEAN ENGAPIServiceQueryFindService(_in_ LOCATOR locator,
        _in_ UBYTE list_id, _out_ USHORT *service_index)
{
    STATUS status = ERROR;
    USHORT primary_srv_index = 0;
    BOOLEAN is_found = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryFindService"));
    EPGE_DBG(("ENGAPIServiceQueryFindService: list_id[%d]", list_id));

    if (NULL != service_index)
    {
        /* Override the primary service if secondary service is passed */
        if ((LOCATOR_CACHE_TYPE_DVB_SI == locator.extra_info.cache_info.cache_type) &&
            (TRUE == SERVICEQUERY_IsHybridSecondaryService(&locator, &primary_srv_index)))
        {
            status = SERVICEQUERY_GetAlternateServiceLocator(SERVICE_QUERY_FILTER_TYPE_LCN, &locator);
            if (status != OK)
            {
                EPGE_ERROR_DBG(("ENGAPIServiceQueryFindService: FAILED to get "
                    "hybrid primary service locator"));
            }
        }
        is_found = DBUTIL_FindService(FIND_TYPE_SERVICE_LOCATOR, &locator,
                        NULL, list_id, service_index);

        EPGE_DBG(("ENGAPIServiceQueryFindService: is_found[%d] list_id[%d] index[%d]",
                is_found, list_id, *service_index));
    }
    EPGE_EXIT_DBG(("ENGAPIServiceQueryFindService"));
    return is_found;
}

BOOLEAN ENGAPIServiceQueryFindServiceByChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id,
        _in_ BOOLEAN invalid_service, _out_ USHORT *service_index)
{
    BOOLEAN is_found = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryFindServiceByChannelNumber"));
    EPGE_DBG(("ENGAPIServiceQueryFindServiceByChannelNumber: list_id[%d] chan[%d] invalid_service[%d]",
        list_id, chan_num, invalid_service));

    if (NULL != service_index)
    {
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
    }
    EPGE_EXIT_DBG(("ENGAPIServiceQueryFindServiceByChannelNumber"));
    return is_found;
}

BOOLEAN ENGAPIServiceQueryFindServ(_in_ EPG_SERVICE_INFO *serv_info,
        _in_ UBYTE list_id, _out_ USHORT *service_index)
{
    BOOLEAN is_found = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryFindServ"));
    EPGE_DBG(("ENGAPIServiceQueryFindServ: list_id[%d] pseudo_ch[%d] LCN[%d]",
            list_id, serv_info->pseudo_ch, serv_info->actual_channel_num));

    is_found = DBUTIL_FindService(FIND_TYPE_CHANNEL_NUMBER, NULL,
                    &serv_info->actual_channel_num, list_id, service_index);
    EPGE_DBG(("ENGAPIServiceQueryFindServ: DBUTIL_FindService: found[%d] index[%d]",
                is_found, *service_index));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryFindServ"));
    return is_found;
}

STATUS ENGAPIServiceQueryDestroyEPGServiceList(_in_ UBYTE list_id)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryDestroyEPGServiceList"));

    status = DBUTIL_RemoveServiceList(list_id);
    EPGE_DBG(("ENGAPIServiceQueryDestroyEPGServiceList: "
        "DBUTIL_RemoveServiceList: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryDestroyEPGServiceList"));
    return status;
}

/* TODO: Need to validate for AUTO/MANUAL list, and favourite LCN also */
STATUS ENGAPIServiceQueryAddService(_in_ UBYTE list_id,
        _in_ USHORT service_index, _in_ LOCATOR *locator,
        _in_ SERVICE_CHANNEL_NUM channel_number)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryAddService"));

    EPGE_DBG(("ENGAPIServiceQueryAddService: list_id[%d] index[%d] ch_num[%d]",
            list_id, service_index, channel_number));

    status = DBUTIL_AddService(list_id, service_index, locator, channel_number);
    EPGE_DBG(("ENGAPIServiceQueryAddService: DBUTIL_AddService: status[%d]",
            status));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryAddService"));
    return status;
}

STATUS ENGAPIServiceQueryAddAllService(_in_ UBYTE list_id)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryAddAllService"));
    EPGE_DBG(("ENGAPIServiceQueryAddAllService: list_id[%d]", list_id));

    status = DBUTIL_AddAllService(list_id);
    EPGE_DBG(("ENGAPIServiceQueryAddAllService: DBUTIL_AddAllService: "
            "status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryAddAllService"));
    return status;
}

STATUS ENGAPIServiceQuerySetService(_in_ UBYTE list_id,
        _in_ USHORT service_index, _in_ LOCATOR *loc,
        _in_ SERVICE_CHANNEL_NUM channel_number,
        _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQuerySetService"));
    EPGE_DBG(("ENGAPIServiceQuerySetService: list_id[%d] index[%d] ch_num[%d]",
            list_id, service_index, channel_number));

    status = ENGAPIServiceQueryGetServiceInfoAtIndex(list_id,
                service_index, serv_info);
    EPGE_DBG(("ENGAPIServiceQuerySetService: "
        "ENGAPIServiceQueryGetServiceInfoAtIndex: status[%d]", status));

    if (OK == status)
    {
        status = DBUTIL_SetService(list_id, service_index, loc, channel_number,
                    serv_info);
        EPGE_DBG(("ENGAPIServiceQuerySetService: DBUTIL_SetService: status[%d]",
            status));
    }
    EPGE_DBG(("ENGAPIServiceQuerySetService: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIServiceQuerySetService"));
    return status;
}

STATUS ENGAPIServiceQueryRemoveServiceAtIndex(_in_ UBYTE list_id,
        _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex"));
    EPGE_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex: index[%d]",
            service_index));

    status = ENGAPIServiceQueryGetServiceInfoAtIndex(list_id,
                service_index, serv_info);
    EPGE_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex: "
            "ENGAPIServiceQueryGetServiceInfoAtIndex: status[%d]", status));

    if (OK == status)
    {
        status = DBUTIL_RemoveServiceAtIndex(list_id, service_index, serv_info);
        EPGE_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex: "
            "DBUTIL_RemoveServiceAtIndex: status[%d]", status));
    }
    EPGE_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryRemoveServiceAtIndex"));
    return status;
}

STATUS ENGAPIServiceQueryRemoveAllService(_in_ UBYTE list_id)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryRemoveAllService"));
    EPGE_DBG(("ENGAPIServiceQueryRemoveAllService: list_id[%d]", list_id));

    status = DBUTIL_RemoveAllService(list_id);
    EPGE_DBG(("ENGAPIServiceQueryRemoveAllService: DBUTIL_RemoveAllService: "
            "status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryRemoveAllService"));
    return status;
}

USHORT ENGAPIServiceQueryRemoveAllMarkedServices(_in_ UBYTE list_id)
{
    USHORT num_removed_services = 0;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryRemoveAllMarkedServices"));

    num_removed_services = DBUTIL_RemoveAllMarkedServices(list_id);
    EPGE_DBG(("ENGAPIServiceQueryRemoveAllService: "
        "DBUTIL_RemoveAllMarkedServices: num_removed_services[%d]",
        num_removed_services));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryRemoveAllMarkedServices"));
    return num_removed_services;
}

STATUS ENGAPIServiceQueryCommitEPGServiceList(_in_ UBYTE list_category,
        _in_ USHORT oper_mask)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryCommitEPGServiceList"));
    EPGE_DBG(("ENGAPIServiceQueryCommitEPGServiceList: category[%d] "
            "oper_mask[%x]", list_category, oper_mask));

    status = SERVICEQUERY_CommitServiceList(list_category);
    EPGE_DBG(("ENGAPIServiceQueryCommitEPGServiceList: SERVICEQUERY_CommitServiceList: "
            "status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryCommitEPGServiceList"));
    return status;
}

STATUS ENGAPIServiceQueryRollBackEPGServiceList(_in_ UBYTE list_category)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryRollBackEPGServiceList"));
    EPGE_DBG(("ENGAPIServiceQueryRollBackEPGServiceList: category[%d]",
            list_category));

    status = SERVICEQUERY_RollbackServiceList(list_category);
    EPGE_DBG(("ENGAPIServiceQueryRollBackEPGServiceList: "
            "SERVICEQUERY_RollbackServiceList: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryRollBackEPGServiceList"));
    return status;
}

STATUS ENGAPIServiceQueryMoveService(_in_ UBYTE list_id,
        _in_ USHORT from_index, _in_ USHORT to_index)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryMoveService"));
    EPGE_DBG(("ENGAPIServiceQueryMoveService: list_id[%d] from[%d] to[%d]",
        list_id, from_index, to_index));

    status = DBUTIL_MoveService(list_id, from_index, to_index);
    EPGE_DBG(("ENGAPIServiceQueryMoveService: "
        "DBUTIL_MoveService: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryMoveService"));
    return status;
}

STATUS ENGAPIServiceQueryDeFragmentServiceList(_in_ UBYTE list_id)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryDeFragmentServiceList"));
    EPGE_DBG(("ENGAPIServiceQueryDeFragmentServiceList: list_id[%d]", list_id));

    status = DBUTIL_DeFragmentServiceList(list_id);
    EPGE_DBG(("ENGAPIServiceQueryDeFragmentServiceList: "
        "DBUTIL_DeFragmentServiceList: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryDeFragmentServiceList"));
    return status;
}

STATUS ENGAPIServiceQuerySwapService(_in_ UBYTE list_id,
        _in_ USHORT index1, _in_ USHORT index2)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQuerySwapService"));
    EPGE_DBG(("ENGAPIServiceQuerySwapService: list_id[%d] index1[%d] "
                "index2[%d]", list_id, index1, index2));

    status = DBUTIL_SwapService(list_id, index1, index2);
    EPGE_DBG(("ENGAPIServiceQueryMoveService: "
        "DBUTIL_SwapService: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIServiceQuerySwapService"));
    return status;
}

SHORT ENGAPIServiceQueryGetFirstFreeSlot(_in_ UBYTE list_id)
{
    SHORT free_slot = 0;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetFirstFreeSlot"));

    free_slot = DBUTIL_GetFirstFreeSlot(list_id);
    EPGE_DBG(("ENGAPIServiceQueryGetFirstFreeSlot: DBUTIL_GetFirstFreeSlot: "
        "list_id[%d] free_slot[%d]", list_id, free_slot));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetFirstFreeSlot"));
    return free_slot;
}

STATUS ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber(
        _in_ SERVICE_CHANNEL_NUM channel_num, _in_ SOURCE_TYPE source_type,
        _in_ BOOLEAN find_nearest_serv, _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    SERVICE_CHANNEL_NUM given_chan_num = ILLEGAL_CHANNEL_NUMBER;
    SERVICE_CHANNEL_NUM nearest_chan_num = ILLEGAL_CHANNEL_NUMBER;
    NEAREST_DCA_SEARCH_INFO nearest_dca_search = {0};
    BOOLEAN ch_found = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber"));
    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: "
        "channel_num[%d] source_type[%d] find_nearest_serv[%d]",
        channel_num, source_type, find_nearest_serv));

    if (NULL != serv_info)
    {
        given_chan_num = channel_num;

        switch (source_type)
        {
            case SOURCE_TYPE_FAV:
            {
                if (TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(channel_num))
                {
                    status = FAVOURITES_GetActualChannelNumber(channel_num,
                                &channel_num, find_nearest_serv, &ch_found);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: "
                        "actual_chan_num[%d] given_chan_num[%d] status %d",
                        channel_num, given_chan_num, status));

                    find_nearest_serv = FALSE;

                    if (OK == status)
                    {
                        status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(
                            channel_num, serv_info, find_nearest_serv);
                    }
                    serv_info->pseudo_ch = given_chan_num;
                }
                else
                {
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: Invalid Fav Channel Number"));
                }
            }
            break;

            case SOURCE_TYPE_ALL:
            {
                CLIENT_GetNearestDCASearchInfo(&nearest_dca_search);
                EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber"
                    " boundary_check[%d], find_nearest_serv[%d]",
                    nearest_dca_search.boundary_check, find_nearest_serv));

                if((find_nearest_serv == TRUE ) && (nearest_dca_search.boundary_check == FALSE))
                {
                    status = SERVICEQUERY_FindNearestChannelNumber(
                                nearest_dca_search.boundary_check, channel_num,
                                &nearest_chan_num);
                    if((status == OK) && (nearest_chan_num != ILLEGAL_CHANNEL_NUMBER))
                    {
                        channel_num = nearest_chan_num;
                    }
                    find_nearest_serv = FALSE;
                }
                if (TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(channel_num))
                {
                    FAVOURITES_GetActualChannelNumber(channel_num, &channel_num, find_nearest_serv,&ch_found);
                    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: "
                        "actual_chan_num[%d] given_chan_num[%d]",
                        channel_num, given_chan_num));
                    find_nearest_serv = FALSE;
                }
                status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(
                            channel_num, serv_info, find_nearest_serv);
                if (find_nearest_serv == FALSE)
                {
                    /* (find_nearest_serv  == TRUE) i.e DCA Flexibility, pseudo_ch
                    should not be with given_chan_num as it should retain channel
                    number of nearest match found and currently Favourite LCN is
                    not supported in case of DCA Flexibility*/
                    serv_info->pseudo_ch = given_chan_num;
                }

                EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: "
                    "given_chan_num[%d] ser_type[%d] pseudo[%d] actual_chan[%d] ser_genre[%d]",
                    channel_num, serv_info->serv_type, serv_info->pseudo_ch,
                    serv_info->actual_channel_num, serv_info->service_genre));
            }
            break;

            case SOURCE_TYPE_BROADCASTER:
            {
                status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(
                            channel_num, serv_info, find_nearest_serv);
            }
            break;

            default:
                EPGE_ERROR_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: "
                    "Invalid sourceType"));
            break;
        }
    }
    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber: status[%d]",
        status));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber"));
    return status;
}

#ifdef FEATURE_HYBRID_SERVICE_LIST
STATUS ENGAPIServiceQueryGetSIPreferredServiceInfo(_in_out_ EPG_SERVICE_INFO *service_info)
{
    STATUS status = ERROR;
    LOCATOR curr_serv_loc = {0};
    EPG_SERVICE_INFO curr_service_info = {{0}};
    SI_PREFERENCE_FOR_HYBRID_SERVICE si_pref = SI_PREFERENCE_CURRENT_DECODING_SERVICE;
    BOOLEAN is_service_query_required = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIServiceQuerySIPreferenceServiceInfo"));

    if (NULL != service_info)
    {
        if (service_info->hybrid_serv_info.delivery_type_mask == HYBRID_SERVICE)
        {
            si_pref = CLIENT_GetSIPreferenceForHybridService();
            if (SI_PREFERENCE_CURRENT_DECODING_SERVICE == si_pref)
            {
                ENGAPIStreamStateGetCurrentDecoderLocator(&curr_serv_loc);
                is_service_query_required = TRUE;
            }
            else if (SI_PREFERENCE_IP_OVER_SAT == si_pref)
            {
                /* If SI is not loaded for the service locator then go for the
                 * alternate service locator */
                if (FALSE == DBUTIL_IsEITLoaded(&(service_info->serv_locator)))
                {
                    curr_serv_loc = service_info->serv_locator;
                    DBUTIL_GetAlternateServiceLocator(DP_ALTERNATE_SERVICE_FILTER_TYPE_LCN,&curr_serv_loc);
                    is_service_query_required = TRUE;
                }
            }

            if (TRUE == is_service_query_required)
            {
                status = SERVICEQUERY_GetEPGServiceInfo(FIND_TYPE_SERVICE_LOCATOR,
                    &curr_serv_loc, NULL, FALSE, &curr_service_info);
                EPGE_DBG(("ENGAPIServiceQuerySIPreferenceServiceInfo: "
                    "SERVICEQUERY_GetEPGServiceInfo: status[%d]", status));
                if ((status == OK) && (service_info->pseudo_ch == curr_service_info.pseudo_ch))
                {
                    memcpy(service_info, &curr_service_info,
                        sizeof(EPG_SERVICE_INFO));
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
    STATUS status = ERROR;
    USHORT marked_services = 0;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryMarkFirstNNonStoredItems"));

    status = DBUTIL_MarkFirstNNonStoredItems(list_id, size, &marked_services);
    EPGE_DBG(("ENGAPIServiceQueryMarkFirstNNonStoredItems: "
            "DBUTIL_MarkFirstNNonStoredItems: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryMarkFirstNNonStoredItems"));
    return marked_services;
}

BOOLEAN ENGAPIServiceQueryGetMarkedState(_in_ USHORT service_index,
        _in_ UBYTE list_id)
{
    BOOLEAN found = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetMarkedState"));

    found = DBUTIL_GetMarkedState(service_index, list_id);
    EPGE_DBG(("ENGAPIServiceQueryGetMarkedState: DBUTIL_GetMarkedState: "
            "found[%d]", found));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetMarkedState"));
    return found;
}

USHORT ENGAPIServiceQueryMarkUnmarkServiceAtIndex(_in_ USHORT service_index,
        _in_ UBYTE list_id, _in_ UBYTE mark_id)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryMarkUnmarkServiceAtIndex"));

    status = DBUTIL_MarkUnmarkServiceAtIndex(service_index, list_id, mark_id);
    EPGE_DBG(("ENGAPIServiceQueryMarkUnmarkServiceAtIndex: "
            "DBUTIL_MarkUnmarkServiceAtIndex: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryMarkUnmarkServiceAtIndex"));
    return LIST_MARK_SUCCESS; // Need to check how to validate
}

USHORT ENGAPIServiceQueryMarkUnmarkAllServices(_in_ UBYTE list_id,
        _in_ UBYTE mark_id)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryMarkUnmarkAllServices"));

    status = DBUTIL_MarkUnMarkAllServices(list_id, mark_id);
    EPGE_DBG(("ENGAPIServiceQueryMarkUnmarkAllServices: "
            "DBUTIL_MarkUnMarkAllServices: status[%d]: ", status));

    EPGE_EXIT_DBG(("ENGAPIServiceQueryMarkUnmarkAllServices"));
    return LIST_MARK_SUCCESS; // Need to check how to validate
}

USHORT ENGAPIServiceQueryCopyEPGServiceList(_in_ UBYTE dst_list_id,
        _in_ UBYTE src_list_id, _in_ USHORT oper_mask)
{
    USHORT copied_services = 0;

    copied_services = DBUTIL_CopyEPGServiceList(dst_list_id, src_list_id, oper_mask);
    EPGE_DBG(("ENGAPIServiceQueryCopyEPGServiceList: DBUTIL_CopyEPGServiceList: "
        "copied_services[%d]", copied_services));

    return copied_services;
}

STATUS ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(
        _in_ LOCATOR *serv_loc, _out_  EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator"));
    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator"));

    status = SERVICEQUERY_GetEPGServiceInfo(FIND_TYPE_SERVICE_LOCATOR, serv_loc,
                NULL, FALSE, serv_info);

    EPGE_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator: "
            "status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator"));
    return status;
}

STATUS ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator(
        _in_ LOCATOR *serv_loc, _out_  DVB_SERVICE_INFO *dvb_service_info)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO serv_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator"));

    status = SERVICEQUERY_GetEPGServiceInfo(FIND_TYPE_SERVICE_LOCATOR, serv_loc,
                NULL, FALSE, &serv_info);
    EPGE_DBG(("ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator: "
            "SERVICEQUERY_GetEPGServiceInfo: status[%d]", status));

    if (OK == status)
    {
        dvb_service_info->pseudo_ch = serv_info.pseudo_ch;
        dvb_service_info->service_genre = serv_info.service_genre;
        dvb_service_info->serv_type = serv_info.serv_type;
        dvb_service_info->serv_info = serv_info.serv_info;
        dvb_service_info->serv_ref = serv_info.serv_locator.loc.srv_ref;
    }
    EPGE_EXIT_DBG(("ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator"));
    return status;
}

/* Function Internal to AppEngine */
STATUS SERVICEQUERY_Init(void)
{
     return OK;
}

void SERVICEQUERY_InitGlobals(void)
{
    // Nothing to be initialized
}

STATUS SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter(
        _in_ EPG_SERVICE_LIST_FILTER * epg_serv_filter,
        _out_ DVB_SERVICE_FILTER * dvb_serv_filter)
{
    STATUS status = ERROR;
    UBYTE nw_id_num = 0;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter"));

    if ((epg_serv_filter != NULL) && (dvb_serv_filter != NULL))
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

STATUS SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(
        _in_ SERVICE_CHANNEL_NUM channel_num, _out_ EPG_SERVICE_INFO *serv_info,
        _in_ BOOLEAN find_nearest_serv)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber"));
    EPGE_DBG(("SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber: "
        "channel_num[%d] find_nearest[%d]", channel_num, find_nearest_serv));

    status = SERVICEQUERY_GetEPGServiceInfo(FIND_TYPE_CHANNEL_NUMBER, NULL,
                &channel_num, find_nearest_serv, serv_info);
    if (OK != status)
    {
        /* Need to check how to get nearest channel number */
    }
    EPGE_DBG(("SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber: "
        "status[%d]", status));
    EPGE_EXIT_DBG(("SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber"));
    return status;
}

STATUS SERVICEQUERY_GetPseudoChannelNumberFromServLocator(
        _in_ LOCATOR *serv_loc, _out_ SERVICE_CHANNEL_NUM *pseudo_ch)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO serv_info = {{0}};

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetPseudoChannelNumberFromServLocator"));
    if ((NULL == pseudo_ch) || (NULL == serv_loc))
    {
        return status;
    }

    status = SERVICEQUERY_GetEPGServiceInfo(FIND_TYPE_SERVICE_LOCATOR, serv_loc,
                    NULL, FALSE, &serv_info);
    if (OK == status)
    {
        *pseudo_ch = serv_info.pseudo_ch;
    }
    EPGE_EXIT_DBG(("SERVICEQUERY_GetPseudoChannelNumberFromServLocator"));
    return status;
}

STATUS SERVICEQUERY_GetEPGServiceListFilterDetails(
        _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
        _out_ ULONG *network_type,
        _out_ EPG_SERVICE_LIST_FILTER *broadcaster_filter,
        _out_ EPG_SERVICE_LIST_FILTER *ons_filter)
{
    STATUS status = ERROR;
    UBYTE filter_index = 0;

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
    return status;
}

STATUS SERVICEQUERY_GetServiceNameAtIndex(_in_ SORT_DATA *data,
        _out_ UBYTE *service_name, _in_out_  USHORT *size)
{
    /* No need to support. Need to be removed */
    return ERROR;
}

STATUS SERVICEQUERY_ProcessServiceBasedOnChannelNum(
        _in_ SERVICE_CHANNEL_NUM channel_num,
        _in_ EPG_SERVICE_LIST_FILTER*srv_filter,
        _in_ SERVICE_BELONGS_TO belongs_to, _out_ BOOLEAN *add_to_filtered_list)
{
    /* No need to support. Need to be removed */
    return ERROR;
}

BOOLEAN SERVICEQUERY_ProcessServiceBasedOnSlot(_in_ UBYTE belongs_to,
        _in_ USHORT service_slot, _in_ EPG_SERVICE_LIST_FILTER *srv_filter)
{
    /* No need to support. Need to be removed */
    return ERROR;
}

BOOLEAN SERVICEQUERY_ProcessSearchString(_in_ UBYTE* srv_title,
        _in_ USHORT srv_length, _in_ UBYTE (*string)[MAX_STRING_NAME_LEN],
        _in_ USHORT string_search_criteria)
{
    /* No need to support. Need to be removed */
    return ERROR;
}

STATUS SERVICEQUERY_CreateSortedServiceDatebase(_in_ SORT_ACTION action)
{
    /* No need to support. Need to be removed */
    return ERROR;
}

void SERVICEQUERY_ProcessNewSDT(_in_ BOOLEAN load_status)
{
    /* No need to support. Need to be removed */
    return;
}

STATUS SERVICEQUERY_FindNearestChannelNumber(_in_ BOOLEAN boundary_check,
        _in_ SERVICE_CHANNEL_NUM chan_num,
        _out_ SERVICE_CHANNEL_NUM *nearest_chan_num)
{
    /* No need to support. Need to be removed */
    return ERROR;
}

STATUS SERVICEQUERY_GetEPGServiceInfoForInvalidService(
        _in_ SERVICE_CHANNEL_NUM channel_num, _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetEPGServiceInfoForInvalidService"));

    if ((serv_info != NULL) && (channel_num != ILLEGAL_CHANNEL_NUMBER))
    {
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

    EPGE_DBG(("SERVICEQUERY_GetEPGServiceInfoForInvalidService: status[%d]",
            status));
    EPGE_EXIT_DBG(("SERVICEQUERY_GetEPGServiceInfoForInvalidService"));
    return status;
}

STATUS SERVICEQUERY_GetPrimaryServiceLocatorAtIndex(
        _in_out_ LOCATOR *locator, _in_ USHORT primary_srv_index)
{
    /* Need to check whether it is required */
    return ERROR;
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
            (IS_IP_DELIVERY(epg_serv_info.hybrid_serv_info.delivery_type)) &&
            (IS_IP_DELIVERY_SUB_TYPE_ABR(epg_serv_info.hybrid_serv_info.delivery_sub_type)))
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
    return status;
}

STATUS SERVICEQUERY_GetAlternateServiceLocator(
                _in_ SERVICE_QUERY_FILTER_TYPE  filter_type,
                _in_out_ LOCATOR                *src_locator)
{
    STATUS status = ERROR;
    DP_ALTERNATE_SERVICE_FILTER_TYPE filter = DP_ALTERNATE_SERVICE_FILTER_TYPE_LCN;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetAlternateServiceLocator"));
    EPGE_DBG(("SERVICEQUERY_GetAlternateServiceLocator:"));

    if(filter_type == SERVICE_QUERY_FILTER_TYPE_SERV_EQU_KEY)
    {
        filter = DP_ALTERNATE_SERVICE_FILTER_TYPE_SERV_EQU_KEY;
    }
    status = DBUTIL_GetAlternateServiceLocator(filter, src_locator);
    EPGE_DBG(("SERVICEQUERY_GetAlternateServiceLocator: "
        "DBUTIL_GetAlternateServiceLocator: status[%d]", status));
    EPGE_EXIT_DBG(("SERVICEQUERY_GetAlternateServiceLocator"));
    return status;
}

STATUS SERVICEQUERY_GetEPGServiceInfo(_in_ FIND_TYPE type,
        _in_ LOCATOR *serv_loc, _in_ SERVICE_CHANNEL_NUM *channel_num,
        _in_ BOOLEAN find_nearest_serv, _out_  EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetEPGServiceInfo"));
    EPGE_DBG(("SERVICEQUERY_GetEPGServiceInfo: type[%d]", type));

    if ((FIND_TYPE_SERVICE_LOCATOR == type) && (NULL != serv_loc))
    {
        status = DBUTIL_GetServiceInfoByLocator(serv_loc, serv_info, NULL, NULL);
    }
    else if ((FIND_TYPE_CHANNEL_NUMBER == type) && (NULL != channel_num))
    {
        status = DBUTIL_GetServiceInfoByLCN(*channel_num, serv_info, NULL, NULL);
    }
    EPGE_DBG(("SERVICEQUERY_GetEPGServiceInfo: status[%d]", status));
    EPGE_EXIT_DBG(("SERVICEQUERY_GetEPGServiceInfo"));
    return status;
}

/*************************** INTERNAL FUNCTIONS ******************************/
static void PrintEPGSerivceFilterDump(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
        _in_ USHORT filter_count)
{
#ifdef _DEBUG
    USHORT filter_index = 0;

    EPGE_DBG(("PrintEPGSerivceFilterDump"));

    for (filter_index = 0; filter_index < filter_count; ++filter_index)
    {
        EPGE_DBG(("~~~~~~~~~~ filter index = %d ~~~~~~~~~~~~~~~~", filter_index));

        EPGE_DBG(("servTypeMask[0x%x] netType[%d] Genre[%d] startChanNum[%d] endChanNum[%d]",
                srv_filter[filter_index].serv_type_mask,
                srv_filter[filter_index].net_type,
                srv_filter[filter_index].service_genre_info,
                srv_filter[filter_index].start_chan_num,
                srv_filter[filter_index].end_chan_num));

        EPGE_DBG(("numReqSer[%d] groupSortID[%d] favUserIDMask[%d] onsSourceMask[0x%x]",
                srv_filter[filter_index].num_required_serv,
                srv_filter[filter_index].group_sort_id,
                srv_filter[filter_index].fav_user_id_mask,
                srv_filter[filter_index].other_nw_source_mask));

        EPGE_DBG(("caTypeMask[0x%x]",srv_filter[filter_index].ca_type_mask));

        EPGE_DBG(("userListSource[%d]", srv_filter[filter_index].user_list_source));

        EPGE_DBG(("eitInfo[%d] listSortType[%d] listType[%d] listSubType[%d] "
                "epg_info_bits[%lu] filterMask[0x%x]",
                srv_filter[filter_index].eit_info,
                srv_filter[filter_index].list_sort_type,
                srv_filter[filter_index].list_type,
                srv_filter[filter_index].list_sub_type,
                srv_filter[filter_index].epg_info_bits,
                srv_filter[filter_index].filter_mask));
        EPGE_DBG(("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~"));
    }
#endif
}

/* List input validation */
static void GetFilterPropertyStatusMask(
        _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,
        _out_ ULONG *filter_property_mask)
{
    USHORT count = 0;

    EPGE_DBG(("GetFilterPropertyStatusMask"));

    *filter_property_mask = FPROP_NONE;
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
    STATUS status = OK;
    ULONG filter_property_mask = FPROP_NONE;

    if (NULL == serv_list)
    {
        return ERROR;
    }

    GetFilterPropertyStatusMask(serv_list->service_filter,
        serv_list->filter_count, &filter_property_mask);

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

    return status;
}

static void AssignFavouriteChannelNumber(_in_ USHORT fav_nv_slot,
        _in_ UBYTE user_id, _in_out_ EPG_SERVICE_INFO *serv_info)
{
    USHORT fav_chan_num = 0;

    serv_info->actual_channel_num = serv_info->pseudo_ch;
    if(OK == CLIENT_GetStartFavouriteChannelNumber(&fav_chan_num))
    {
        if (TRUE == CLIENT_IsFavPseudoNumberRangeDifferent())
        {
            serv_info->pseudo_ch = (fav_chan_num + fav_nv_slot);
        }
        else
        {
            serv_info->pseudo_ch = (fav_chan_num + (fav_nv_slot -
                (user_id * ENGAPIFavouritesUserMaxNumOfFavServices())));
        }
    }
    EPGE_DBG(("AssignFavouriteChannelNumber: actual channel num[%d] pseudo[%d]",
        serv_info->actual_channel_num, serv_info->pseudo_ch));
}

static SERVICE_CHANNEL_NUM GetFavouriteChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id)
{
    STATUS status = ERROR;
    SERVICE_CHANNEL_NUM actual_chan_num = ILLEGAL_CHANNEL_NUMBER;
    SLM_RECORD slm_record = {0};
    USHORT fav_start_chan_num = 0;

    status = DBUTIL_GetListDetailsFromListId(list_id, &slm_record);
    EPGE_DBG(("GetFavouriteChannelNumber: DBUTIL_GetListDetailsFromListId: "
        "status[%d] list_category[%d]", status, slm_record.list_category));
    if (OK == status)
    {
        if ((TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(chan_num)) &&
            ((EPG_SERVICE_LIST_CATEGORY_FAVOURITE == slm_record.list_category) ||
             ((EPG_SERVICE_LIST_CATEGORY_GENERAL == slm_record.list_category) &&
              ((SERVICEQUERY_GetFilteredGeneralListType(list_id)) & GENERAL_LIST_SUB_TYPE_MASK_FAV))) &&
            (ERROR != CLIENT_GetStartFavouriteChannelNumber(&fav_start_chan_num)))
        {
            DBUTIL_GetLCNAtIndex(list_id,
                (chan_num - fav_start_chan_num), &actual_chan_num);
        }
        else
        {
            actual_chan_num = chan_num;
        }
    }
    EPGE_DBG(("GetFavouriteChannelNumber: chan_num[%d] actual_chan_num[%d]",
            chan_num, actual_chan_num));
    return actual_chan_num;
}

static BOOLEAN FindServiceByValidChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
    _in_ UBYTE list_id, _out_ USHORT *service_index)
{
    BOOLEAN is_found = FALSE;
    SERVICE_CHANNEL_NUM actual_chan_num = ILLEGAL_CHANNEL_NUMBER;

    EPGE_DBG(("FindServiceByValidChannelNumber: chan_num[%d] list_id[%d]",
                chan_num, list_id));

    /* Get the actual channel number */
    actual_chan_num = GetFavouriteChannelNumber(chan_num, list_id);

    is_found = DBUTIL_FindService(FIND_TYPE_CHANNEL_NUMBER, NULL,
                    &actual_chan_num, list_id, service_index);

    EPGE_DBG(("FindServiceByValidChannelNumber: actual_chan_num[%d] is_found[%d]"
        " service_index[%d] ", actual_chan_num, is_found, *service_index));
    return is_found;
}

static BOOLEAN FindServiceByInvalidChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE list_id , _out_ USHORT *service_index)
{
    BOOLEAN is_found = FALSE;

    is_found = DBUTIL_FindService(FIND_TYPE_CHANNEL_NUMBER, NULL,
                    &chan_num, list_id, service_index);

    EPGE_DBG(("FindServiceByInvalidChannelNumber: chan_num[%d] is_found[%d] "
        "service_index[%d]", chan_num, is_found, *service_index));
    return is_found;
}

/*****************************************************************************/

