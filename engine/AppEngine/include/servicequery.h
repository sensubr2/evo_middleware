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
*  Task/Module Name    :  Service Query Module	                              *
*  File Name           :  servicequery.h                                       *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Service database         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.20  $$Author:   surendras  $$Date:   14 Jun 2007 13:13:28  $ *
*                                                                             *
******************************************************************************/
#ifndef _SERVICEQUERY_H_
#define _SERVICEQUERY_H_

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#include "service_common.h"
#include "skippedservice.h"

/*******************External Functions Exposed************************/
/* A array of service lists will be maintained in servicelist.c. This will contain default (invalid values) on
* initialisation. Once the EPG requests for a list along with a filter, the query will be passed on to
* dvbsim and onsim modules to create the array of indexes for services belonging to this group.
* Servicelist module will maintain the pointer to this in the data structure */

/*List contains index array of broadcaster and Other network services  and filtering is based
on service type and network type and used by EPG in channel browsing , guide, and All
channel list screen*/

/*Macro to determine the size of sort data base */
#define DATA_SIZE (EPGE_DVBSIM_MAX_NUM_SERVICES + \
        EPGE_MAX_OTHER_NETWORK_SERVICES_STORED + EPGE_NV_MAX_FAV_SERVICES)

/* General list might have BROADCASTER/ONS/FAV sub list. By using this sub list ID,
 * we can find out the order of sub list. */
#define MAX_NUM_GENERAL_SUB_LIST (3)

#define SORTED_ONS_SERVICE_START_INDEX  (EPGE_DVBSIM_MAX_NUM_SERVICES)
#define SORTED_ONS_SERVICE_END_INDEX    (SORTED_ONS_SERVICE_START_INDEX + EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)

#define SORTED_FAV_SERVICE_START_INDEX  (SORTED_ONS_SERVICE_END_INDEX)
#define SORTED_FAV_SERVICE_END_INDEX    (SORTED_FAV_SERVICE_START_INDEX + EPGE_NV_MAX_FAV_SERVICES)

/*Macro to include the mark/unmark status in cache index. The cache index size is 16 bits ( 0-15).
*The 15th bit used to maintain the mark/unmark status*/
#define SET_MARK_STATE(__SIDX__,__OPID__) ((__SIDX__ & 0x7FFF)|((__OPID__<<15)&0x8000))

/*Macro to extract the service index only. This macro extracts the service index from the cache index
*by extracting the bits from 0-14*/
#define SERVICE_INDEX(__CACHEIDX__) (__CACHEIDX__ & 0x7FFF)

/*Macro to extract the operation ID only. This macro extracts the operation id either mark/unmark
*by extracting the 15th bit*/
#define GET_MARK_STATE(__CACHEIDX__) ((__CACHEIDX__ & 0x8000)>>15)

/*Macro to check whether the service is marked/unmarked*/
#define IS_SERVICE_MARKED(__CACHEIDX__) (GET_MARK_STATE(__CACHEIDX__) & LIST_MARK_TYPE_MARKED)

#define IS_ALL_COPY(__OPMASK__) (__OPMASK__ & LIST_COPY_ALL_MASK)
#define IS_ONLY_MARKED_COPY(__OPMASK__) (__OPMASK__ & LIST_COPY_ONLY_MARKED_MASK)

#define INVALID_SERVICE_INDEX         (0xFFFF)
#define INVALID_SERVICE_LIST_SIZE  (0xFFFF)
#define INVALID_CACHE_INDEX            (0xFFFF)

typedef struct _GENERAL_EPG_SERVICE_SUB_LIST
{
    UBYTE type;
    USHORT num_service;
    union
    {
        FILTERED_BROADCASTER_SERVICE_LIST *filtered_broadcaster_list;
        FILTERED_ONS_STORED_LIST *filtered_ons_list;
        FILTERED_FAVOURITE_LIST *filtered_fav_list;
    } filt_list;
} GENERAL_EPG_SERVICE_SUB_LIST;

/* General list might contains all the combination of sub list in different order.
 * so, to support the application request order, we are using the sub list
 * concept. */
typedef struct _GENERAL_EPG_SERVICE_LIST
{
    GENERAL_EPG_SERVICE_SUB_LIST sub_list[MAX_NUM_GENERAL_SUB_LIST];
}GENERAL_EPG_SERVICE_LIST;


typedef enum _GENERAL_EPG_SERVICE_LIST_SUB_TYPE
{
    GENERAL_EPG_SERVICE_LIST_SUB_TYPE_NONE              = 0,
    GENERAL_EPG_SERVICE_LIST_SUB_TYPE_BROADCASTER       = 1,
    GENERAL_EPG_SERVICE_LIST_SUB_TYPE_ONS_STORED        = 2,
    GENERAL_EPG_SERVICE_LIST_SUB_TYPE_FAV               = 3
} GENERAL_EPG_SERVICE_LIST_SUB_TYPE;

typedef enum _LIST_ACCESS_MODE
{
    LIST_ACCESS_MODE_NONE               = 0,
    LIST_ACCESS_MODE_READ_ONLY          = 1,
    LIST_ACCESS_MODE_READ_WRITE         = 2
}LIST_ACCESS_MODE;

/*List contains index array of Broadcaster and Other network services which set as
 favourite service and used by EPG in favourite guide*/
typedef struct
    _FAVOURITE_EPG_SERVICE_LIST
    {
        FILTERED_FAVOURITE_LIST *filter_fav_list;
    } FAVOURITE_EPG_SERVICE_LIST;

/*List contains index array of Broadcaster and Other network services which set as blocked service*/
typedef struct
    _BLOCK_EPG_SERVICE_LIST
    {
        FILTERED_BLOCKED_LIST* filter_block_list;
    } BLOCK_EPG_SERVICE_LIST;

/*List contains index array of Broadcaster and used by EPG in channel type guide */
typedef struct
    _CATEGORY_EPG_SERVICE_LIST
    {
        FILTERED_CATEGORY_SERVICE_LIST *filter_cat_list;
    } CATEGORY_EPG_SERVICE_LIST;

