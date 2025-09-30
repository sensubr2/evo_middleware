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
*  Task/Module Name    :  Utitlity Module for DB access                       *
*  File Name           :  DbUtil.c                                            *
*  Author              :  Devendhiran Subbaiah                                *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to provide Utitlity for DB access         *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#ifndef _DBUTIL
#define _DBUTIL

// To be cleaned
/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "service_db_cfg.h"
#include "service_query.h"

/*{{{ Bit mask for the System flags }}}*/
#define SYSTEMFLAGS_BITMASK_GENERAL_SERVICE (BIT_SERVICE_IN_BAT | BIT_SERVICE_IN_IP)

#define sqlOR                           " OR "
#define sqlAND                          " AND "
#define sqlUNION                        " UNION ALL "

#define rdPARTY_FAVORITE_START                  (1000UL)

#define REC_POS_FROM_SERV_INDEX(x)      (x+1)

typedef struct _SERVICE_TRIPLET_LIST_CB
{
    SERVICE_REF srv_ref;
    USHORT size;
    USHORT index;
} SERVICE_TRIPLET_LIST_CB;

typedef struct _FIND_ITEM_CB
{
    BOOLEAN found;
    USHORT index;
} FIND_ITEM_CB;

typedef struct _GET_NAME_DATA
{
    UBYTE *name;
    USHORT length;
} GET_NAME_DATA;

/* Enum's to refer the Sorted Genaral sub list's index */
typedef enum _USER_LIST_SOURCE_TYPE
{
    USER_LIST_SOURCE_TYPE_BLOCK           = 1,
    USER_LIST_SOURCE_TYPE_FAVOURITE       = 2,
    USER_LIST_SOURCE_TYPE_PROFILE_SERVICE = 3,
    USER_LIST_SOURCE_TYPE_AUTO_FAV        = 4
} USER_LIST_SOURCE_TYPE;


typedef struct _DVB_SERVICE_REF_LIST_
{
    DVB_SERVICE_REF *serv_ref_list;
    USHORT current_index;
    USHORT max_service;
} DVB_SERVICE_REF_LIST;

typedef struct _SERVICE_INDEX_LIST_FILTER_
{
    EPG_SERVICE_LIST_FILTER serv_filter;
    LIST_SORT_CRITERIA sort_criteria;
} SERVICE_INDEX_LIST_FILTER;

typedef enum _DP_ALTERNATE_SERVICE_FILTER_TYPE_
{
   DP_ALTERNATE_SERVICE_FILTER_TYPE_LCN,
   DP_ALTERNATE_SERVICE_FILTER_TYPE_SERV_EQU_KEY,
} DP_ALTERNATE_SERVICE_FILTER_TYPE;

STATUS DBUTIL_GetServiceInfoAtIndex(_in_ UBYTE list_id,
        _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info);

STATUS DBUTIL_RemoveServiceList(_in_ UBYTE list_id);

STATUS DBUTIL_AddService(_in_ UBYTE list_id, _in_ USHORT service_index,
        _in_ LOCATOR *locator, _in_ SERVICE_CHANNEL_NUM channel_number);

STATUS DBUTIL_SetService(_in_ UBYTE list_id, _in_ USHORT service_index,
        _in_ LOCATOR *loc, _in_ SERVICE_CHANNEL_NUM channel_number,
        _out_ EPG_SERVICE_INFO *serv_info);

STATUS DBUTIL_RemoveServiceAtIndex(_in_ UBYTE list_id,
        _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info);

STATUS DBUTIL_RemoveAllService(_in_ UBYTE list_id);

STATUS DBUTIL_RemoveAllMarkedServices(_in_ UBYTE list_id);

STATUS DBUTIL_MarkFirstNNonStoredItems(_in_ UBYTE list_id, _in_ USHORT size,
        _out_ USHORT *marked_services);

BOOLEAN DBUTIL_GetMarkedState(_in_ USHORT service_index, _in_ UBYTE list_id);

STATUS DBUTIL_MarkUnmarkServiceAtIndex(_in_ USHORT service_index,
        _in_ UBYTE list_id, _in_ UBYTE mark_id);

STATUS DBUTIL_MarkUnMarkAllServices(_in_ UBYTE list_id, _in_ UBYTE mark_id);

STATUS DBUTIL_GetServiceInfoByLCN(_in_ SERVICE_CHANNEL_NUM channel_num,
            _out_  EPG_SERVICE_INFO *serv_info,
            _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info,
            _out_ USHORT *service_index);

