/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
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
*  File Name              : ums_dm_planner_plugin.h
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

#define UMS_DM_PLANNER_PLUGIN_INVALID_HANDLE                (NULL)  /* invalid value for any handle in planner plugin */
#define UMS_DM_PLANNER_PLUGIN_PCDB_CLIENT_NAME              "UMS_CDS"
#define UMS_DM_PLANNER_PLUGIN_MAX_PCDB_SEARCH_SESSIONS      (1)
#define UMS_DM_PLANNER_PLUGIN_MAX_PCDB_UPDATE_SESSIONS      (1)
#define UMS_DM_PLANNER_PLUGIN_MAX_PCDB_RETRIEVE_SESSIONS    (1)

#define UMS_DM_PLANNER_PLUGIN_MAX_CDS_ITEM_PROPERTY         (121)   /* Max num property supported */

#define UMS_DM_PLANNER_PLUGIN_CONTAINER_NAME                "PVR"
#define UMS_DM_PLANNER_PLUGIN_CONTAINER_CLASS               "object.container"
#define UMS_DM_PLANNER_PLUGIN_CONTAINER_CLASS_LEN           (20)
#define UMS_DM_PLANNER_PLUGIN_CONTAINER_CDS_ID_PREFIX       "XPRG"
#define UMS_DM_PLANNER_PLUGIN_CONTAINER_DEFAULT_ROOT        (0)

#define UMS_DM_PLANNER_PLUGIN_VIDEO_ITEM_CLASS              "object.item.videoItem"
#define UMS_DM_PLANNER_PLUGIN_REMINDER_ITEM_CLASS           "object.item.ndsReminder"

#define UMS_DM_PLANNER_PLUGIN_FEATURE_NAME                  "PVR"
#define UMS_DM_PLANNER_PLUGIN_FEATURE_VERSION               (1)

#define UMS_DM_PLANNER_PLUGIN_REQ_CONT_ID                   (1)
#define TRANSCODE_ITEM_RES_ID       (0xffff)

/* One for client search and one for monitor session with PCDB */
#define MAX_NUM_OF_SEARCH_FILTERS   (1 + 1)
#define MAX_NUM_OF_SORT_ORDERS      (1)
#define MAX_NUM_OF_LIST_HANDLES     (10)
#define MAX_NUM_OF_OBJECT_HANDLES   (10)
#define MAX_UPDATE_OBJECT_PROPS     (8u)

/* UPNP errors */
#define UPNP_ERROR_ACTION_FAILED     UMS_CDS_MAKE_UPNP_ERROR_CODE(501u)
#define UPNP_ERROR_OBJECT_RESTRICTED UMS_CDS_MAKE_UPNP_ERROR_CODE(711u)
#define UPNP_ERROR_NO_SUCH_RESOURCE  UMS_CDS_MAKE_UPNP_ERROR_CODE(714u)
#define UPNP_ERROR_ACCESS_DENIED     UMS_CDS_MAKE_UPNP_ERROR_CODE(715u)
#define UPNP_ERROR_PIN_VALIDATION_FAILED    UMS_CDS_MAKE_UPNP_ERROR_CODE(801u) /* CISCO, Vendor Defined */


/* UPNP values defined for vx:X_serviceType  as per doc
   STBD-TCN-1891_Home_Network_Communication_Flow */

