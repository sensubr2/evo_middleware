/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  persistencecontroller                               *
*  File Name           :  persistencecontroller.h                             *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _PERSISTENCE_CONTROLLER_H_
#define _PERSISTENCE_CONTROLLER_H_

#define GiM_MAX_SKIN                            (10)
#define GiM_MAX_THEME_CATALOG_ENTRY             (1)

#ifdef FEATURE_GIRGIT_PERSISTENCE
/* Max number of skins, Save Persistence + Resident */
#define GiM_MAX_TOTAL_SKINS (2 * GiM_MAX_SKIN)

#define CATALOG_SYNTAX_VERSION 0x00

#else
/* Max number of skins, Only Resident */
#define GiM_MAX_TOTAL_SKINS (GiM_MAX_SKIN)

#endif

typedef enum _E_PRIMARY_STATE
{
    PRIMARY_STATE_INVALID,
    PRIMARY_STATE_INIT,
    PRIMARY_STATE_PERSIST,
    PRIMARY_STATE_DELETE,
    PRIMARY_STATE_GET_UPDATE_LIST,
    PRIMARY_STATE_HANDLE_TDT,
    PRIMARY_STATE_IDLE
}E_PRIMARY_STATE;

typedef enum _E_SECONDARY_STATE
{
    SECONDARY_STATE_ERROR,

    INIT_STATE_OPEN_RESIDENT_THEME_CATALOG_FILE,
    INIT_STATE_OPEN_PERSISTED_MASTER_THEME_CATALOG_FILE,
    INIT_STATE_OPEN_PERSISTED_SKIN_CATALOG_FILE,
    INIT_STATE_OPEN_PERSISTED_LANGUAGE_PACK_CONTROL_FILE,
    INIT_STATE_DELETE_INVALID_ENTRIES,
    INIT_STATE_LAST,

    PERSIST_SKIN_CREATE_CATALOG_FILE,
    PERSIST_SKIN_OPEN_CATALOG_FILE,
    PERSIST_SKIN_PERSIST_CONTROL_FILE,
    PERSIST_SKIN_PERSIST_CONFIG_FILE,
    PERSIST_SKIN_PERSIST_RESOURCE_FILES,
    PERSIST_SKIN_UPDATE_CATALOG_FILE,
    PERSIST_SKIN_LAST,

    PERSIST_THEME_CATALOG_CREATE_MASTER_THEME_CATALOG_FILE,
    PERSIST_THEME_CATALOG_OPEN_MASTER_THEME_CATALOG_FILE,
    PERSIST_THEME_CATALOG_PERSIST_THEME_CATALOG_FILE,
    PERSIST_THEME_CATALOG_UPDATE_MASTER_THEME_CATALOG_FILE,
    PERSIST_THEME_CATALOG_LAST,
    PERSIST_LAST,

    DELETE_SKIN_OPEN_CATALOG_FILE,
    DELETE_SKIN_OPEN_CONTROL_FILE,
    DELETE_SKIN_OPEN_CONFIG_FILE,
    DELETE_SKIN_LIST_RESOURCE_FILES,
    DELETE_SKIN_DELETE_RESOURCE_FILES,
    DELETE_SKIN_DELETE_CONFIG_FILE,
    DELETE_SKIN_UPDATE_CATALOG_FILE,
    DELETE_SKIN_DELETE_CONTROL_FILE,
    DELETE_SKIN_CATALOG_LAST,

    DELETE_THEME_CATALOG_DELETE_CATALOG_FILE,
    DELETE_THEME_CATALOG_OPEN_MASTER_THEME_CATALOG_FILE,
    DELETE_THEME_CATALOG_LAST,
    DELETE_LAST,

    GET_UPDATE_LIST_LAST,

    HANDLE_TDT_OPEN_SKIN_CATALOG_FILE,
    HANDLE_TDT_OPEN_THEME_CATALOG_FILE,
    HANDLE_TDT_LAST,
    
    SECONDARY_STATE_DONE
}E_SECONDARY_STATE;

typedef enum _CATALOG_ENTRY_STATUS
{
    EMPTY = 0,
    VALID_ACTIVE,    /* Currently loaded */
    VALID_INACTIVE,  /* currently not loaded, but valid */
    INVALID,         /* Marked for deletion */
    DELETE_FAILED    /* Delete failed try again */
}CATALOG_ENTRY_STATUS;

typedef enum    _PERSISTENCE_NOTIFICATION
{
    PERSISTENCE_NOTIFY_INIT_DONE,
    PERSISTENCE_NOTIFY_PERSIST_DONE,
    PERSISTENCE_NOTIFY_DELETE_DONE,
    PERSISTENCE_NOTIFY_LIST_DONE,
    PERSISTENCE_NOTIFY_TDT_DONE,
    PERSISTENCE_NOTIFY_CLEAR_PERSISTENCE_DONE
}PERSISTENCE_NOTIFICATION;

typedef struct _SKIN_CATALOG_HEADER
{
    UBYTE   syntax_ver;       /* syntax version */
    UBYTE   no_of_entries;    /* Number of stored entries used for FLASH */
    ULONG   GID_id;           /* GID Project ID */
    ULONG   GID_version;      /*GID Version */
}SKIN_CATALOG_HEADER;