/*List contains index array of Broadcaster and used by EPG in channel type guide */
typedef struct
    _OTHER_NW_SEARCH_EPG_SERVICE_LIST
    {
        FILTERED_ONS_SEARCH_LIST *filtered_ons_list;
    } OTHER_NW_SEARCH_EPG_SERVICE_LIST;

typedef struct _OTHER_NW_STORED_EPG_SERVICE_LIST
{
    FILTERED_ONS_STORED_LIST *filtered_ons_list;
} OTHER_NW_STORED_EPG_SERVICE_LIST;

/*Structure to store service sort data i.e. type (BROADCASTER/ONS/Favourites) and main index */
typedef struct _SORT_DATA
{
    UBYTE belongs_to;
    USHORT main_index;
} SORT_DATA;

/*Sorted service list database used to create sorted filtered service list based on sort criteria.
This database is sorted in the following scenario
1> Box boot - up time 2>On new BAT/NIT arrival 3> After manual/auto search is performed
4> And on Favourite commit */

typedef struct _EPG_SERVICE_LIST_SORTED_DATABASE
{
    LIST_SORT_TYPE        list_sort_type;
    USHORT                list_size;
    USHORT                fav_list_size;
    SORT_DATA             data[DATA_SIZE];
} EPG_SERVICE_LIST_SORTED_DATABASE;

/* List contains channel numbers of BROADCASTER and Other network services which
   are listed in Auto favourites given by Statistics Engine. */
typedef struct
    _AUTO_FAVOURITE_EPG_SERVICE_LIST
    {
        FILTERED_AUTO_FAVOURITE_LIST *filter_auto_fav_list;
    } AUTO_FAVOURITE_EPG_SERVICE_LIST;

/*List contains index array of BROADCASTER and Other network services which set as
 allowed profile services */
typedef struct
    _PROFILE_EPG_SERVICE_LIST
    {
        FILTERED_PROFILE_SERVICE_LIST *filter_profile_serv_list;
    } PROFILE_EPG_SERVICE_LIST;

#ifdef FEATURE_SKIPPED_SERVICE
typedef struct
    _SKIPPED_EPG_SERVICE_LIST
    {
        FILTERED_SKIPPED_SERVICE_LIST *filter_skipped_serv_list;
    } SKIPPED_EPG_SERVICE_LIST;
#endif /* FEATURE_SKIPPED_SERVICE */

typedef struct _LIST_SET
    {
        GENERAL_EPG_SERVICE_LIST            general_serv_list;
        FAVOURITE_EPG_SERVICE_LIST          favourite_serv_list;
        BLOCK_EPG_SERVICE_LIST              block_serv_list;
        CATEGORY_EPG_SERVICE_LIST           category_serv_list;
        OTHER_NW_SEARCH_EPG_SERVICE_LIST    other_nw_search_list;
        OTHER_NW_STORED_EPG_SERVICE_LIST    other_nw_stored_list;
        AUTO_FAVOURITE_EPG_SERVICE_LIST     auto_favourite_serv_list;
        PROFILE_EPG_SERVICE_LIST            profile_serv_list;
#ifdef FEATURE_SKIPPED_SERVICE
        SKIPPED_EPG_SERVICE_LIST			skipped_serv_list;
#endif /* FEATURE_SKIPPED_SERVICE */
    } LIST_SET;

typedef struct
    _EPG_SERVICE_LIST
    {
        UBYTE                           is_valid;       /*if list is valid then 1 else 0*/
        UBYTE                           list_id;        /*list id represents the position of the list in list array*/
        UBYTE                           filter_count;   /*Represents number of filter in composite filter used to creat the list*/
        UBYTE                           list_category;  /*list category represents category of List*/
        UBYTE                           list_type;      /*Type of the list. value belongs to enum EPG_SERVICE_LIST_TYPE*/
        UBYTE                           list_sub_type;  /*Type of the list. value belongs to enum EPG_SERVICE_LIST_SUB_TYPE*/
        UBYTE                           list_counter;   /*Reference count of the list created by EPG*/
        USHORT                          list_size;      /*Size of the list*/
        USHORT                          num_valid_service;/* Number of valid services in the list */
        EPG_SERVICE_LIST_SORTED_DATABASE  *sorted_db;    /*sorted servic list data base */
        LIST_SORT_CRITERIA              criteria;       /*Store the Sort Criteria*/
        LIST_SET                        list;           /*Represents set of the list*/
        LIST_ACCESS_MODE                list_access_mode;      /*read only/ read and write */
        EPG_SERVICE_LIST_FILTER         service_filter[EPGE_MAX_FILTER_COUNT];/*Represents array of composite filter*/
    } EPG_SERVICE_LIST;

typedef enum
    _SERVICE_BELONGS_TO
    {
        SERVICE_BELONGS_TO_NONE = 0,
        SERVICE_BELONGS_TO_BROADCASTER  = 1,
        SERVICE_BELONGS_TO_FTA  = 2,
        SERVICE_BELONGS_TO_FAVOURITE  = 3
    } SERVICE_BELONGS_TO;


typedef enum
    _EPG_SERVICE_LIST_STATUS
    {
        NUM_LIST_EXCEED_MAX_GENERAL_LIST_CAPACITY               = 1,
        NUM_LIST_EXCEED_MAX_FAVOURITE_LIST_CAPACITY             = 2,
        NUM_LIST_EXCEED_MAX_BLOCK_LIST_CAPACITY                 = 3,
        NUM_LIST_EXCEED_MAX_CATEGORY_LIST_CAPACITY              = 4,
        NUM_LIST_EXCEED_MAX_OTHER_NETWORK_SEARCH_LIST_CAPACITY  = 5,
        NUM_LIST_EXCEED_MAX_OTHER_NETWORK_STORED_LIST_CAPACITY  = 6,
        NUM_LIST_EXCEED_MAX_DEVICE_LIST_CAPACITY                = 7,
        NUM_LIST_EXCEED_MAX_AUTO_FAVOURITES_LIST_CAPACITY       = 8,
        NUM_LIST_EXCEED_MAX_PROFILE_SERVICE_LIST_CAPACITY       = 9
#ifdef FEATURE_SKIPPED_SERVICE
        , NUM_LIST_EXCEED_MAX_SKIPPED_SERVICE_LIST_CAPACITY     = 10
#endif /* FEATURE_SKIPPED_SERVICE */
    } EPG_SERVICE_LIST_STATUS;

