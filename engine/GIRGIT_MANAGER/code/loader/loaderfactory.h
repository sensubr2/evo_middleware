/******************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             *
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
*  File Name           :  loaderfactory.h                                     *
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

#ifndef _LOADER_FACTORY_H_
#define _LOADER_FACTORY_H_

/*****************************************************************************
*                               Constants                                    *
******************************************************************************/

#define MAX_NUM_SKIN_CATALOG_LOADERS (DATA_SOURCE_LAST)

/*****************************************************************************
*                               Macros                                       *
******************************************************************************/


/*****************************************************************************
*                                Enumerations                                *
******************************************************************************/
typedef enum
    _E_GiM_LOADER_PROPERTY
    {
        LOADER_PROPERTY_SKIN_CATEGORY,
        LOADER_PROPERTY_GIRGIT_ACTION,
        LOADER_PROPERTY_UPDATE_MODE,
        LOADER_PROPERTY_SKIN_ID,
        LOADER_PROPERTY_RESOLUTIONS_MODIFIED,
        LOADER_PROPERTY_RESOLUTIONS_ACQUIRED,
        LOADER_PROPERTY_RESOLUTIONS_PERSISTED,
        LOADER_PROPERTY_TUNER_REQUIRED,
        LOADER_PROPERTY_NUMBER_OF_SKINS
    }E_GiM_LOADER_PROPERTY;

typedef enum
    _E_GiM_LOADER
    {
        LOADER_SKIN,            /* Loader Type Skin(base/du/theme/odu) */
        LOADER_SKIN_CATALOG,   /* Loader Type Skin Catalog */
        LOADER_TYPE_ALL = 0xFFFF
    }E_GiM_LOADER;

typedef enum
    _E_GiM_LOADER_STATE
    {
        LOADER_STATE_NONE       = 0x0001,
        LOADER_STATE_READY      = 0x0002,
        LOADER_STATE_LOAD       = 0x0004,
        LOADER_STATE_UNLOAD     = 0x0008,
        LOADER_STATE_PERSIST    = 0x0010,
        LOADER_STATE_DELETE     = 0x0020,
        LOADER_STATE_SUCCESS    = 0x0040,
        LOADER_STATE_FAIL       = 0x0080,
        LOADER_STATE_ALL        = 0xFFFF
    }E_GiM_LOADER_STATE;

/*****************************************************************************
*                              Structures / Unions                           *
******************************************************************************/
/* Function pointers for loader operations */
typedef GiM_STATUS (*fpLoad)(_in_ ULONG loader_handle);

typedef GiM_STATUS (*fpUnLoad)(_in_ ULONG loader_handle);


typedef GiM_STATUS (*fpPersist)(_in_ ULONG loader_handle,_in_ UBYTE location);

typedef GiM_STATUS (*fpDelete)(_in_ ULONG loader_handle);

/* Function pointer for processing notifications(file/ url) to the loader */
typedef GiM_STATUS (*fpLoaderHandler)(_in_ E_GiM_NOTIFICATION reason,_in_ ULONG loader_handle,_in_ ULONG payload);

/* Callback function for notifying loader state changes to the registed client(s) */
typedef GiM_STATUS (*fpLoaderStateCbk)(_in_ ULONG loader_handle,_in_ E_GiM_LOADER_STATE loader_state);

typedef struct
    _GiM_LOADER
    {
        E_GiM_LOADER        loader_type;        /* Type of the loader(skin/skincatalog...) */
        ULONG               loader_handle;      /* Unique identifier for the loader */
        E_GiM_LOADER_STATE  loader_state;       /* State of the loader */
        BOOLEAN             is_tuner_required;  /* Is Tuner required to load the update */
        BOOLEAN             isPersisted;        /* Is the update Persisted */
        //BOOLEAN             deleteSkin;         /* Used during Unload. Indicates whether the Skin has to be deleted immediately during this unload */
        ULONG               archive_file_handle;      
        void*               loader;             /* Loader */
        fpLoad              gimLoad;            /* FP for Load operation */
        fpUnLoad            gimUnLoad;          /* FP for Unload operation */
        fpPersist           gimPersist;         /* FP for Persist operation */
        fpDelete            gimDelete;          /* FP for Delete operation */
        fpLoaderHandler     gimHandler;         /* FP for loader notification handler */
    }GiM_LOADER;

typedef struct
    _GiM_LOADER_LIST_ENTRY
    {
        struct GiM_LOADER_LIST_ENTRY *next;
        GiM_LOADER* gim_loader;
    }GiM_LOADER_LIST_ENTRY;

/*****************************************************************************
*                             Function Prototypes                            *
******************************************************************************/

