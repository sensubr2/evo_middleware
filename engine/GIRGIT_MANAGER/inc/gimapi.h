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
*  Task/Module Name    :                                          *
*  File Name           :  gimapi.h                                         *
*  Author              :  Pranay J                                            *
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

#ifndef _GIM_API_H_
#define _GIM_API_H_

/************************************************************************/
/*                              Constants                               */
/************************************************************************/

/************************************************************************/
/*                              Macros                                  */
/************************************************************************/

/************************************************************************/
/*                              Enumerations                            */
/************************************************************************/
typedef enum
    _E_GIRGIT_HOUSEKEEPING_ACTIVITY
    {
        GIRGIT_HOUSEKEEPING_ACTIVITY_INVALID = -1,
        GIRGIT_HOUSEKEEPING_ACTIVITY_RESOLUTION_CHANGE,
        GIRGIT_HOUSEKEEPING_ACTIVITY_LANGUAGE_CHANGE,
        GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_PENDING_UPDATES,
        GIRGIT_HOUSEKEEPING_ACTIVITY_LOAD_PERSISTED_UPDATES,
        GIRGIT_HOUSEKEEPING_ACTIVITY_HANDLE_EXPIRED_UPDATES
    }E_GIRGIT_HOUSEKEEPING_ACTIVITY;

typedef enum
    _E_GiM_STATUS
    {
        GiM_STATUS_FAILURE = -1,
        GiM_STATUS_SUCCESS,
        GiM_STATUS_PENDING,
        GiM_STATUS_PARTIAL
    }E_GiM_STATUS;

typedef enum
    _E_GiM_SKIN_DIAGS_STATUS
    {
        SKIN_STATUS_INVALID = 0,
        SKIN_STATUS_APPLIED,
        SKIN_STATUS_PENDING
    }E_GiM_SKIN_DIAGS_STATUS;

/************************************************************************/
/*                              Structures / Unions                     */
/************************************************************************/

typedef struct
    _HOUSEKEEPING_ACTIVITY
    {
        ULONG activity_handle;
        E_GIRGIT_HOUSEKEEPING_ACTIVITY activity;
        union{
            ULONG resolution;
            GiM_LANGUAGE_INFO language_info;
        }value;
    }HOUSEKEEPING_ACTIVITY;

typedef struct
    _GiM_SKIN_DIAGNOSTICS
    {
        E_GiM_SKIN_DIAGS_STATUS skin_status;
        ULONG skin_type;
        ULONG cfg_ver;
        ULONG girgit_action;
        ULONG update_mode;
        ULONG start_time;
        ULONG end_time;
        ULONG applied_time;
        ULONG resolutions_modified;
        ULONG resolutions_acquired;
        ULONG resolutions_persisted;
    }GiM_SKIN_DIAGNOSTICS;

typedef struct
    _GiM_DIAGNOSTICS
    {
        GiM_CFG_INFO gim_cfg_info;
        GiM_SKIN_DIAGNOSTICS skin_diags[SKIN_MAX_CATEGORIES + GiM_EMM_MAX_CATEGORIES];
    }GiM_DIAGNOSTICS;

typedef struct
    _GIRGIT_THEME
    {
        UBYTE           theme_name[GiM_MAX_SKIN_NAME_LENGTH];
        UBYTE           preview_filename[GiM_MAX_FILE_NAME_LENGTH];
        ULONG           loader_handle;
        BOOLEAN         is_active;
        BOOLEAN         is_tuner_required;
        BOOLEAN         is_base;
    }GIRGIT_THEME;

typedef struct
    _GIRGIT_THEME_CATALOG
    {
        UBYTE           num_themes;
        GIRGIT_THEME    *girgit_themes;
    }GIRGIT_THEME_CATALOG;

typedef struct
    _GIRGIT_SKIN_LOADER
    {
        UBYTE girgit_action;
        UBYTE update_mode;
    }GIRGIT_SKIN_LOADER;

typedef struct
    _GIRGIT_LOADER
    {
        ULONG loader_type;
        ULONG loader_handle;
        ULONG loader_state;
        BOOLEAN is_tuner_required;
        union {
            GIRGIT_SKIN_LOADER skin_loader;
        }loader;
    }GIRGIT_LOADER;