typedef enum
    _EPG_SERVICE_LIST_SORT_TYPE
    {
        EPG_SERVICE_LIST_SORT_TYPE_NONE  = 0,
        EPG_SERVICE_LIST_SORT_TYPE_PCN   = 1
    } EPG_SERVICE_LIST_SORT_TYPE;



typedef enum _FILTER_PROPERTY_MASK
{
    FPROP_NONE                                    = 0x00000000,
    FPROP_NETWORK_TYPE_OTHER_MASK                 = 0x00000001,
    FPROP_NETWORK_TYPE_BROADCASTER_MASK           = 0x00000002,
    FPROP_ONIT_SERVICE_LIST_SOURCE_STORED_MASK    = 0x00000004,
    FPROP_ONIT_SERVICE_LIST_SOURCE_SEARCH_MASK    = 0x00000010,
    FPROP_SERVICE_CATEGORY_MASK                   = 0x00000020,
    FPROP_FAV_ALL_USER_MASK                       = 0x00000080,
    FPROP_BLOCKED_LIST_MASK                       = 0x00000100,
    FPROP_MANUAL_LIST_MASK                        = 0x00000200,
    FPROP_UNIQUE_LIST_MASK                        = 0x00000400,
    FPROP_AUTO_LIST_TYPE_MASK                     = 0x00000800,
    FPROP_LIST_SUB_TYPE_VALID_MASK                = 0x00001000,
    FPROP_LIST_SUB_TYPE_ALL_MASK                  = 0x00002000,
    FPROP_SERVICE_FILTER_MASK                     = 0x00004000,
    FPROP_ONSIM_FAV_LIST_MASK                     = 0x00008000,
    FPROP_BROADCASTER_FAV_LIST_MASK               = 0x00010000,
    FPROP_AUTO_FAV_LIST_MASK                      = 0x00020000,
    FPROP_SATELLITE_ID_MASK                       = 0x00040000,
    FPROP_SEARCH_STRING_MASK                      = 0x00080000,
    FPROP_ACCESS_CRITERIA_MASK                    = 0x00100000,
    FPROP_PROFILE_SERVICE_MASK                    = 0x00200000,
    FPROP_CA_TYPE_FILTER_MASK                     = 0x00400000,
    FPROP_DELIVERY_TYPE_MASK                      = 0x00800000,
#ifdef FEATURE_SKIPPED_SERVICE
    FPROP_SKIPPED_LIST_MASK                       = 0x01000000,
#endif /* FEATURE_SKIPPED_SERVICE */
    FPROP_LIST_SUB_TYPE_INVALID_MASK              = 0x02000000
}FILTER_PROPERTY_MASK;

typedef enum _SERVICE_QUERY_FILTER_TYPE
{
    SERVICE_QUERY_FILTER_TYPE_LCN,
    SERVICE_QUERY_FILTER_TYPE_SERV_EQU_KEY
} SERVICE_QUERY_FILTER_TYPE;

typedef enum _SORT_ACTION
{
    SORT_ACTION_NONE = 0x00,
    SORT_ACTION_SRV_QUERY_INIT = 0x01,
    SORT_ACTION_FAV_UPDATE = 0x02,
    SORT_ACTION_BROADCASTER_UPDATE = 0x03,
    SORT_ACTION_ONS_UPDATE = 0x04,
    SORT_ACTION_SDT_UPDATE = 0x05
}SORT_ACTION;

/* Enumerations to handle servicequery module ERRORS */
typedef enum _SQ_ERROR
{
    SQ_ERROR_SERVICE_NOT_FOUND = 1
}SQ_ERROR;

/*Sort criteria order passed by EPG to get the services by sorted order
  from sorted database */
typedef enum _LIST_MARK_TYPE
{
    LIST_MARK_TYPE_UNMARKED = 0,
    LIST_MARK_TYPE_MARKED = 1
} LIST_MARK_TYPE;

typedef enum _LIST_MARK_STATUS
{
    LIST_MARK_FAIL = 0,
    LIST_MARK_SUCCESS = 1
} LIST_MARK_STATUS;


typedef enum _LIST_COPY_MASK
{
    LIST_COPY_ONLY_MARKED_MASK = 0x01,
    LIST_COPY_ALL_MASK = 0x02,
    LIST_COPY_UNIQUE_MASK = 0x04,
    LIST_COPY_DUPLICATES_MASK = 0x08,
    LIST_COPY_AND_HIDE_NOT_FOUND_SERVICES_MASK = 0x10
} LIST_COPY_MASK;

typedef enum _REMOVE_TYPE
{
    REMOVE_ONLY_MARKED_SERVICES = 0,
    REMOVE_ALL_SERVICES = 1
}REMOVE_TYPE;

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

typedef enum
    _EPG_SERVICE_LIST_CATEGORY
    {
        EPG_SERVICE_LIST_CATEGORY_NONE                  = 0,
        EPG_SERVICE_LIST_CATEGORY_GENERAL               = 1,
        EPG_SERVICE_LIST_CATEGORY_FAVOURITE             = 2,
        EPG_SERVICE_LIST_CATEGORY_BLOCK                 = 3,
        EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE			= 4,
        EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH  = 5,
        EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED  = 6,
        EPG_SERVICE_LIST_CATEGORY_AUTO_FAVORITES        = 7,
        EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES      = 8
#ifdef FEATURE_SKIPPED_SERVICE
        , EPG_SERVICE_LIST_CATEGORY_SKIPPED             = 9
#endif /* FEATURE_SKIPPED_SERVICE */
    }EPG_SERVICE_LIST_CATEGORY;