/******************************************************************************
* Function: LOADERFACTORY_Init                                                *
*                                                                             *
* Description: Initializes Loader Factory module.                             *
*   Registers a callback function to ntify loader status changes              *
*                                                                             *
* Returns: GiM_OK -- Initialization Successfull                               *
*          GiM_ERROR -- Initialization unSuccessfull                          *
*                                                                             *
* Parameters:  _in_ fpLoaderStateCbk loaderCallback                           *
*                                                                             *
******************************************************************************/
GiM_STATUS LOADERFACTORY_Init(
                          _in_ GiM_STATUS (*handler)(_in_ ULONG loader_handle,
                                              _in_ E_GiM_LOADER_STATE state));

/******************************************************************************
* Function: LOADERFACTORY_UnInit                                                *
*                                                                             *
* Description: UnInitializes Loader Factory module.                             *
*                                                                             *
* Returns:                           *
*                                                                             *
* Parameters: none                           *
*                                                                             *
******************************************************************************/
void LOADERFACTORY_UnInit(void);

/******************************************************************************
* Function:  LOADERFACTORY_CreateLoader                                       *
*                                                                             *
* Description:  Creates a Loader for the loader_type and initilizes loader    *
*                                                                             *
* Returns:  GiM_OK  -- Loader created successfully                            *
*           GiM_ERROR --  Loader creation failed                              *
*                                                                             *
* Parameters:  _in_  E_GiM_LOADER loader_type                                 *
*             _in_   GIRGIT_CONTROL* girgit_control                           *
*             _out_  GiM_LOADER** new_loader                                  *
*                                                                             *
******************************************************************************/
GiM_STATUS LOADERFACTORY_CreateLoader(_in_ E_GiM_LOADER    loader_type,
                                      _in_ GIRGIT_CONTROL* girgit_control,
                                     _out_ GiM_LOADER**    loader);

/******************************************************************************
* Function: LOADERFACTORY_GetLoader                                           *
*                                                                             *
* Description:  Gets the loader corresponding to the specified loader handle  *
*   from the loader list                                                      *
*                                                                             *
* Returns: GiM_OK   -- Able to find a loader corresponds to the loader_handle *
*          GiM_ERROR -- not able to find loader                               *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*            _out_ GiM_LOADER** loader                                        *
*******************************************************************************/
GiM_STATUS LOADERFACTORY_GetLoader(_in_ ULONG loader_handle,
                                  _out_ GiM_LOADER** loader);

/******************************************************************************
* Function: LOADERFACTORY_GetActiveLoader                                     *
*                                                                             *
* Description: Gets the currently active loader(for the ongoing update)       *
*                                                                             *
* Returns: GiM_OK   -- Able to find an active loader                          *
*          GiM_ERROR -- not able to find an active loader                     *
*                                                                             *
* Parameters:  _out_ GiM_LOADER** loader                                      *
*                                                                             *
*******************************************************************************/
GiM_STATUS LOADERFACTORY_GetActiveLoader(_out_ GiM_LOADER** loader);

/******************************************************************************
* Function: LOADERFACTORY_AddToLoaderList                                     *
*                                                                             *
* Description: Adds the specified loader to the loaders list                  *
*                                                                             *
* Returns: GiM_OK   -- Adding loader to list is successful                    *
*          GiM_ERROR -- Adding loader to list is failed                       *
*                                                                             *
* Parameters:  _in_ GiM_LOADER* loader                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS LOADERFACTORY_AddToLoaderList(_in_ GiM_LOADER* loader);

/******************************************************************************
* Function: LOADERFACTORY_RemoveLoaderFromLoaderList                          *
*                                                                             *
* Description: Removes the specified loader to the loaders list               *
*                                                                             *
* Returns: GiM_OK   -- if successful                    *
*          GiM_ERROR -- if failed                       *
*                                                                             *
* Parameters:  _in_ ULONG loader_handle                                       *
*                                                                             *
*******************************************************************************/
GiM_STATUS LOADERFACTORY_RemoveLoaderFromLoaderList(_in_ ULONG loader_handle);

/*****************************************************************************
* Function: LOADERFACTORY_SetLoaderProperty                                *
*                                                                            *
* Description: Sets the loader property                                                             *
*                                                                            *
* Returns: GiM_OK   -- if successful                    *
*          GiM_ERROR -- if failed                       *
*                                                                            *
* Parameters:    _in_ ULONG loader_handle,              *
*           _in_ E_GiM_LOADER_PROPERTY loader_property             *
*                    _in_ ULONG value                                                        *
*                                                                            *
******************************************************************************/
GiM_STATUS LOADERFACTORY_SetLoaderProperty(_in_ ULONG loader_handle,_in_ E_GiM_LOADER_PROPERTY loader_property,_in_ ULONG value);

