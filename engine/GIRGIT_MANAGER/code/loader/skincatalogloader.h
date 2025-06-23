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
*  Task/Module Name    :  skincatalogloader                                *
*  File Name           :  skncatalogloader.h                              *
*  Author              :  Praveen P Sabade                                    *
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

#ifndef _SKIN_CATALOG_LOADER_H_
#define _SKIN_CATALOG_LOADER_H_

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
    _SKIN_CATALOG_BINARY
{
    UBYTE *skin_catalog_data;
    ULONG skin_catalog_data_len;
    UBYTE skin_catalog_file_name[GiM_MAX_FILE_NAME_LENGTH];
}SKIN_CATALOG_BINARY;

typedef struct
 _SKIN_CATALOG_LOADER
{
    ULONG                  skin_catalog_id;
    SKIN_CATALOG_CONTROL  skin_catalog_control;  /* skin catalog control info */
    SKIN_CATALOG_BINARY   skin_catalog_bin;
}SKIN_CATALOG_LOADER;

/*****************************************************************************
*                             Function Prototypes                            *
******************************************************************************/

/******************************************************************************
* Function: SKINCATALOGLOADER_Init                                         *
*                                                                             *
* Description: Initializes the skin catalog loader control inforamtion     *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*             _in_ GIRGIT_CONTROL* girgit_control                             *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_Init(_in_ ULONG loader_handle, _in_ GIRGIT_CONTROL* girgit_control);

/******************************************************************************
* Function: SKINCATALOGLOADER_Load                                         *
*                                                                             *
* Description: Initiates the Load operation on skin catalog loader         *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_Load(_in_ ULONG loader_id);

/******************************************************************************
* Function: SKINCATALOGLOADER_Unload                                       *
*                                                                             *
* Description: Initiates the unload operation on the given loader             *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_Unload(_in_ ULONG loader_id);

/******************************************************************************
* Function: SKINCATALOGLOADER_Persist                                      *
*                                                                             *
* Description: persists the Skin catalog in FFS                            *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_Persist(_in_ ULONG loader_id,  _in_ UBYTE location);

/******************************************************************************
* Function: SKINCATALOGLOADER_Delete                                       *
*                                                                             *
* Description:                                                                *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ ULONG loader_handle                                        *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_Delete(_in_ ULONG loader_id);

/******************************************************************************
* Function: SKiNCATALOGLOADER_CallBackHandler                              *
*                                                                             *
* Description: call back handler for File/URL notifications.                  *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ E_GiM_NOTIFICATION reason - [URL/FILE]                     *
*           _in_ ULONG loader_handle                                          *
*           _in_ void* payload                                                *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_CallBackHandler(_in_ E_GiM_NOTIFICATION reason,
                              _in_ ULONG loader_id,_in_ ULONG payload);

/******************************************************************************
* Function: SKINCATALOGLOADER_GetLoaderProperty                              *
*                                                                             *
* Description: Gets th loader property.                  *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ SKIN_CATALOG_LOADER* skin_portfolio_loader                     *
*           _in_ E_GiM_LOADER_PROPERTY loader_property                                        *
*           _out_ ULONG* value                                                *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_GetLoaderProperty(_in_ SKIN_CATALOG_LOADER* skin_catalog_loader,
                             _in_ E_GiM_LOADER_PROPERTY loader_property, _out_ ULONG* value);


/******************************************************************************
* Function: SKINCATALOGLOADER_SetProperty                              *
*                                                                             *
* Description: Sets th loader property.                  *
*                                                                             *
* Returns:  GiM_OK    -- Successfull Initialization                           *
*           GiM_ERROR -- Initialization failed                                *
*                                                                             *
* Parameters: _in_ SKIN_CATALOG_LOADER* skin_portfolio_loader                     *
*           _in_ E_GiM_LOADER_PROPERTY loader_property                                        *
*           _out_ ULONG* value                                                *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    SKINCATALOGLOADER_SetProperty(_in_ SKIN_CATALOG_LOADER* skin_catalog_loader,
                             _in_ E_GiM_LOADER_PROPERTY loader_property, _in_ ULONG value);


#endif //_SKIN_CATALOG_LOADER_H_