/* SI prefernces for Hybrid services */
typedef enum _SI_PREFERENCE_FOR_HYBRID_SERVICE
{
    SI_PREFERENCE_CURRENT_DECODING_SERVICE = 0x00,  /* Request SI with current source srv_ref */
    SI_PREFERENCE_IP_OVER_SAT = 0x01    /* if EITSC not loaded from SAT then fetch from IP */
}SI_PREFERENCE_FOR_HYBRID_SERVICE;

typedef enum _FIND_TYPE
{
    FIND_TYPE_SERVICE_LOCATOR,
    FIND_TYPE_CHANNEL_NUMBER
} FIND_TYPE;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

/*********************************************************************/
/* Function: ENGAPIServiceListGetEPGServiceList                      */
/*                                                                   */
/* Description: Get the EPG_SERVICE_LIST based on filter passed by   */
/*              EPG                                                  */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:  _in_ EPG_SERVICE_LIST_FILTER *srv_filter             */
/*              _out_ EPG_SERVICE_LIST *serv_list                    */
/*              _in_ EPG_SERVICE_LIST_CATEGORY list_cat              */
/*              _in_ UBYTE filter_count                              */
/*              _out_ EPG_SERVICE_LIST_STATUS *list_status           */
/*********************************************************************/
STATUS ENGAPIServiceQueryGetEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list,
                _out_ EPG_SERVICE_LIST_STATUS *list_status,  _in_ LIST_SORT_CRITERIA *criteria);

/*********************************************************************/
/* Function: ENGAPIServiceListGetServiceInfoAtIndex                  */
/*                                                                   */
/* Description: Gets the Service Information at a particulat index   */
/*              for a particular list.                               */
/* Returns:                                                          */
/*   STATUS     OK      : if success                                 */
/*                      :                                            */
/* Parameters:  _in_ UBYTE list_id                                   */
/*              _in_ USHORT service_index                            */
/*              _out_ EPG_SERVICE_INFO *serv_info                    */
/*********************************************************************/
STATUS
   ENGAPIServiceQueryGetServiceInfoAtIndex (_in_ UBYTE list_id, _in_ USHORT service_index,
                                            _out_ EPG_SERVICE_INFO *serv_info);

/*********************************************************************/
/* Function: ENGAPIServiceQueryFindService                           */
/*                                                                   */
/* Description: Find the service in list.This function used by EPG to*/
/*              highlight the currently tuned service in the list    */
/* Returns:                                                          */
/*   BOOLEAN     :TRUE if service found else FALSE                   */
/*                      :                                            */
/* Parameters:  _in_ LOCATOR locator                                 */
/*              _in_ UBYTE list_id                                   */
/*              _out_ USHORT *service_index                          */
/*********************************************************************/
BOOLEAN
    ENGAPIServiceQueryFindService( _in_ LOCATOR locator, _in_ UBYTE list_id , _out_ USHORT *service_index);

/*********************************************************************/
/* Function: ENGAPIServiceQueryFindServiceByChannelNumber            */
/*                                                                   */
/* Description: Find the service in list by channel number.          */
/*                                                                   */
/* Returns:                                                          */
/*   BOOLEAN     :TRUE if service found else FALSE                   */
/*                      :                                            */
/* Parameters:  _in_ SERVICE_CHANNEL_NUM chan_num                    */
/*              _in_ UBYTE list_id                                   */
/*              _out_ USHORT *service_index                          */
/*********************************************************************/
BOOLEAN ENGAPIServiceQueryFindServiceByChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
    _in_ UBYTE list_id , _in_ BOOLEAN invalid_service, _out_ USHORT *service_index);

/*********************************************************************/
/* Function: ENGAPIServiceQueryFindServ                              */
/*                                                                   */
/* Description: Find the service in list                             */
/*                                                                   */
/* Returns:                                                          */
/*   BOOLEAN     :TRUE if service found else FALSE                   */
/*                      :                                            */
/* Parameters:  _in_ EPG_SERVICE_INFO *serv_info                    */
/*              _in_ UBYTE list_id                                   */
/*              _out_ USHORT *service_index                          */
/*********************************************************************/
BOOLEAN ENGAPIServiceQueryFindServ(_in_ EPG_SERVICE_INFO *serv_info, _in_ UBYTE list_id, _out_ USHORT *service_index);


/*********************************************************************/
/* Function: ENGAPIServiceListDestroy                                */
/*                                                                   */
/* Description: Clears the SERVICE LIST based on list_id and destroy */
/*              the other module list also which associated with this*/
/*              list id                                              */
/* Returns:                                                          */
/*   BOOLEAN     OK      :if success                                 */
/*                      :                                            */
/* Parameters:  _in_ UBYTE list_id                                   */
/*                                                                   */
/*********************************************************************/
STATUS
    ENGAPIServiceQueryDestroyEPGServiceList(_in_ UBYTE list_id);

/*********************************************************************/
/* Function: ENGAPIServiceQueryAddService                            */
/*                                                                   */
/* Description: Add Service in the module like favouirte/block/ONS   */
/*              which pointed by EPGService LIst according to list ID*/
/* Returns:                                                          */
/*   BOOLEAN     OK      :                                           */
/*                      :                                            */
/* Parameters:  _in_ UBYTE list_id                                   */
/*              _in_ USHORT service_index                            */
/*              _in_ LOCATOR *loc                                    */
/*		   _in_ SERVICE_CHANNEL_NUM channel_number					 */
/*********************************************************************/
STATUS
    ENGAPIServiceQueryAddService(_in_ UBYTE list_id, _in_ USHORT service_index, _in_ LOCATOR *loc,
    										_in_ SERVICE_CHANNEL_NUM channel_number);


/*********************************************************************/
/* Function: ENGAPIServiceQueryAddAllService                         */
/*                                                                   */
/* Description: Add All Service in the module like favouirte/block/  */
/*              ONS which pointed by EPGService LIst according to    */
/*              list ID                                              */
/* Returns:                                                          */
/* STATUS:      OK, if success                                       */
/*                                                                   */
/* Parameters:  _in_ UBYTE list_id                                   */
/*********************************************************************/
STATUS ENGAPIServiceQueryAddAllService(_in_ UBYTE list_id);