typedef struct
    _GIRGIT_LANGUAGEPACK
    {
        UBYTE           languagepack_name[GiM_MAX_SKIN_NAME_LENGTH];
        GiM_ISO639  lang_code;
        UBYTE           image_mirror_type;
        ULONG           loader_handle;
        BOOLEAN         is_active;
        BOOLEAN         is_tuner_required;
    }GIRGIT_LANGUAGEPACK;

typedef struct
    _GIRGIT_LANGUAGEPACK_CATALOG
    {
        UBYTE           num_languagepacks;
        GIRGIT_LANGUAGEPACK    *girgit_languagepacks;
    }GIRGIT_LANGUAGEPACK_CATALOG;
/************************************************************************/
/*                              Function Prototypes                     */
/************************************************************************/

GiM_STATUS GIRGITMANAGER_Init(void);

void GiMAPIGirgitManagerRegisterGirgitResourcePoolStatusHandler(_in_ void (*handler)(_in_ int resourcePoolStatus));

void GiMAPIGirgitManagerRegisterGirgitUpdateHandler(_in_ void (*handler)(_in_ ULONG updateID));

void GiMAPIGirgitManagerRegisterSkinLoaderStatusHandler(_in_ void (*handler)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status));

void GiMAPIGirgitManagerRegisterThemeCatalogLoaderStatusHandler(_in_ void (*handler)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfThemes));

void GiMAPIGirgitManagerRegisterHouseKeepingLoaderStatusHandler(_in_ void (*handler)(_in_ ULONG loader_handle, _in_ int status));

GiM_STATUS GiMAPIGirgitManagerGetResourcePool(ULONG* resource_pool_handle);

GiM_STATUS GiMAPIGirgitManagerLoadUpdate(ULONG update_handle);

GiM_STATUS GiMAPIGirgitManagerUnLoadUpdate(ULONG update_handle);

GiM_STATUS GiMAPIGirgitManagerHandleHouseKeepingActivity(HOUSEKEEPING_ACTIVITY* housekeeping_activity);

BOOLEAN GiMAPIGirgitManagerIsTunerRequiredForActivity(HOUSEKEEPING_ACTIVITY* housekeeping_activity);

GiM_STATUS GiMAPIGirgitManagerChangeUpdateMode(ULONG update_handle, UBYTE update_mode);

BOOLEAN GiMAPIGirgitManagerIsTunerRequiredForThemeCatalogFetch(void);

GiM_STATUS GiMAPIGirgitManagerLoadThemeCatalog(_in_ ULONG loader_handle);

GiM_STATUS GiMAPIGirgitManagerUnloadThemeCatalog(_in_ ULONG loader_handle);

GiM_STATUS GiMAPIGirgitManagerGetThemeCatalog(_out_ GIRGIT_THEME_CATALOG *theme_catalog);

GiM_STATUS GiMAPIGirgitManagerCreateLoader(ULONG loader_type, ULONG project_type, UBYTE *path, GIRGIT_LOADER *gim_loader);

GiM_STATUS GiMAPIGirgitManagerGetLoader(ULONG loader_handle, GIRGIT_LOADER *gim_loader);

GiM_STATUS GiMAPIGirgitManagerRemoveLoader(ULONG loader_handle);

GiM_STATUS GiMAPIGirgitManagerGetDiagnostics(_out_ GiM_DIAGNOSTICS *gim_diagnostics);

void GiMAPIGirgitManagerRegisterLanguagePackCatalogLoaderStatusHandler(_in_ void (*handler)(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagepacks));

BOOLEAN GiMAPIGirgitManagerIsTunerRequiredForLanguagePackCatalogFetch(void);

GiM_STATUS GiMAPIGirgitManagerLoadLanguagePackCatalog(_in_ ULONG loader_handle);

GiM_STATUS GiMAPIGirgitManagerUnloadLanguagePackCatalog(_in_ ULONG loader_handle);

GiM_STATUS GiMAPIGirgitManagerGetLanguagePackCatalog(_out_ GIRGIT_LANGUAGEPACK_CATALOG *languagepack_catalog);

GiM_STATUS GiMAPIGirgitManagerGetEpgUpdateAppUrl(UBYTE* app_url);

GiM_STATUS GiMAPIGirgitManagerGetEpgUpdateAppInfo(UBYTE* app_url,GiM_EPG_UDPATE_INFO *gim_epg_update_info);

void GiMAPIGirgitManagerHandleEPGUpdateAppLoadError(void);

#endif

