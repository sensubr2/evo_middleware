/*****************************************************************************
*  Copyright (c) 2015  : CISCO VIDEO TECHNOLOGIES Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Companion Device
*  Task/Module Name       : UMS Data Manager
*  File Name              : ums_dm_planner_plugin_DP.h
*  Author                 :
*  Originated             :
*
*  Description            : This file is internal header file to planner plugin
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _UMS_DM_PLANNER_PLUGIN_INCLUDED
#define _UMS_DM_PLANNER_PLUGIN_INCLUDED

#include "dp_db_planner.h"
#include "db_client_api.h"
#include "dp_api.h"
#include "pvrqueryutil.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "pvr_prepared_query.h"

#include "ums_cds.h"
#include "ums_cds_callbacks.h"

#define MAX_STRING_LENGTH   512

#define DB_INVALID_CLIENT_HANDLE    ((ULONG)-1)
#define DB_MAX_SORT_CRITERIA        3
#define DB_INVALID_SESSION_HANDLE   (NULL)

#define UMS_DM_PLANNER_PLUGIN_DB_CLIENT_NAME              "UMS_CDS"

#define UMS_DM_PLANNER_PLUGIN_MAX_CDS_ITEM_PROPERTY         (88)  /* Max num property supported */

#define UMS_DM_PLANNER_PLUGIN_CONTAINER_NAME                "PVR"
#define UMS_DM_PLANNER_PLUGIN_CONTAINER_CLASS               "object.container"
#define UMS_DM_PLANNER_PLUGIN_CONTAINER_CLASS_LEN           (20)
#define UMS_DM_PLANNER_PLUGIN_CONTAINER_CDS_ID_PREFIX       "XPRG"
#define UMS_DM_PLANNER_PLUGIN_CONTAINER_DEFAULT_ROOT        (0)

#define UMS_DM_PLANNER_PLUGIN_FEATURE_NAME                  "PVR"
#define UMS_DM_PLANNER_PLUGIN_FEATURE_VERSION               (1)

#define UMS_DM_PLANNER_PLUGIN_REQ_CONT_ID                   (1)

#define UMS_DM_PLANNER_PLUGIN_VIDEO_ITEM_CLASS              "object.item.videoItem"
#define UMS_DM_PLANNER_PLUGIN_REMINDER_ITEM_CLASS           "object.item.ndsReminder"

#define UMS_DM_PLANNER_PLUGIN_VOD_CHANNEL_NAME              ("On Demand")

/* One for client search and one for monitor session with PCDB */
#define MAX_NUM_OF_SEARCH_FILTERS   (1 + 1)
#define MAX_NUM_OF_LIST_HANDLES     (10)
#define MAX_NUM_OF_OBJECT_HANDLES   (10)
#define MAX_NUM_OF_SORT_ORDERS      1
#define MAX_UPDATE_OBJECT_PROPS     (8u)

/* UPNP errors */
#define UPNP_ERROR_ACTION_FAILED     UMS_CDS_MAKE_UPNP_ERROR_CODE(501u)
#define UPNP_ERROR_OBJECT_RESTRICTED UMS_CDS_MAKE_UPNP_ERROR_CODE(711u)
#define UPNP_ERROR_NO_SUCH_RESOURCE  UMS_CDS_MAKE_UPNP_ERROR_CODE(714u)
#define UPNP_ERROR_ACCESS_DENIED     UMS_CDS_MAKE_UPNP_ERROR_CODE(715u)
#define UPNP_ERROR_PIN_VALIDATION_FAILED    UMS_CDS_MAKE_UPNP_ERROR_CODE(801u) /* CISCO, Vendor Defined */

#define DB_PARAM_TYPE_OPEN_PARANTHESIS  1
#define DB_PARAM_TYPE_CLOSE_PARANTHESIS 2

#define DEFAULT_PROPS    \
        "((ShwItm=1 AND Deletd=0) AND ("
#define DEFAULT_PROPS_END   \
        "))"
#define DERIVE_BASE_TYPE    \
        "(CASE WHEN (ManRec=1) THEN 1 WHEN (ManRec<>1 AND Downld<>1) THEN 2 WHEN (Downld=1) THEN 3 END)"
