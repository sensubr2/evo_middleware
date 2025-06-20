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
*  Task/Module Name    :  girgitcontrol                                       *
*  File Name           :  girgitcontrol.h                                     *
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

#ifndef _GIRGIT_CONTROL_H_
#define _GIRGIT_CONTROL_H_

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

typedef enum
    _E_GiM_GIRGIT_ACTION
    {
        GIRGIT_ACTION_LOAD_DU,                    /* Load DU */
        GIRGIT_ACTION_REMOVE_DU,                  /* Remove DU */
        GIRGIT_ACTION_LOAD_THEME,                 /* Load theme */
        GIRGIT_ACTION_REMOVE_THEME,               /* Remove theme */
        GIRGIT_ACTION_CHANGE_THEME_CATALOG_SERVICE,    /* Change theme index service */
        GIRGIT_ACTION_CLEAR_NVRAM,                /* Clear NVRAM */
        GIRGIT_ACTION_CLEAR_FLASH,                /* Clear FLASH */
        GIRGIT_ACTION_LOAD_LANGUAGE_PACK,                 /* Load language pack */
        GIRGIT_ACTION_REMOVE_LANGUAGE_PACK,               /* Remove language pack */
        GIRGIT_ACTION_LOAD_EPG_UPDATE,			/* Load EPG Update (TestApp.fdr + Assets ) */
        GIRGIT_ACTION_REMOVE_EPG_UPDATE,		/* Remove EPG Update (TestApp.fdr + Assets ) */
        GIRGIT_ACTION_INVALID                     /* Invalid */
    }E_GiM_GIRGIT_ACTION;

typedef enum
    _E_GiM_GIRGIT_UPDATE_MODE
    {
        GIRGIT_UPDATE_MODE_FORCE,
        GIRGIT_UPDATE_MODE_STANDBY,
        GIRGIT_UPDATE_MODE_SNOOZE
    }E_GiM_GIRGIT_UPDATE_MODE;

typedef enum
    _E_GiM_GIRGIT_PROJECT
    {
        GIRGIT_PROJECT_BASE_THEME,
        GIRGIT_PROJECT_BASE_DU,
        GIRGIT_PROJECT_DERIVED_THEME,
        GIRGIT_PROJECT_THEME_DU,
        GIRGIT_PROJECT_ODU,
        GIRGIT_PROJECT_LANGUAGE_PACK,
        GIRGIT_PROJECT_BASE_EPG_UPDATE,
        GIRGIT_PROJECT_EPG_UPDATE_DU,
        GIRGIT_PROJECT_MAX_CATEGORIES
    }E_GiM_GIRGIT_PROJECT;

typedef enum
    _E_GiM_GIRGIT_CONTROL
    {
        GIRGIT_CONTROL_SKIN,
        GIRGIT_CONTROL_SKIN_CATALOG
    }E_GiM_GIRGIT_CONTROL;

/*****************************************************************************
*                              Structures / Unions                           *
******************************************************************************/
typedef struct
    _THEME_INFO
    {
        UBYTE           theme_name[GiM_MAX_SKIN_NAME_LENGTH];
        UBYTE           preview_filename[GiM_MAX_FILE_NAME_LENGTH];
        SKIN_CONTROL    skin_control;
    }THEME_INFO;

typedef struct
    _LANGUAGEPACK_INFO
    {
        uint32_t languagepack_id;
        UBYTE langaugepack_version;
        UBYTE           languagepack_name[GiM_MAX_SKIN_NAME_LENGTH];
        SKIN_CONTROL    skin_control;
    }LANGUAGEPACK_INFO;

typedef struct
    _SKIN_CATALOG_CONTROL
    {
        UBYTE        num_skins;
        uint32_t       skin_type;
        void           *skin_info;
       GIRGIT_LOCATOR girgit_locator;
    }SKIN_CATALOG_CONTROL;

typedef struct
    _GIRGIT_CTRL
    {
        E_GiM_GIRGIT_CONTROL type;
        uint32_t version;
        union{
            SKIN_CONTROL skin_control;
            SKIN_CATALOG_CONTROL skin_catalog_control;
        }control;
    }GIRGIT_CONTROL;

/*****************************************************************************
*                             Function Prototypes                            *
******************************************************************************/
/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
/* Method to parse the project information of the girgit content */
GiM_STATUS GIRGITCONTROL_ParseProjectInfo(_in_ UBYTE *girgit_control_content,
                                          _in_ ULONG size,
                                          _out_ ULONG *file_offset,
                                          _out_ PROJECT_INFO *project_info);

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
/* Method to parse the girgit Locator information of the girgit content */
GiM_STATUS GIRGITCONTROL_ParseGirgitLocator(_in_ UBYTE *girgit_control_content,
                                            _in_ ULONG size,
                                            _out_ ULONG *file_offset,
                                            _out_ GIRGIT_LOCATOR *girgit_locator);

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
/* Method to parse the skin control information of the girgit content */
GiM_STATUS GIRGITCONTROL_ParseSkinControlContent(_in_ UBYTE *girgit_control_content,
                                                 _in_ ULONG size,
                                                 _out_ SKIN_CONTROL *skin_control);

/*****************************************************************************
* Function:                                                                  *
*                                                                            *
* Description:                                                               *
*                                                                            *
*                                                                            *
* Returns:                                                                   *
*                                                                            *
*                                                                            *
* Parameters:                                                                *
*                                                                            *
******************************************************************************/
/* Method to parse the skin portfolio control information of the girgit content */
GiM_STATUS GIRGITCONTROL_ParseSkinCatalogControlContent(_in_ UBYTE *girgit_control_content,
                                                           _in_ ULONG size,
                                                           _out_ SKIN_CATALOG_CONTROL *skin_catalog_control);
#endif //_GIRGIT_CONTROL_H_