/*********************************************************************/
/* Function: ENGAPIServiceQuerySetService                            */
/*                                                                   */
/* Description: Set the service at given index in respective list    */
/*              like favouirte/block and return the element          */
/*              previously at the specified position.                */
/* Returns:                                                          */
/*   BOOLEAN        OK  : Successfull                                */
/*                 ERROR: Failure                                    */
/*                                                                   */
/*********************************************************************/
STATUS ENGAPIServiceQuerySetService(_in_ UBYTE list_id, _in_ USHORT service_index,
    _in_ LOCATOR *loc, _in_ SERVICE_CHANNEL_NUM channel_number, _out_ EPG_SERVICE_INFO *serv_info);


/*********************************************************************/
/* Function: ENGAPIServiceQueryRemoveServiceAtIndex                  */
/*                                                                   */
/* Description: Remove Service At Index from the module like         */
/*              favouirte/block/ONS which pointed by EPGService      */
/*              LIst according to list ID                            */
/*                                                                   */
/* Returns:                                                          */
/*   BOOLEAN     OK      :                                           */
/*                      :                                            */
/* Parameters:  _in_ UBYTE list_id                                   */
/*             _in_ USHORT service_index                             */
/*              _out_ EPG_SERVICE_INFO *serv_info                    */
/*********************************************************************/
STATUS
    ENGAPIServiceQueryRemoveServiceAtIndex(_in_ UBYTE list_id, _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info);

/*********************************************************************/
/* Function: ENGAPIServiceQueryRemoveAllService                      */
/*                                                                   */
/* Description: Remove all services from the module like             */
/*              favouirte/block/ONS which pointed by EPGService      */
/*              LIst according to list ID                            */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ UBYTE list_id                                   */
/*                                                                   */
/*********************************************************************/
STATUS
    ENGAPIServiceQueryRemoveAllService(_in_ UBYTE list_id);

/*********************************************************************/
/* Function: ENGAPIServiceQueryRemoveAllMarkedServices               */
/*                                                                   */
/* Description: Remove all marked services from the module           */
/*              Favouirte, Block & ONS                               */
/*                                                                   */
/* Parameters: _in_ UBYTE list_id                                    */
/*                                                                   */
/* Returns: USHORT num_removed_services: Number of removed services  */
/*********************************************************************/
USHORT ENGAPIServiceQueryRemoveAllMarkedServices(_in_ UBYTE list_id);

/************************************************************************/
/* Function: ENGAPIServiceQueryCommitEPGServiceList                     */
/*                                                                      */
/* Description: Commit Modifiable EPG Service List                      */
/*              (favouirte/block/ONS) which pointed by EPGService       */
/*              LIst according to list Category                         */
/* Operation - COMMIT_OPER_MARK_DELETED: will mark not found service as */
/*    deleted in the stored service list.                               */
/* Operation - COMMIT_OPER_REMOVE_DUPLICATE: will check whether service */
/*    is already stored. If already stored, it will not be added again. */
/* Returns:                                                             */
/*   STATUS     OK      :   if success                                  */
/*                      :                                               */
/* Parameters:  _in_ UBYTE list_category                                */
/*                                                                      */
/************************************************************************/
STATUS ENGAPIServiceQueryCommitEPGServiceList(_in_ UBYTE list_category,
    _in_ USHORT oper_mask);

/*********************************************************************/
/* Function: ENGAPIServiceQueryRollBackEPGServiceList                */
/*                                                                   */
/* Description: RollBack Modifiable EPG Service List                 */
/*              (favouirte/block/ONS) which pointed by EPGService    */
/*              LIst according to list ID                            */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ UBYTE list_category                             */
/*                                                                   */
/*********************************************************************/
STATUS
    ENGAPIServiceQueryRollBackEPGServiceList(_in_ UBYTE list_category);

/*********************************************************************/
/* Function: ENGAPIServiceQueryMoveService                           */
/*                                                                   */
/* Description: TO move the services from one index to another       */
/*              index from the module like favouirte/block/ONS which */
/*              pointed by EPGService LIst according to list ID      */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ UBYTE list_id                                   */
/*              _in_ USHORT from_index                               */
/*              _in_ USHORT to_index                                 */
/*********************************************************************/
STATUS
    ENGAPIServiceQueryMoveService(_in_ UBYTE list_id, _in_ USHORT from_index, _in_ USHORT to_index);

/*********************************************************************/
/* Function: ENGAPIServiceQueryDeFragmentServiceList                 */
/*                                                                   */
/* Description: TO remove the holes present in Service List          */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ UBYTE list_id                                   */
/*********************************************************************/
STATUS
    ENGAPIServiceQueryDeFragmentServiceList(_in_ UBYTE list_id);

/*********************************************************************/
/* Function: ENGAPIServiceQuerySwapService                           */
/*                                                                   */
/* Description: TO swap the services from one index to another       */
/*              index from the module like favouirte/block/ONS which */
/*              pointed by EPGService LIst according to list ID      */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ UBYTE list_id                                   */
/*              _in_ USHORT index1                                   */
/*              _in_ USHORT index2                                   */
/*********************************************************************/
STATUS
    ENGAPIServiceQuerySwapService(_in_ UBYTE list_id, _in_ USHORT index1, _in_ USHORT index2);

/*********************************************************************/
/* Function: ENGAPIServiceQueryGetFirstFreeSlot                      */
/*                                                                   */
/* Description: To get the first free slot from given list.          */
/*                                                                   */
/* Returns:    free slot index                                       */
/*                      :                                            */
/* Parameters:  _in_ USHORT list_id                                  */
/*********************************************************************/
SHORT ENGAPIServiceQueryGetFirstFreeSlot(_in_ UBYTE list_id);