#define DERIVE_BOOKING_TYPE \
        "(CASE WHEN (StgRem=1) THEN 1 WHEN (Downld=1) THEN 4 WHEN (StgRec=1 OR ManRec=1 OR BType&4=4) THEN 2 END)"
#define DERIVE_BOOKING_SOURCE \
        "(CASE WHEN (BType&1=1) THEN 1 WHEN (BType&128=128) THEN 2 WHEN (BType&2048=2048) THEN 3 WHEN (BType&4=4) THEN 4 WHEN (BType&256=256) THEN 5 WHEN (BType&2=2)AND(ManRec=1) THEN 6 WHEN (BType&4096=4096) THEN 7 END)"
#define DERIVE_SCH_END_TIME    \
        "(ESTime+(Dur/1000))"
#define DERIVE_CONTENT_TYPE_MOVIE \
        "(Downld=1 AND Trailr=0 AND MrkVid=0 AND HlpVid=0)"
#define DERIVE_CLEAR_FLAGS \
        "(Downld=1 AND IsIPPV=0 AND IsOPPV=0)"

/*These are PDL event content types, Same as  PCDB_PDL_CONTENT_TYPE*/
typedef enum
    _UMS_DM_EVENT_CONTENT_TYPE
    {
        UMS_DM_EVENT_CONTENT_TYPE_NONE,     /* This is Undefined Value. 0  */
        UMS_DM_EVENT_CONTENT_TYPE_MOVIE,
        UMS_DM_EVENT_CONTENT_TYPE_HELP_VIDEO,
        UMS_DM_EVENT_CONTENT_TYPE_MARKETING_VIDEO,
        UMS_DM_EVENT_CONTENT_TYPE_TRAILERS
    }UMS_DM_EVENT_CONTENT_TYPE;

/* These are PDL Dowload booking status mapped to values of
   EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS property */
typedef enum _UMS_DM_PLANNER_DOWNLOAD_STATUS
{
    UMS_DM_PLANNER_DOWNLOAD_STATUS_ILLEGAL,     /* This is Undefined Value. 0  */
    UMS_DM_PLANNER_DOWNLOAD_STATUS_TO_DOWNLOAD,
    UMS_DM_PLANNER_DOWNLOAD_STATUS_STARTING_DOWNLOAD,
    UMS_DM_PLANNER_DOWNLOAD_STATUS_DOWNLOADING,
    UMS_DM_PLANNER_DOWNLOAD_STATUS_ENDING_DOWNLOAD,
    UMS_DM_PLANNER_DOWNLOAD_STATUS_ENDED,
    UMS_DM_PLANNER_DOWNLOAD_STATUS_SUSPENDED,
    UMS_DM_PLANNER_DOWNLOAD_STATUS_FAILED,      /* This state is specific to UMS */
    UMS_DM_PLANNER_DOWNLOAD_STATUS_LAST
}UMS_DM_PLANNER_DOWNLOAD_STATUS;

/* This structure will hold the CDS container porpertires that required dynamic update*/
typedef struct ums_dm_cds_container_update
{
    ULONG pvr_mode;
}UMS_DM_CDS_CONTAINER_UPDATE;


typedef struct ums_dm_cds_error_info
{
    uint32_t error_code;
    const char *upnp_error_text;
}UMS_DM_CDS_ERROR_INFO;

typedef struct _tag_ums_dm_planner_plugin_cont_prop
{
    UMS_DM_PROPERTY_TABLE_INDEX     global_table_prop_id; /* global table Property ID */
    UMS_CDS_ReadPropVal             read_prop_cb;         /* Read property callback */
}UMS_DM_PLANNER_PLUGIN_CONT_PROP;

typedef struct _tag_ums_dm_planner_plugin_cds_prop_table_entry
{
    EMD_PLANNER_PROP                db_prob_id;             /* DB Property ID */
    UMS_DM_PROPERTY_TABLE_INDEX     global_table_prop_id;   /* global table Property ID */
    UMS_CDS_ReadPropVal             read_prop_cb;           /* CQ 1270290 Read property callback */
}UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY;

typedef struct _tag_ums_dm_planner_plugin_db_client
{
    DBC_CLIENT_HANDLE handle;
    DBC_CLIENT_INFO info;
}UMS_DM_PLANNER_PLUGIN_DB_CLIENT;

