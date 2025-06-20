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
*  Task/Module Name    :  Loader                                              *
*  File Name           :  Loader.h                                            *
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

#ifndef _SKIN_LOADER_H_
#define _SKIN_LOADER_H_

/*****************************************************************************
*                               Constants                                    *
******************************************************************************/
/* None */

/*****************************************************************************
*                               Macros                                       *
******************************************************************************/
/* None */

/*****************************************************************************
*                                Enumerations                                *
******************************************************************************/
/* None */

/*****************************************************************************
*                              Structures / Unions                           *
******************************************************************************/
typedef struct
    _SKIN_LOADER
    {
        E_GiM_SKIN_CATEGORY     skin_category;          /* Type of Skin loader */
        SKIN_CONTROL            skin_control;           /* Loader Control info */
        ULONG                   resource_pool_handle;   /* Resourcepool hadnle for the update*/
        BOOLEAN                 isTunerRequired;        /* Is Tuner required to load the update */
        E_GiM_RESOLUTION        acquiredResolutions;      /* OR ed mask of resoultiuons accquired by this lodaer*/
        E_GiM_RESOLUTION        persistedResolutions;      /* OR ed mask of resoultiuons persisted by this lodaer*/
        BOOLEAN                 isPersisted;            /* Is the update Persisted */
        BOOLEAN                 deleteSkin;         /* Used during Unload. Indicates whether the Skin has to be deleted immediately during this unload */
        ULONG                   applied_time;
        SKIN_CONFIG*            skin_config;            /* Loader Config info*/
    }SKIN_LOADER;

#define INVALID_SKIN_CATEGORY SKIN_MAX_CATEGORIES

/*****************************************************************************
*                             Function Prototypes                            *
******************************************************************************/

/******************************************************************************
* Function: SKINLOADER_Init                                                   *
*                                                                             *
* Description: Initializes the skin loader control inforamtion                *
*                                                                             *
* Returns:  GiM_OK -- Successfull Initialization                              *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*             _in_ GIRGIT_CONTROL* girgit_control                             *
*                                                                             *
*******************************************************************************/
GiM_STATUS SKINLOADER_Init(_in_ ULONG loader_id, _in_ GIRGIT_CONTROL* girgit_control);

/******************************************************************************
* Function: SKINLOADER_Load                                                   *
*                                                                             *
* Description: Initiate the load operation on the given loader.               *
*   If the resources for the update are already available, reload is triggered*
*   Else the resource are acuired again and applied.                          *
*                                                                             *
* Returns: GiM_OK   -- Load is Synchronous and Success                        *
*          GiM_ASYNCHRONOUS -- Load is Asynchronous and initiated successfully*
*          GiM_ERROR -- Not able to initiate load                             *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS SKINLOADER_Load(_in_ ULONG loader_id);

/******************************************************************************
* Function: SKINLOADER_UnLoad                                                 *
*                                                                             *
* Description:                                                                *
*                                                                             *
* Returns:                                                                    *
*                                                                             *
*                                                                             *
* Parameters:                                                                 *
*                                                                             *
*******************************************************************************/
GiM_STATUS SKINLOADER_UnLoad(_in_ ULONG loader_id);

/******************************************************************************
* Function: SKINLOADER_Persist                                                *
*                                                                             *
* Description:                                                                *
*                                                                             *
* Returns:                                                                    *
*                                                                             *
*                                                                             *
* Parameters:                                                                 *
*                                                                             *
*******************************************************************************/
GiM_STATUS SKINLOADER_Persist(_in_ ULONG loader_id,_in_ UBYTE location);

/******************************************************************************
* Function: SKINLOADER_Delete                                                 *
*                                                                             *
* Description:                                                                *
*                                                                             *
* Returns:                                                                    *
*                                                                             *
*                                                                             *
* Parameters:                                                                 *
*                                                                             *
*******************************************************************************/
GiM_STATUS SKINLOADER_Delete(_in_ ULONG loader_id);

/******************************************************************************
* Function: SKINLOADER_Reload                                                 *
*                                                                             *
* Description: Reloads the update. As resource are already acquired,          *
*   further acquision is nor needed                                           *
*                                                                             *
* Returns: GiM_OK -- Load Success                                             *
*          GiM_ERROR -- Load Failed                                           *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS SKINLOADER_Reload(_in_ ULONG loader_id);

/******************************************************************************
* Function: SKINLOADER_CallBackHandler                                                *
*                                                                             *
* Description: Handles URL and File notifications for loader.                 *
*                                                                             *
*                                                                             *
* Returns:  GiM_OK -- Notification handled successfully                       *
*           GiM_ERROR -- Not able to handle the notfication                   *
*                                                                             *
* Parameters: _in_ SKIN_LOADER* skin_loader                                   *
*           _out_ GiM_LOADER_PROPERTY* loader_property                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS SKINLOADER_CallBackHandler(_in_ E_GiM_NOTIFICATION reason,
                              _in_ ULONG loader_id,_in_ ULONG payload);

/*****************************************************************************
* Function: SKINLOADER_SetLoaderProperty                                *
*                                                                            *
* Description: Gets the loader property                                                             *
*                                                                            *
* Returns: GiM_OK   -- if successful                    *
*          GiM_ERROR -- if failed                       *
*                                                                            *
* Parameters:    _in_ SKIN_LOADER* skin_loader,             *
*           _in_ E_GiM_LOADER_PROPERTY loader_property             *
*                    _in_ ULONG value                                                        *
*                                                                            *
******************************************************************************/
GiM_STATUS SKINLOADER_SetLoaderProperty(_in_ SKIN_LOADER* skin_loader, _in_ E_GiM_LOADER_PROPERTY loader_property, _in_ ULONG value);

/*****************************************************************************
* Function: SKINLOADER_GetLoaderProperty                                *
*                                                                            *
* Description: Gets the loader property                                                             *
*                                                                            *
* Returns: GiM_OK   -- if successful                    *
*          GiM_ERROR -- if failed                       *
*                                                                            *
* Parameters:    _in_ SKIN_LOADER* skin_loader,             *
*           _in_ E_GiM_LOADER_PROPERTY loader_property             *
*                    _out_ ULONG* value                                                        *
*                                                                            *
******************************************************************************/
GiM_STATUS SKINLOADER_GetLoaderProperty(_in_ SKIN_LOADER* skin_loader, _in_ E_GiM_LOADER_PROPERTY loader_property, _out_ ULONG* value);

GiM_STATUS SKINLOADER_FreeLoaderInfo(_in_ SKIN_LOADER* skin_loader,_in_ E_GiM_RESOLUTION resolution);

USHORT SKINLOADER_GetResourcePackListForFileType(UBYTE file_type,_in_ SKIN_CONFIG* skin_config,ULONG gim_resolution,ULONG *resource_pack_list);

void SKINLOADER_getResourceFileToLoad(_in_ SKIN_CONFIG* skin_config,_out_ UBYTE* file_url,ULONG resolutions_required,ULONG* platform_index,ULONG* resolution_index,ULONG* resource_file_index,UBYTE file_path[]);
#endif //_SKIN_LOADER_H_