/*********************************************************************/
/* Function: ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator	 */
/*                                                                   */
/* Description: Function to Get the EPG service information for the  */
/*              particular LOCATOR received as parameter             */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ LOCATOR *serv_loc								 */
/*          _out_  EPG_SERVICE_INFO *serv_info						 */
/*********************************************************************/

STATUS
	ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc, _out_  EPG_SERVICE_INFO *serv_info);

/*********************************************************************/
/* Function: ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber         */
/*                                                                   */
/* Description: Get DVBServiceFilter from EPGServiceListFilter       */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:      _in_ SERVICE_CHANNEL_NUM channel_num             */
/*                  _in_ SOURCE_TYPE source_type                     */
/*                  _out_ EPG_SERVICE_INFO *serv_info                */
/*********************************************************************/
STATUS ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber(_in_ SERVICE_CHANNEL_NUM channel_num,
            _in_ SOURCE_TYPE source_type, _in_ BOOLEAN find_nearest_serv, _out_ EPG_SERVICE_INFO *serv_info);

/*********************************************************************/
/* Function : ENGAPIServiceQueryGetSIPreferredServiceInfo				 */
/*                                                                   */
/* Description : Method gets service info based on client config	 */
/*				 i.e., if the service is Hybrid	and If this switch   */
/*				 is enabled with �SI_PREFERENCE_CURRENT_DECODING	 */
/*			     _SERVICE� then service reference of current source	 */
/*			     will be returned. If "SI_PREFERENCE_IP_OVER_SAT"	 */
/*				 is enabled then method returns service info of		 */
/*				 alternate service (of the current service) if the	 */
/*				 service is Hybrid service and EIT Sch is not loaded */
/*				 for the current service. If the EIT Sch is available*/
/*				 for the current service or the current service is   */
/*				 not Hybrid service, then method returns STATUS OK.	 */

/*							                                         */
/* Parameters :  _in_out_ EPG_SERVICE_INFO *service_info              */
/*                                                                   */
/* Returns:  STATUS ERROR if fails to get info else OK				 */
/*********************************************************************/
STATUS ENGAPIServiceQueryGetSIPreferredServiceInfo(_in_out_ EPG_SERVICE_INFO *service_info);

/*********************************************************************/
/* Function: SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter*/
/*                                                                   */
/* Description: Function to Get DVBServiceFilter from                */
/*              EPGServiceListFilter                                 */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ EPG_SERVICE_LIST_FILTER * epg_serv_filter       */
/*          _out_ DVB_SERVICE_FILTER * dvb_serv_filter               */
/*********************************************************************/
STATUS
    SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter(_in_ EPG_SERVICE_LIST_FILTER * epg_serv_filter,
                                                                            _out_ DVB_SERVICE_FILTER * dvb_serv_filter);

/*********************************************************************/
/* Function: SERVICEQUERY_GetPseudoChannelNumberFromServLocator      */
/*                                                                   */
/* Description: Get Pseudo Channel Number From ServLocator           */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ LOCATOR *serv_loc                               */
/*              _out_ SERVICE_CHANNEL_NUM *pseudo_ch                 */
/*********************************************************************/
STATUS
    SERVICEQUERY_GetPseudoChannelNumberFromServLocator(_in_ LOCATOR *serv_loc, _out_ SERVICE_CHANNEL_NUM *pseudo_ch);

/*********************************************************************/
/* Function: SERVICEQUERY_GetEPGServiceListFilterDetails             */
/*                                                                   */
/* Description: Function to get EPG Service filter details           */
/*              according to composite service filter.               */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ EPG_SERVICE_LIST_FILTER *srv_filter             */
/*                      _in_ UBYTE filter_count                      */
/*                      _out_ ULONG *network_type                    */
/*              _out_ EPG_SERVICE_LIST_FILTER *bat_filter            */
/*              _out_ EPG_SERVICE_LIST_FILTER *ons_filter            */
/*********************************************************************/
STATUS
    SERVICEQUERY_GetEPGServiceListFilterDetails(_in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count,  _out_ ULONG *network_type,
                                        _out_ EPG_SERVICE_LIST_FILTER *bat_filter , _out_ EPG_SERVICE_LIST_FILTER *ons_filter );

/*********************************************************************/
/* Function: SERVICEQUERY_ProcessServiceBasedOnSlot                  */
/*                                                                   */
/* Description: Function to process the service according            */
/*              to service belongs to BROADCASTER or Other Network.  */
/*              based on slot                                        */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:    _in_ UBYTE belongs_to                              */
/*              _in_ USHORT service_slot                             */
/*                      _in_ EPG_SERVICE_LIST_FILTER*srv_filter      */
/*                      _in_ SORT_DATA data                          */
/*                      _in_ LIST_SORT_TYPE criteria_type            */
/*********************************************************************/
BOOLEAN
    SERVICEQUERY_ProcessServiceBasedOnSlot( _in_ UBYTE belongs_to,
    _in_ USHORT service_slot, _in_ EPG_SERVICE_LIST_FILTER*srv_filter);

/*********************************************************************/
/* Function: SERVICEQUERY_ProcessServiceBasedOnChannelNum            */
/*                                                                   */
/* Description: Function to process the service according to service */
/*          channel belongs to BROADCASTER or Other Network based on */
/*              number. If service is not availabe then it returns	 */
/*				SQ_ERROR_SERVICE_NOT_FOUND.							 */
/*                                                                   */
/* Returns: STATUS OK if success else SQ_ERROR_SERVICE_NOT_FOUND	 */
/*                      :                                            */
/* Parameters:  _in_ SERVICE_CHANNEL_NUM channel_num                 */
/*                      _in_ EPG_SERVICE_LIST_FILTER*srv_filter      */
/*                      _in_ SERVICE_BELONGS_TO belongs_to			 */
/*                      _out_ BOOLEAN *add_to_filtered_list			 */
/*********************************************************************/
STATUS SERVICEQUERY_ProcessServiceBasedOnChannelNum(
    _in_ SERVICE_CHANNEL_NUM channel_num, _in_ EPG_SERVICE_LIST_FILTER*srv_filter,
    _in_ SERVICE_BELONGS_TO belongs_to, _out_ BOOLEAN *add_to_filtered_list);

