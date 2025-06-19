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
*  Task/Module Name    :  girgitconfig                                          *
*  File Name           :  girgitconfig.h                                      *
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

#ifndef _GIRGIT_CONFIG_H_
#define _GIRGIT_CONFIG_H_

/*****************************************************************************
*                               Constants                                    *
******************************************************************************/
/* None */

/*****************************************************************************
*                                Enumerations                                *
******************************************************************************/

typedef enum
    _E_GiM_GIRGIT_CONFIG
    {
        GIRGIT_CONFIG_SKIN
    }E_GiM_GIRGIT_CONFIG;

typedef enum
    _E_GiM_GIRGIT_CONFIG_VERSION
    {
        GIRGIT_CONFIG_SKIN_VERSION_BASE = 1,
        GIRGIT_CONFIG_SKIN_VERSION_PLATFORM,
        GIRGIT_CONFIG_SKIN_VERSION_COMPRESSION
    }E_GiM_GIRGIT_CONFIG_VERSION;


/*****************************************************************************
*                              Structures / Unions                           *
******************************************************************************/
typedef struct
    _GIRGIT_FILE_LIST
    {
        UBYTE   file_name[GiM_MAX_FILE_NAME_LENGTH];
        UBYTE   file_type;
        uint32_t   resource_pack_handle;
        uint32_t   uncompressed_size;
        uint32_t   compressed_size;
        UBYTE*   compressed_data;
    }GIRGIT_FILE_LIST;

typedef struct
    _RESOLUTION_DESCRIPTOR
    {
        USHORT              num_of_files;
        GIRGIT_FILE_LIST*   girgit_file_list;
    }RESOLUTION_DESCRIPTOR;

typedef struct
    _GIRGIT_FILE_LIST_INFO
    {
        E_GiM_RESOLUTION     resolution;
        USHORT                resolution_desc_len;
        RESOLUTION_DESCRIPTOR resolution_desc;
    }GIRGIT_FILE_LIST_INFO;

typedef struct
    _GIRGIT_PLATFORM_INFO
    {
        UBYTE platform_id;
        USHORT platform_desc_len;
        UBYTE num_of_resolutions;
        GIRGIT_FILE_LIST_INFO* girgit_file_list_info;
    }GIRGIT_PLATFORM_INFO;

typedef struct
    _SKIN_CONFIG_BINARY
{
    UBYTE           *skin_cfg_binary_data;
    uint32_t           skin_cfg_binary_data_len;
}SKIN_CONFIG_BINARY;

typedef struct
    _SKIN_CONFIG
    {
         uint32_t                  project_id;
         uint32_t                  project_version;
         uint32_t                  skin_id;
         UBYTE                  skin_name[GiM_MAX_SKIN_NAME_LENGTH];
         UBYTE                  num_of_platforms;
         GIRGIT_PLATFORM_INFO*  girgit_platform_info;
         SKIN_CONFIG_BINARY     config_bin;
    }SKIN_CONFIG;

typedef struct
    _GIRGIT_CFG
    {
        E_GiM_GIRGIT_CONFIG type;
        union{
                SKIN_CONFIG  skin_config;
             }config;
    }GIRGIT_CONFIG;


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
/* Method to parse the skin config information of the girgit content */
GiM_STATUS GIRGITCONFIG_ParseSkinConfigContent(_in_ UBYTE *girgit_config_content,
                                               _in_ ULONG size,
                                               _out_ SKIN_CONFIG *skin_config);

#endif //_GIRGIT_CONFIG_H_

