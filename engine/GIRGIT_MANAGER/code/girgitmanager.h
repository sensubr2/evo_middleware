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
*  File Name           :  girgitmanager.h                                         *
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

#ifndef _GIRGIT_MANAGER_H_
#define _GIRGIT_MANAGER_H_

#include "gimapi.h"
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
    _E_GIRGIT_MANAGER_STATE
    {
        GIRGIT_MANAGER_STATE_INVALID = -1,
        GIRGIT_MANAGER_STATE_INIT,
        GIRGIT_MANAGER_STATE_READY,
        GIRGIT_MANAGER_STATE_BUSY,
        GIRGIT_MANAGER_STATE_IDLE
    }E_GIRGIT_MANAGER_STATE;

typedef enum
    _E_GIRGIT_TDT_STATUS
    {
        TDT_NOT_RECEIVED,
        TDT_PENDING,
        TDT_PROCESSED_OK,
        TDT_PROCESSED_ERROR
    }E_GIRGIT_TDT_STATUS;

typedef enum
    _E_GIRGIT_RP_STATUS
    {
        GIRGIT_RP_NOT_AVAILABE,
        GIRGIT_RP_BUSY,
        GIRGIT_RP_READY,
        GIRGIT_RP_NO_LANGUAGE_LOADED
    }E_GIRGIT_RP_STATUS;

/************************************************************************/
/*                              Structures / Unions                     */
/************************************************************************/


typedef struct
    _GIRGIT_MANAGER_STATE
    {
        E_GIRGIT_MANAGER_STATE  gim_state;
        GiM_CFG_INFO            cfg_info;
        ULONG                   resource_pool_handle;
        E_GIRGIT_TDT_STATUS     tdt_status;
        E_GIRGIT_RP_STATUS      resource_pool_status;
        RESOURCE_SCHEMA_FILTER resource_filter;
		GiM_EPG_UDPATE_INFO    gim_epg_update_info;
    }GIRGIT_MANAGER_STATE;

/************************************************************************/
/*                              Function Prototypes                     */
/************************************************************************/

void GIRGITMANAGER_UnInit(void);

GiM_STATUS GIRGITMANAGER_NotifyUpdate(_in_ ULONG loader_handle);

void GIRGITMANAGER_NotifySkinLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status);

void GIRGITMANAGER_NotifyThemeCatalogLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfThemes);

void GIRGITMANAGER_NotifyHouseKeepingLoaderStatus(_in_ ULONG loader_handle,_in_ int status);

ULONG GIRGITMANAGER_GetResourcePool(void);

void GIRGITMANAGER_SetCurrentResolution(_in_ E_GiM_RESOLUTION resolution);

ULONG GIRGITMANAGER_GetCurrentResolution(void);

GiM_STATUS GIRGITMANAGER_SetLanguage(_in_ GiM_ISO639 language);

GiM_STATUS GIRGITMANAGER_GetLanguage(_out_ GiM_ISO639 *language);

E_GIRGIT_TDT_STATUS GIRGITMANAGER_GetTDTStatus(void);

void GIRGITMANAGER_SetTDTStatus(E_GIRGIT_TDT_STATUS status);

GiM_STATUS GIRGITMANAGER_SetConfigInfo(GiM_CFG_INFO *cfg_info);

ULONG GIRGITMANAGER_GetSupportedResolutions(void);

GiM_STATUS GIRGITMANAGER_GetGID(ULONG *project_id, ULONG *project_version);

void GIRGITMANAGER_SetImageMirrorType(UBYTE image_mirror_type);

UBYTE GIRGITMANAGER_GetImageMirrorType(void);

void GIRGITMANAGER_NotifyLanguagePackCatalogLoaderStatus(_in_ ULONG loader_handle,_in_ int loaderAction, _in_ int status,_in_ int numOfLanguagePacks);

RESOURCE_SCHEMA_FILTER GIRGITMANAGER_GetResourceFilter(void);

void GIRGITMANAGER_SetResourceFilter(RESOURCE_SCHEMA_FILTER filter);
#endif