/*! @brief Parameter bag for setting the search request */
typedef struct DB_PARAMETER_BAG_PARAMETER_
{
    DBP_CONTENT_PROPERTY    prop;            /*!< @brief The Parameter Type to set. */
    SQL_EQUALITY_OPERATOR   eqOperator;  /*!< @brief Operation within the param bag. */
    SQL_LOGIC_OPERATOR      lOperator;   /*!< @brief Operation between param bags. */
    SQL_PRECEDENCE_OPERATOR prcOperator;    /*!< @brief precedence (,),. */
    UMS_DM_PROPERTY_TABLE_INDEX global_table_prop_id; /* global table Property ID */
}DB_PARAMETER_BAG_PARAMETER;

typedef struct
{
   DBP_SORT_CRITERIA_LIST sort_order;
   bool in_use;
}UMS_DM_PLANNER_SORT_ORDER;

typedef struct
{
    DB_PARAMETER_BAG_PARAMETER *sch_param_bag; /* PCDB ssearch criteria */
    uint32_t num_of_params;                      /* Num of param bags */
}UMS_DM_PLANNER_SEARCH_FILTER;

/* ULive01717899-[Companion device] X_NDS_GetUpdateData support for PVR Container */
typedef enum
{
    UMS_DM_LIST_TYPE_UNDEFINED,
    UMS_DM_LIST_TYPE_UPDATED,
    UMS_DM_LIST_TYPE_DELETED,
    UMS_DM_LIST_TYPE_ADDED,
    UMS_DM_LIST_TYPE_SEARCH_OR_BROWSE
}UMS_DM_LIST_TYPE;

typedef struct
{
    ULONG no_of_result_props;
    DBP_CONTENT_RES_PROP_VALUE *content_res_props;  /* result elements */

}DB_PLANNER_RESULT_LIST;

/* ULive01717899-[Companion device] X_NDS_GetUpdateData support for PVR Container */
typedef struct
{
    USHORT num_of_prop;
    EMD_PLANNER_PROP *db_props;
    /* ums_dm_props is added to store the ums_dm_props, in some cases one
     * pcdb property has multiple ums_dm_properties. So we need two different buffers.
     */
    UMS_DM_PROPERTY_TABLE_INDEX *ums_dm_props;
}UMS_DM_BATCH_UPDATE_OBJECT_LIST;

typedef struct
{
    ULONG prog_id;
    UMS_DM_BATCH_UPDATE_OBJECT_LIST object_data_list;
}UMS_DM_BATCH_UPDATE_LIST;

typedef struct
{
    void *SessionHandle;                   /* Result session handle */
    ULONG start_index;                     /* Requested start index */
    ULONG total_num_items;                 /* total no. items in the list */
    UMS_DM_LIST_TYPE list_type;
    union
    {
        DB_PLANNER_RESULT_LIST   search_list;
        UMS_DM_BATCH_UPDATE_LIST *batch_update_list;
    }list;
}UMS_DM_PLANNER_LIST_HANDLE;

typedef enum
{
    UMS_DM_OBJECT_TYPE_UNDEFINED,
    UMS_DM_OBJECT_TYPE_BATCH_UPDATE,
    UMS_DM_OBJECT_TYPE_SEARCH_OR_BROWSE,
    UMS_DM_OBJECT_TYPE_LOCATED_OBJECT
}UMS_DM_OBJECT_TYPE;

typedef struct _tag_ums_dm_planner_plugin_object
{
    void* SessionHandle[2];               /* Result session handle */
    XPROGRAM_ID   program_id;          /* TODO convert to EMD type XTV program id  */
    UMS_DM_OBJECT_TYPE ums_dm_object_type;
    union
    {
        UMS_DM_BATCH_UPDATE_OBJECT_LIST object_data_list;
    }object_list;
    ULONG       uris_required;          /* uris need to be generated (Mask of the UMS_DM_PVR_URI_TYPE)*/
    USHORT num_trans_ids;               /* Number of Transcode ID's present for the recorded item */
}UMS_DM_PLANNER_PLUGIN_OBJECT;

typedef struct
{
    UMS_DM_PROPERTY_TABLE_INDEX prop_id; /* Update object property id */
    uint8_t *prop_val;                   /* Property value */
    uint16_t prop_val_len;               /* Property length */
    uint8_t instance;                    /* Property instance when multivalued properties are present*/
}UMS_DM_PLANNER_UPDATE_OBJECT_PROP;