/*****************************************************************************
* Function: LOADERFACTORY_GetLoaderProperty                                *
*                                                                            *
* Description: Gets the loader property                                                             *
*                                                                            *
* Returns: GiM_OK   -- if successful                    *
*          GiM_ERROR -- if failed                       *
*                                                                            *
* Parameters:    _in_ ULONG loader_handle,              *
*           _in_ E_GiM_LOADER_PROPERTY loader_property             *
*                    _out_ ULONG* value                                                        *
*                                                                            *
******************************************************************************/
GiM_STATUS LOADERFACTORY_GetLoaderProperty(_in_ ULONG loader_handle,_in_ E_GiM_LOADER_PROPERTY loader_property,_out_ ULONG* value);

/******************************************************************************
* Function: LOADERFACTORY_SetLoaderState                                      *
*                                                                             *
* Description: Updates state of the specified loader state to loader_state and*
*   notifies registered client(s) via callback about loader state change      *
*                                                                             *
* Returns:  GiM_OK -- Loader state updated successfully                       *
*           GiM_ERROR -- Not able to update loader state                      *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*             _in_ E_GiM_LOADER_STATE loader_state                            *
*                                                                             *
*******************************************************************************/
GiM_STATUS LOADERFACTORY_SetLoaderState(_in_ ULONG loader_handle,
                                        _in_ E_GiM_LOADER_STATE loader_state);

/******************************************************************************
* Function: LOADERFACTORY_GetLoaderState                                      *
*                                                                             *
* Description: Gets current state of the specified loader                     *
*                                                                             *
* Returns:  GiM_OK -- Able to get the loader state                            *
*           GiM_ERROR -- Not able to get loader state                         *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*             _in_ E_GiM_LOADER_STATE loader_state                            *
*                                                                             *
*******************************************************************************/
GiM_STATUS LOADERFACTORY_GetLoaderState(_in_ ULONG loader_handle,
                                      _out_ E_GiM_LOADER_STATE* loader_state);

/******************************************************************************
* Function: LOADERFACTORY_GetLoaderList                                       *
*                                                                             *
* Description: Gets the loader list                                           *
*                                                                             *
* Returns:  GiM_LOADER_LIST*                                                  *
*                                                                             *
* Parameters: None                                                            *
*                                                                             *
*******************************************************************************/
GiM_LOADER_LIST_ENTRY* LOADERFACTORY_GetLoaderList(void);

/******************************************************************************
* Function: LOADERFACTORY_PopulateFilteredLoadersList                                       *
*                                                                             *
* Description: Creates a list of applied loaders corresponding to given loader type         *
*                                                                             *
* Returns:  GiM_OK -- on success                            *
*           GiM_ERROR -- if failed                         *
*                                                                             *
* Parameters: _in_ E_GiM_LOADER loader_type                                                            *
*               _in_ E_GiM_LOADER_STATE loader_state                                    *
*               _out_ ULONG* filtered_loader_list                                                              *
*                                                                             *
*******************************************************************************/
GiM_STATUS LOADERFACTORY_PopulateFilteredLoadersList(_in_ E_GiM_LOADER loader_type,_in_ E_GiM_LOADER_STATE loader_state,_out_ ULONG* filtered_loader_list);

/******************************************************************************
* Function: LOADERFACTORY_GetIndexInSkinSequence                                       *
*                                                                             *
* Description: Gets the index in the Client configured skin sequence         *
*                                                                             *
* Returns: UBYTE     (index)                  *
*                                                                             *
* Parameters: _in_ E_GiM_SKIN_CATEGORY skin_category                        *
*                                                                             *
*******************************************************************************/
UBYTE LOADERFACTORY_GetIndexInSkinSequence(_in_ E_GiM_SKIN_CATEGORY skin_category);

/******************************************************************************
* Function: LOADERFACTORY_GetMaxNumberOfSkins                                       *
*                                                                             *
* Description: Gets the number of applicable skins         *
*                                                                             *
* Returns:  UBYTE  (number of skins )                           *
*                                                                             *
* Parameters:                                                             *
*                                                                             *
*******************************************************************************/
UBYTE LOADERFACTORY_GetMaxNumberOfSkins(void);

/******************************************************************************
* Function: LOADERFACTORY_NotifyStatus                                       *
*                                                                             *
* Description: Notifies status to update manager                                          *
*                                                                             *
* Returns:  GiM_OK -- on success                            *
*           GiM_ERROR -- on failure                         *
*                                                                             *
* Parameters: None                                                            *
*                                                                             *
*******************************************************************************/
GiM_STATUS LOADERFACTORY_NotifyStatus(_in_ ULONG loader_handle,_in_ E_GiM_LOADER_STATE loader_state);

GiM_STATUS LOADERFACTORY_RemoveLoaderFromLoaderListEx1(_in_ ULONG cfg_version, ULONG girgit_action);

void LOADERFACTORY_ClearLoaderList(void);

#endif //_LOADER_FACTORY_H_

