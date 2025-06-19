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
*  Task/Module Name    :  UpdateManager                                       *
*  File Name           :  UpdateManager.h                                     *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. Clear Case for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _UPDATE_MANAGER_H_
#define _UPDATE_MANAGER_H_

/************************************************************************/
/*                              Constants                               */
/************************************************************************/

/************************************************************************/
/*                              Macros                                  */
/************************************************************************/
#define MAX_NUM_LOADERS 20

/************************************************************************/
/*                              Enumerations                            */
/************************************************************************/
typedef enum
    _E_UPDATE_ACTION
    {
        ACTION_INVALID = -1,
        ACTION_LOAD,
        ACTION_UNLOAD,
        ACTION_HANDLE_ACTIVITY
    }E_UPDATE_ACTION;

/************************************************************************/
/*                              Structures / Unions                     */
/************************************************************************/
typedef struct
    _UPDATE
    {
        E_UPDATE_ACTION action;
        union{
            ULONG                   update_handle;
            HOUSEKEEPING_ACTIVITY   houseKeepingActivity;
        }data;
    }UPDATE;

typedef struct
    _UPDATE_LIST
    {
        UPDATE* update_list;
        UBYTE size;
    }UPDATE_LIST;

typedef struct
    _UPDATE_STATE
    {
        UPDATE      current_update;
        ULONG       scheduled_loaders_list[MAX_NUM_LOADERS];
        UBYTE       current_schedule_index;
        BOOLEAN     failure_recovery_flag;
        BOOLEAN     reboot_flag;		
    }UPDATE_STATE;

/************************************************************************/
/*                              Function Prototypes                     */
/************************************************************************/
GiM_STATUS UPDATEMANAGER_Init(void);

GiM_STATUS UPDATEMANAGER_HandleGirgitEvent(ULONG event,void * payload);

GiM_STATUS UPDATEMANAGER_LoadUpdate(ULONG update_handle);

GiM_STATUS UPDATEMANAGER_UnLoadUpdate(ULONG update_handle);

GiM_STATUS UPDATEMANAGER_HandleHouseKeepingActivity(HOUSEKEEPING_ACTIVITY* housekeeping_activity);

BOOLEAN UPDATEMANAGER_IsTunerRequiredForActivity(HOUSEKEEPING_ACTIVITY* housekeeping_activity);

GiM_STATUS UPDATEMANAGER_ChangeUpdateMode(ULONG update_handle, UBYTE update_mode);

BOOLEAN UPDATEMANAGER_IsTunerRequiredForSkinCatalogFetch(_in_ ULONG skin_type);

GiM_STATUS UPDATEMANAGER_LoadSkinCatalog(_in_ ULONG loader_handle,_in_ ULONG skin_type);

GiM_STATUS UPDATEMANAGER_UnloadSkinCatalog(_in_ ULONG loader_handle,_in_ ULONG skin_type);

GiM_STATUS UPDATEMANAGER_GetThemeCatalog(GIRGIT_THEME_CATALOG *theme_catalog);

BOOLEAN UPDATEMANAGER_IsAbortLoadAllowed(ULONG update_handle);

GiM_STATUS UPDATEMANAGER_ScheduleResolutionChange(ULONG new_resolution);

GiM_STATUS UPDATEMANAGER_ScheduleLanguageChange(GiM_ISO639 new_language, UBYTE new_image_mirror_type);

GiM_STATUS UPDATEMANAGER_LoadPersistedUpdates(_in_ void *pSkinList);

GiM_STATUS UPDATEMANAGER_HandlePendingUpdates(void);

GiM_STATUS UPDATEMANAGER_GetSkinDiagnostics(_out_ GiM_SKIN_DIAGNOSTICS *skin_diags);

void UPDATEMANAGER_UnInit(void);

GiM_STATUS UPDATEMANAGER_GetLanguagePackCatalog(_out_ GIRGIT_LANGUAGEPACK_CATALOG *languagepack_catalog);

GiM_STATUS UPDATEMANAGER_HandleSkinUpdates(void);

GiM_STATUS UPDATEMANAGER_GetEpgUpdateInfo(GiM_EPG_UDPATE_INFO* gim_epg_update_info);

GiM_STATUS UPDATEMANAGER_PopulateEpgUpdateInfo(SKIN_CONFIG *skin_config, UBYTE* file_path,GiM_EPG_UDPATE_INFO* gim_epg_update_info);

void UPDATEMANAGER_HandleEPGUpdateAppLoadError(void);


#endif //_UPDATE_MANAGER_H_