typedef struct
{
    bool is_update_in_progress;  /* Is update object is in progress */
    OS_EVENT *update_obj_sem;    /* semaphore to handle response from APP for Update Object */
    /* secured object update members */
    char *sec_key_buffer;
    ULONG sec_key_len;
    bool is_secured_update_valid;
    /* secured object update members */
    ULONG error_code;
    UMS_DM_PLANNER_UPDATE_OBJECT_PROP update_obj_props[MAX_UPDATE_OBJECT_PROPS]; /* List of properties to be updated */
}UMS_DM_PLANNER_UPDATE_OBJECT_INFO;

typedef struct _tag_ums_dm_planner_plugin_master
{
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  property[UMS_DM_PLANNER_PLUGIN_MAX_CDS_ITEM_PROPERTY];
    UMS_DM_PLANNER_PLUGIN_DB_CLIENT db_client;
    UMS_DM_PLANNER_SORT_ORDER planner_cont_sort_order[MAX_NUM_OF_SORT_ORDERS];
    UMS_DM_PLANNER_SEARCH_FILTER planner_cont_search_filter[MAX_NUM_OF_SEARCH_FILTERS];
    UMS_DM_PLANNER_LIST_HANDLE planner_list_handles[MAX_NUM_OF_LIST_HANDLES];
    UMS_DM_PLANNER_PLUGIN_OBJECT planner_cont_object_handle[MAX_NUM_OF_OBJECT_HANDLES];
    struct UMS_CDS_Container cds_container;
    struct UMS_CDS_ContainerCbs cont_cbs;
    struct UMS_CDS_ItemCbs item_cbs;
    uint32_t pvr_container_id;
    uint32_t root_container_id;
    UMS_DM_PLANNER_UPDATE_OBJECT_INFO update_obj_info;
}UMS_DM_PLANNER_PLUGIN_MASTER;

STATUS FormDBSortCriteria(DBP_SORT_CRITERIA_LIST *db_sort_criteria,
                            const struct UMS_CDS_SortCriteria *sort_criteria);

STATUS FormDBSearchCriteria(DB_PARAMETER_BAG_PARAMETER *sch_param_bag,
                                     struct UMS_SCP_Tree *tree,
                                     UBYTE num_of_parambag);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadBookingInfoCB(void *client_prop_id,
                                                 uint32_t instance,
                                                 UMS_CDS_OBJECT_HANDLE object,
                                                 void *priv,
                                                 uint8_t *prop_value_buffer,
                                                 uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadProgramIDCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPDLContentTypeCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadDownloadBookingStatus(void *client_prop_id,
                                                 uint32_t instance,
                                                 UMS_CDS_OBJECT_HANDLE object,
                                                 void *priv,
                                                 uint8_t *prop_value_buffer,
                                                 uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadSrsTtlCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadSignupLongCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

void UMS_DM_PLANNER_PLUGIN_DBNotifyUpdateCB(
                                           DBC_CLIENT_HANDLE   client_handle,
                                           uint32_t            event,
                                           void *              payload);
STATUS ListHandleAllocateMemory(UMS_DM_PLANNER_LIST_HANDLE *list_handle,DBP_CONTENT_REQ_PROP content_req_prop);
STATUS ListHandleFreeMemory(UMS_DM_PLANNER_LIST_HANDLE *list_handle);
STATUS CreateFilterString(const struct UMS_CDS_GetListParams *get_list_params, UBYTE *sql_query);

SYSTEM_STATUS ReadItemProperty(UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle,DBP_CONTENT_ELEMENT *res_data);
SYSTEM_STATUS ReadSgnupProperty(UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle,DBP_CONTENT_ELEMENT *res_data);
SYSTEM_STATUS RetrvSgnupPropsQuery(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle);
SYSTEM_STATUS RetrvItemPropsQuery(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle);
SYSTEM_STATUS PrepItemPropsQuery(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle);
ULONG GetPVRModeStatus(void);
void SetPVRModeStatus(ULONG pvr_mode);

#endif /* !_UMS_DM_PLANNER_PLUGIN_INCLUDED */