STATUS DBUTIL_GetServiceInfoByLocator(_in_ LOCATOR *serv_loc,
            _out_  EPG_SERVICE_INFO *serv_info,
            _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info,
            _out_ USHORT *service_index);

STATUS DBUTIL_GetAlternateServiceLocator(
                _in_ DP_ALTERNATE_SERVICE_FILTER_TYPE   filter_type,
                _in_out_ LOCATOR                        *src_locator);

BOOLEAN DBUTIL_IsEITLoaded(_in_ LOCATOR *src_locator);

STATUS DBUTIL_GetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *service_name,
        _in_out_ USHORT *length);

STATUS DBUTIL_GetServiceProviderName(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_provider, _in_out_ USHORT *length);

STATUS DBUTIL_GetServiceDescription(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_desc, _in_out_ USHORT *length);

STATUS DBUTIL_GetPrivateEPGInfoBits(_in_ LOCATOR *serv_loc,
        _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *length);

STATUS DBUTIL_GetTimeshiftAvailableInfo(_in_ LOCATOR *serv_loc, _out_ BOOLEAN *timeshift_available);

STATUS DBUTIL_GetServiceLocatorFromType(_in_ SERVICE_TYPE svc_type,
        _out_ LOCATOR *serv_locator);

STATUS DBUTIL_IsLCNPresent(_in_ USHORT pseudo_ch, _out_ BOOLEAN *found);

STATUS DBUTIL_IsServicePresent(_in_ LOCATOR *service_locator,
        _out_ BOOLEAN *found);

STATUS DBUTIL_IsServicePresentInONSStored(_in_ LOCATOR *service_locator,
        _out_ BOOLEAN *is_found);

STATUS DBUTIL_IsServicePresentInONS (_in_ LOCATOR *service_locator,
        _out_ BOOLEAN *is_found);

STATUS DBUTIL_GetListDetailsFromListId(_in_ UBYTE list_id,
        _out_ SLM_RECORD *slm_record);

STATUS DBUTIL_UpdateSLM(_in_ UBYTE *sql_query, _in_ UBYTE *filter_string,
        _in_ UBYTE fav_user_id, _out_ EPG_SERVICE_LIST *serv_list);

STATUS DBUTIL_GetCMDCService_DeliveryParams(_in_ SERVICE_REF *service_ref,
                                _out_ IP_DELIVERY_DESC_EX *ip_delivery_params);

BOOLEAN DBUTIL_FindService(_in_ FIND_TYPE type, _in_ LOCATOR *locator,
        _in_ SERVICE_CHANNEL_NUM *chan_num, _in_ UBYTE list_id,
        _out_ USHORT *service_index);

STATUS DBUTIL_RemoveUser(USHORT user_id);

STATUS BLOCKED_CommitIntoDB(_in_ NVRAM_BLOCKED_CHANNEL *block_list);

STATUS DBUTIL_GetNumServiceBasedOnFrontEnd(_in_ FRONTEND_TYPE front_end_type,
                _out_ USHORT *num_services);

STATUS DBUTIL_GetRestartWindowDepth(_in_ LOCATOR *serv_loc,
                _out_ ULONG *window_depth);

SHORT DBUTIL_GetFirstFreeSlot(_in_ UBYTE list_id);

STATUS DBUTIL_DeFragmentServiceList(_in_ UBYTE list_id);

STATUS DBUTIL_MoveService(_in_ UBYTE list_id,
        _in_ USHORT from_index, _in_ USHORT to_index);

STATUS DBUTIL_SwapService(_in_ UBYTE list_id,
        _in_ USHORT index1, _in_ USHORT index2);

STATUS DBUTIL_GetLCNAtIndex(_in_ UBYTE list_id, _in_ USHORT service_index,
        _out_ SERVICE_CHANNEL_NUM *channel_num);

int DBUTIL_FindItemCallback(FIND_ITEM_CB *cb_data, int argc, char** argv,
        char** azColName);

STATUS DBUTIL_IsLCNPresentInONSStored(_in_ USHORT *lcn, _out_ BOOLEAN *is_found);

int DBUTIL_GetListSizeCallback(USHORT *size, int argc, char** argv, char** azColName);

STATUS DBUTIL_CreateServiceList(
            _in_ DVB_SERVICE_FILTER *serv_list_filter,
            _in_ DVB_SERVICE_REF    *serv_ref_list,
            _in_out_ USHORT         *serv_ref_list_size);

USHORT DBUTIL_CopyEPGServiceList(_in_ UBYTE dst_list_id,
        _in_ UBYTE src_list_id, _in_ USHORT oper_mask);
#endif