#define UPNP_SERV_TYPE_DIGITAL_TV               (1u)
#define UPNP_SERV_TYPE_DIGITAL_RADIO            (2u)
#define UPNP_SERV_TYPE_TELETEXT                 (3u)
#define UPNP_SERV_TYPE_NVOD_REFERENCE           (4u)
#define UPNP_SERV_TYPE_NVOD_TIME_SHIFT          (5u)
#define UPNP_SERV_TYPE_MOSAIC                   (6u)
#define UPNP_SERV_TYPE_PAL_CODED                (7u)
#define UPNP_SERV_TYPE_SECAM_CODED              (8u)
#define UPNP_SERV_TYPE_D_D2_MAC_CODED           (9u)
#define UPNP_SERV_TYPE_FM_RADIO                 (10u)
#define UPNP_SERV_TYPE_NTSC_CODED               (11u)
#define UPNP_SERV_TYPE_DATA_BROADCAST           (12u)
#define UPNP_SERV_TYPE_RCS_MAP                  (13u)
#define UPNP_SERV_TYPE_RCS_FLS                  (14u)
#define UPNP_SERV_TYPE_DVB_MHP                  (15u)
#define UPNP_SERV_TYPE_HD_DIGITAL_TV            (16u)
#define UPNP_SERV_TYPE_HD_NVOD_TIME_SHIFTED     (17u)
#define UPNP_SERV_TYPE_HD_NVOD_REFERENCE        (18u)
#define UPNP_SERV_TYPE_HD_NVOD_CHILD            (19u)
#define UPNP_SERV_TYPE_PURE_INTERACTIVE         (20u)
#define UPNP_SERV_TYPE_GENERIC_INTERACTIVE      (21u)
#define UPNP_SERV_TYPE_EPG_DATA                 (22u)
#define UPNP_SERV_TYPE_MH_DATA                  (23u)
#define UPNP_SERV_TYPE_MH_CHILD                 (24u)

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

#ifndef MAX_ULONG_VALUE
#define MAX_ULONG_VALUE (0xFFFFFFFFUL)
#endif

typedef struct _tag_ums_dm_planner_plugin_cds_prop_table_entry
{
    PCDB_PROP    db_prob_id;       /* PCDB Property ID */
    UMS_DM_PROPERTY_TABLE_INDEX     global_table_prop_id; /* global table Property ID */
    UMS_CDS_ReadPropVal read_prop_cb; /* CQ 1270290 Read property callback */
}UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY;


typedef struct _tag_ums_dm_planner_plugin_cont_prop
{
    UMS_DM_PROPERTY_TABLE_INDEX     global_table_prop_id; /* global table Property ID */
    UMS_CDS_ReadPropVal             read_prop_cb;         /* Read property callback */
}UMS_DM_PLANNER_PLUGIN_CONT_PROP;

typedef struct _tag_ums_dm_planner_plugin_pcdb_client
{
    PCDB_CLIENT_HANDLE              handle; /* PCDB client handle */
    PCDB_CLIENT                     info;   /* PCDB client information */
}UMS_DM_PLANNER_PLUGIN_PCDB_CLIENT;


typedef struct _tag_ums_dm_planner_plugin_pcdb_search_info
{
    uint32_t actual_num_results;        /* To hold the actual no. of result items */
    PCDB_SEARCH_STATUS search_status;   /* Search status */
    PCDB_SESSION_HANDLE search_handle;  /* PCDB search session handle */
}UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO;

/* ULive01717899-[Companion device] X_NDS_GetUpdateData support for PVR Container */
typedef struct
{
    USHORT num_of_prop;
    PCDB_PROP *pcdb_props;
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

typedef enum
{
    UMS_DM_OBJECT_TYPE_UNDEFINED,
    UMS_DM_OBJECT_TYPE_BATCH_UPDATE,
    UMS_DM_OBJECT_TYPE_SEARCH_OR_BROWSE,
    UMS_DM_OBJECT_TYPE_LOCATED_OBJECT
}UMS_DM_OBJECT_TYPE;

typedef struct _tag_ums_dm_planner_plugin_object
{
    PCDB_SESSION_HANDLE session_handle; /* PCDB session handle */
    XPROGRAM_ID   program_id;          /* XTV program id  */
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
   PCDB_SORT_CRITERIA_LIST sort_order; /* PCDB sort criteria */
   bool in_use;
}UMS_DM_PLANNER_SORT_ORDER;

typedef struct
{
    PCDB_PARAMETER_BAG_PARAMETER *sch_param_bag; /* PCDB ssearch criteria */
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
    PCDB_SESSION_HANDLE PcdbSessionHandle; /* PCDB search session handle */
    ULONG start_index;                     /* Requested start index */
    ULONG total_num_items;                 /* total no. items in the list */
    /* GetUpdateList Changes */
    UMS_DM_LIST_TYPE list_type;
    union
    {
        UMS_DM_BATCH_UPDATE_LIST *batch_update_list;
    }list;
}UMS_DM_PLANNER_LIST_HANDLE;

typedef struct
{
    PCDB_SESSION_HANDLE update_session_handle; /* PCDB session handle for monitor session */
}UMS_DM_PLANNER_UPDATE_SESSION_DETAILS;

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
    UMS_DM_PLANNER_PLUGIN_PCDB_CLIENT pcdb_client;
    UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO search[UMS_DM_PLANNER_PLUGIN_MAX_PCDB_SEARCH_SESSIONS];
    UMS_DM_PLANNER_SORT_ORDER planner_cont_sort_order[MAX_NUM_OF_SORT_ORDERS];
    UMS_DM_PLANNER_SEARCH_FILTER planner_cont_search_filter[MAX_NUM_OF_SEARCH_FILTERS];
    UMS_DM_PLANNER_LIST_HANDLE planner_list_handles[MAX_NUM_OF_LIST_HANDLES];
    UMS_DM_PLANNER_PLUGIN_OBJECT planner_cont_object_handle[MAX_NUM_OF_OBJECT_HANDLES];
    struct UMS_CDS_Container cds_container;
    struct UMS_CDS_ContainerCbs cont_cbs;
    struct UMS_CDS_ItemCbs item_cbs;
    uint32_t pvr_container_id;
    uint32_t root_container_id;
    OS_EVENT *async_response;
    UMS_DM_PLANNER_UPDATE_SESSION_DETAILS update_session_info;
    UMS_DM_PLANNER_UPDATE_OBJECT_INFO update_obj_info;
}UMS_DM_PLANNER_PLUGIN_MASTER;