/*********************************************************************/
/* Function: SERVICEQUERY_CreateSortedServiceDatebase                */
/*                                                                   */
/* Description:Function to sort all the service database NIT/BAT/    */
/*            ONS/FAV)                                               */
/* Returns:                                                          */
/* STATUS     OK      :   if success                                 */
/*********************************************************************/
STATUS SERVICEQUERY_CreateSortedServiceDatebase(_in_ SORT_ACTION action);

/*********************************************************************/
/* Function: SERVICEQUERY_InitGlobals                                */
/*                                                                   */
/* Description:Function To Initialize Unitialized global variable    */
/*                                                                   */
/*********************************************************************/
void SERVICEQUERY_InitGlobals(void);

/*********************************************************************/
/* Function: SERVICEQUERY_Init                                       */
/*                                                                   */
/* Description:Function will sort the service data base              */
/*                                                                   */
/*********************************************************************/
STATUS SERVICEQUERY_Init(void);

/*********************************************************************/
/* Function: SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber   */
/*                                                                   */
/* Description: Get service information from actual channel number   */
/* This function will return service info even if the passed channel */
/* is marked as invalid                                              */
/*                                                                   */
/*********************************************************************/
STATUS SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(_in_ SERVICE_CHANNEL_NUM channel_num,
            _out_ EPG_SERVICE_INFO *serv_info, _in_ BOOLEAN find_nearest_serv);

/*********************************************************************/
/* Function: SERVICEQUERY_ProcessSearchString                        */
/*                                                                   */
/* Description: Function to process the SearchString                 */
/*                                                                   */
/* Returns:                                                          */
/*   BOOLEAN     TRUE   :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ UBYTE* srv_title                                */
/*              _in_ USHORT srv_length                               */
/*              _in_ UBYTE** *string)[MAX_STRING_NAME_LEN]           */
/*              _in_ USHORT search_criteria                          */
/*********************************************************************/
BOOLEAN SERVICEQUERY_ProcessSearchString(_in_ UBYTE* srv_title,
            _in_ USHORT srv_length,
            _in_ UBYTE (*string)[MAX_STRING_NAME_LEN],
            _in_ USHORT string_search_criteria);

/*********************************************************************/
/* Function: SERVICEQUERY_ProcessNewSDT                              */
/*                                                                   */
/* Description: Function to process the new SDT                      */
/*                                                                   */
/* Returns:    void                                                  */
/*                      :                                            */
/* Parameters:  _in_ BOOLEAN load_status                             */
/*********************************************************************/
void
    SERVICEQUERY_ProcessNewSDT(_in_ BOOLEAN load_status);

/*********************************************************************/
/* Function: SERVICEQUERY_GetServiceNameAtIndex                      */
/*                                                                   */
/* Description: Function to process the new SDT                      */
/*                                                                   */
/* Returns:    void                                                  */
/*                      :                                            */
/* Parameters:  _in_ SORT_DATA *data                                 */
/*              _out_ UBYTE *service_name                           */
/*              _in_out_  USHORT *size                              */
/*********************************************************************/
STATUS SERVICEQUERY_GetServiceNameAtIndex(_in_ SORT_DATA  *data,
    _out_ UBYTE *service_name,_in_out_  USHORT *size);

/*********************************************************************/
/* Function: SERVICEQUERY_FindNearestChannelNumber                   */
/*                                                                   */
/* Description: To find the nearest match if input channel number not*/
/* found in service list                                             */
/*                                                                   */
/* Returns : STATUS OK if success otherwise                          */
/*                        returns ERROR                              */
/*                                                                   */
/*                                                                   */
/*  Parameters _in_ BOOLEAN boundary_check                           */
/*             _in_ SERVICE_CHANNEL_NUM chan_num                     */
/*             _out_ SERVICE_CHANNEL_NUM *nearest_chan_num           */
/*********************************************************************/
STATUS SERVICEQUERY_FindNearestChannelNumber(_in_ BOOLEAN boundary_check,
_in_ SERVICE_CHANNEL_NUM chan_num, _out_ SERVICE_CHANNEL_NUM *nearest_chan_num);

/*********************************************************************/
/* Function: SERVICEQUERY_GetEPGServiceInfoForInvalidService         */
/*                                                                   */
/* Description: Method gets the EPG service info for the invalid     */
/*				service list (services which are not persent in the  */
/*		BROADCASTER list but available in BLOCK or FAV service list).*/
/*              For those type of services channel no and locator    */
/*				type will be filled and user info bit will be set to */
/*				false (not available).                               */
/*                                                                   */
/*  Parameters  _in_ SERVICE_CHANNEL_NUM channel_num                 */
/*              _out_ EPG_SERVICE_INFO *serv_info                    */
/*                                                                   */
/* Returns : STATUS OK if success otherwise ERROR.                   */
/*********************************************************************/
STATUS SERVICEQUERY_GetEPGServiceInfoForInvalidService(
     _in_ SERVICE_CHANNEL_NUM channel_num, _out_ EPG_SERVICE_INFO *serv_info);

/*********************************************************************/
/* Function : ENGAPIServiceQueryGetMarkedState                       */
/*                                                                   */
/* Description : Method to get the Mark status of the service        */
/*               based on the input index                            */
/*                                                                   */
/* Parameters :_in_ USHORT service_index                             */
/*             _in_ UBYTE list_id                                    */
/*                                                                   */
/* Returns : BOOLEAN mark_status if TRUE then the service is marked  */
/*           otherwise FALSE.                                        */
/*********************************************************************/
BOOLEAN ENGAPIServiceQueryGetMarkedState(_in_ USHORT service_index,
    _in_ UBYTE list_id);