typedef struct _SKIN_CATALOG_ENTRY
{
    CATALOG_ENTRY_STATUS skin_status;    /* Valid / Invalid */
    E_GiM_SKIN_CATEGORY  skin_type;      /* Skin type Base / DU / Theme */
    ULONG                skin_id;        /* If skin_type DU : target theme id, If skin_type Theme : theme id */
    ULONG                start_time;     /* Valid start date */
    ULONG                end_time;       /* Expiry date */
    ULONG                persisted_time; /* persisted date */
    E_GiM_RESOLUTION     persistedResolutions;      /* OR ed mask of resoultiuons persisted*/
    UBYTE                ctrl_uri[GiM_MAX_URI_SIZE]; /* URI to control file */
}SKIN_CATALOG_ENTRY;

typedef struct _SKIN_CATALOG
{
    SKIN_CATALOG_HEADER  header;
    SKIN_CATALOG_ENTRY   catalog_info[GiM_MAX_SKIN];
}SKIN_CATALOG;

typedef struct _MASTER_THEME_CATALOG_HEADER
{
    UBYTE   syntax_ver;       /* syntax version */
    UBYTE   no_of_entries;    /* Number of THeme catalog entries */
}MASTER_THEME_CATALOG_HEADER;

typedef struct _MASTER_THEME_CATALOG_ENTRY
{
    ULONG                 themecatalog_id;
    CATALOG_ENTRY_STATUS  themecatalog_status;    /* Valid / Invalid */
    E_DATA_SOURCE         src_location;
    ULONG                 start_time;
    ULONG                 end_time;
    UBYTE                 themecatalog_uri[GiM_MAX_URI_SIZE];
}MASTER_THEME_CATALOG_ENTRY;

typedef struct _THEME_INDEX_CATALOG
{
    MASTER_THEME_CATALOG_HEADER  header;
    MASTER_THEME_CATALOG_ENTRY   catalog_info[GiM_MAX_THEME_CATALOG_ENTRY];
}MASTER_THEME_CATALOG;

typedef struct _PERSISTENCECONTROLLER_STATE
{
    E_PRIMARY_STATE          primary_state;
    E_SECONDARY_STATE        secondary_state;
    SKIN_CATALOG             skin_catalog[DATA_SOURCE_LAST];            /* This is the data got from catalog file stored in readonly FLASH */
    MASTER_THEME_CATALOG     master_theme_catalog[DATA_SOURCE_LAST];    /* Catalog of the themes available on carousel */
    GiM_LOADER*              current_loader;
    ULONG                    current_catalog_index;
    ULONG                    current_thcatalog_index;
}PERSISTENCECONTROLLER_STATE;

typedef struct _PERSISTENCE_SKIN_LIST
{
    UBYTE no_of_control;
    GIRGIT_CONTROL *control_list;
}PERSISTENCE_SKIN_LIST;

typedef struct _PERSISTENCE_INIT_PAYLOAD
{
    ULONG init_status;
    GiM_CFG_INFO cfg_info;
}PERSISTENCE_INIT_PAYLOAD;

typedef struct _PERSISTENCE_THEME_CATALOG_INFO
{
    E_DATA_SOURCE    src_location;
    GIRGIT_LOCATOR   locator;
}PERSISTENCE_THEME_CATALOG_INFO;

typedef struct _PERSISTENCE_THEMECATALOG_LIST
{
    UBYTE                           no_of_themecatalogs;
    PERSISTENCE_THEME_CATALOG_INFO  catalog_info[DATA_SOURCE_LAST * GiM_MAX_THEME_CATALOG_ENTRY];
}PERSISTENCE_THEMECATALOG_LIST;


/* Callback handler for persistence controller status updates*/
typedef GiM_STATUS (*persistencecontrollerStatusHandlerCbk)(_in_ PERSISTENCE_NOTIFICATION event,
                                                         _in_ ULONG payload);


GiM_STATUS PERSISTENCECONTROLLER_Init(_in_ persistencecontrollerStatusHandlerCbk status_handler);

void PERSISTENCECONTROLLER_UnInit(void);

/* Requests for the list of valid active skins */
GiM_STATUS PERSISTENCECONTROLLER_GetListOfUpdates(void);

GiM_STATUS PERSISTENCECONTROLLER_GetListOfThemeCatalogs(PERSISTENCE_THEMECATALOG_LIST *p_catalog_list);

GiM_STATUS PERSISTENCECONTROLLER_Persist(_in_ ULONG loader_id);

GiM_STATUS PERSISTENCECONTROLLER_Delete(_in_ ULONG loader_id);

/* Checks validity of skins when time notification arrives */
GiM_STATUS PERSISTENCECONTROLLER_HandleTimeNotification(void);

GiM_STATUS PERSISTENCECONTROLLER_CallBackHandler(_in_ E_GiM_NOTIFICATION reason,_in_ ULONG handle,_in_ ULONG payload);

GiM_STATUS PERSISTENCECONTROLLER_DeleteSkinBySkinCategory(E_GiM_SKIN_CATEGORY skin_type);

GiM_STATUS PERSISTENCECONTROLLER_ClearPersistedData(void);

GiM_STATUS PERSISTENCECONTROLLER_GetEpgUpdateInfo(GiM_EPG_UDPATE_INFO* gim_epg_update_info);

#endif //_PERSISTENCE_CONTROLLER_H_