uint32_t UMS_DM_PLANNER_GetPVRItemType(void);

/* PCDB CALLBACKS */
XSTATUS UMS_DM_PLANNER_PLUGIN_PCDBNotifyUpdateCB (
                                        PCDB_SESSION_HANDLE session_handle,
                                        PCDB_NOTIFY_EVENT event,
                                        PCDB_CLIENT_USER_DATA user_data);


XSTATUS UMS_DM_PLANNER_PLUGIN_PCDBSearchStatusCB (
                                            PCDB_SESSION_HANDLE session_handle,
                                            PCDB_SEARCH_STATUS search_status,
                                            XULONG num_results,
                                            PCDB_CLIENT_USER_DATA user_data);

XSTATUS UMS_DM_PLANNER_PLUGIN_PCDBStopSearchCB (
                                        PCDB_SESSION_HANDLE session_handle,
                                        PCDB_SEARCH_STATUS search_status,
                                        PCDB_CLIENT_USER_DATA user_data);

XSTATUS UMS_DM_PLANNER_PLUGIN_PCDBBatchUpdateCB (
                                         PCDB_SESSION_HANDLE session_handle,
                                         PCDB_UPDATE_SEQ_NO update_seq_no);

XSTATUS UMS_DM_PLANNER_PLUGIN_PCDBDbStatus(PCDB_DB_STATUS db_status);

/* Used by Transform Plugin */
STATUS RetrieveUpdatedProgramIds(PCDB_SESSION_HANDLE session_handle,
                                 PCDB_EVENT_TYPE event_type, PCDB_UPDATE_SEQ_NO update_seq_no,
                                 PCDB_RESULT_SYSTEM_DLIST *d_list, XUSHORT *prog_count);

STATUS GetFreeSearchSessionHandle(UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO **handle);

void FreeSearchSessionHandle(UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO *handle);

STATUS FormPCDBSortCriteria(PCDB_SORT_CRITERIA_LIST *pcdb_sort_criteria,
                            const struct UMS_CDS_SortCriteria *sort_criteria);

STATUS FormPCDBSearchCriteria(PCDB_PARAMETER_BAG_PARAMETER *sch_param_bag,
                              struct UMS_SCP_Tree *tree,
                              UBYTE num_of_parambag);

ULONG GetPCDBPropMaxSize(PCDB_PROP pcdb_prop);
ULONG GetPVRModeStatus(void);
void SetPVRModeStatus(ULONG pvr_mode);
bool IsUMSPropertyFound(struct UMS_SCP_Tree *tree, uint32_t ums_client_property_index);

#endif /* !_UMS_DM_PLANNER_PLUGIN_INCLUDED */