/*********************************************************************/
/* Function : ENGAPIServiceQueryMarkUnmarkServiceAtIndex             */
/*                                                                   */
/* Description : Method to set the mark/unmark for services          */
/*               based on the input index in the service list        */
/*                                                                   */
/* Parameters :_in_ USHORT service_index                             */
/*             _in_ UBYTE list_id                                    */
/*             _in_ UBYTE mark_id                                    */
/*                                                                   */
/* Returns : USHORT mark_unmark_result : The service is either       */
/*           marked or unmarked.                                     */
/*********************************************************************/
USHORT ENGAPIServiceQueryMarkUnmarkServiceAtIndex(_in_ USHORT service_index,
    _in_ UBYTE list_id, _in_ UBYTE mark_id);

/*********************************************************************/
/* Function : ENGAPIServiceQueryMarkUnmarkAllServices                */
/*                                                                   */
/* Description : Method to set the mark/unmark for all theservices   */
/*               based on the input list_id in the list              */
/*                                                                   */
/* Parameters : _in_ UBYTE list_id                                   */
/*              _in_ UBYTE mark_id                                   */
/*                                                                   */
/* Returns : USHORT num_services : Number of services which are      */
/*           either marked or unmarked.                              */
/*********************************************************************/
USHORT ENGAPIServiceQueryMarkUnmarkAllServices(_in_ UBYTE list_id,
    _in_ UBYTE mark_id);

/*********************************************************************/
/* Function : ENGAPIServiceQueryCopyEPGServiceList                   */
/*                                                                   */
/* Description : Method to copy the services based on the input      */
/*               param oper_mask                                     */
/*                                                                   */
/* Parameters : _in_ UBYTE destination_list_id                       */
/*              _in_ USHORT oper_mask                                */
/*              _in_ UBYTE source_list_id                            */
/*                                                                   */
/* Returns : USHORT num_copied_services : Number of copied services. */
/*********************************************************************/
USHORT ENGAPIServiceQueryCopyEPGServiceList(_in_ UBYTE dst_list_id,
    _in_ UBYTE src_list_id, _in_ USHORT oper_mask);

/*********************************************************************/
/* Function : ENGAPIServiceQueryMarkFirstNNonStoredItems             */
/*                                                                   */
/* Description : Method to set the mark for the first ONS services   */
/*               based on the input param size                       */
/*                                                                   */
/* Parameters : _in_ UBYTE list_id                                   */
/*              _in_ USHORT size                                     */
/*                                                                   */
/* Returns : USHORT marked_services : Number of marked services.     */
/*********************************************************************/
USHORT ENGAPIServiceQueryMarkFirstNNonStoredItems(_in_ UBYTE list_id,
    _in_ USHORT size);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/*********************************************************************/
/* Function: ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator	 */
/*                                                                   */
/* Description: Function to Get the EPG service information for the  */
/*              particular LOCATOR received as parameter             */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ LOCATOR *serv_loc								 */
/*          _out_  EPG_SERVICE_INFO *serv_info						 */
/*********************************************************************/

STATUS
	ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc, _out_  EPG_SERVICE_INFO *serv_info);


/*********************************************************************/
/* Function: ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator	 */
/*                                                                   */
/* Description: Function to Get the DVB service information for the  */
/*              particular LOCATOR received as parameter             */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ LOCATOR *serv_loc								 */
/*          _out_  DVB_SERVICE_INFO *dvb_service_info				 */
/*********************************************************************/
STATUS ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc,
                                                             _out_  DVB_SERVICE_INFO *dvb_service_info);

/*********************************************************************/
/* Function : SERVICEQUERY_IsHybridSecondaryService					 */
/*                                                                   */
/* Description : Method checks whether passed locator belongs to	 */
/*				 secondary service of a hybrid service. If YES then	 */
/*				 it reurns TRUE and also the service index of its	 */
/*				 corsponding primary service.						 */
/* NOTE:- Function works when FEATURE_HYBRID_SERVICE_LIST is defined.*/
/*                                                                   */
/* Parameters : _in_ LOCATOR *locator								 */
/*              _out_ USHORT *primary_srv_index						 */
/*                                                                   */
/* Returns : TRUE if success, else FALSE.							 */
/*********************************************************************/
BOOLEAN SERVICEQUERY_IsHybridSecondaryService(_in_ LOCATOR *locator,
    _out_ USHORT *primary_srv_index);

/*********************************************************************/
/* Function : SERVICEQUERY_GetPrimaryServiceLocatorAtIndex			 */
/*                                                                   */
/* Description : Method gets the service locator from BAT/NIT table  */
/*				 at given index.								     */
/*                                                                   */
/*  Parameters : _in_out_ LOCATOR *locator							 */
/*              _in_ USHORT *primary_srv_index						 */
/*                                                                   */
/* Returns : TRUE if success, else FALSE.							 */
/*********************************************************************/
STATUS SERVICEQUERY_GetPrimaryServiceLocatorAtIndex(
    _in_out_ LOCATOR *locator, _in_ USHORT primary_srv_index);

/*********************************************************************/
/* Function :SERVICEQUERY_GetEPGServiceFilterFromDVBServiceListFilter*/
/*                                                                   */
/* Description: Function to Get EPGServiceFilter from                */
/*              DVBServiceListFilter                                 */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ DVB_SERVICE_FILTER * dvb_serv_filter            */
/*          _out_ EPG_SERVICE_LIST_FILTER * epg_serv_filter          */
/*********************************************************************/
STATUS SERVICEQUERY_GetEPGServiceFilterFromDVBServiceListFilter(
    _in_ DVB_SERVICE_FILTER* dvb_serv_filter,
    _out_ EPG_SERVICE_LIST_FILTER *epg_serv_filter);

STATUS SERVICEQUERY_GetEPGServiceInfo(_in_ FIND_TYPE type,
        _in_ LOCATOR *serv_loc, _in_ SERVICE_CHANNEL_NUM *channel_num,
        _in_ BOOLEAN find_nearest_serv, _out_  EPG_SERVICE_INFO *serv_info);

STATUS SERVICEQUERY_GetAlternateServiceLocator(_in_ SERVICE_QUERY_FILTER_TYPE filter_type, _in_out_ LOCATOR *src_locator);

#endif /* _SERVICEQUERY_H_ */

