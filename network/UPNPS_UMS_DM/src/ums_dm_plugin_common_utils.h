/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Tuner Container
*  File Name         : ums_dm_plugin_common_utils.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the definitions of the functions required to register container,
*                      item properties, and to allocate and free search and sort filters and list handle
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef UMS_DM_PLUGIN_COMMON_UTILS_H
#define UMS_DM_PLUGIN_COMMON_UTILS_H

typedef struct
{
    /*This field stores the data based on the type of resource
      with which it is associated*/
    void *data;

    /*This field stores the number of data units carried in 'data'*/
    ULONG num_of_data_units;

    /*To denote if this in use*/
    BOOLEAN in_use;
}PLUGIN_RESOURCE_DATA;

typedef enum
{
    TYPE_SEARCH_FILTER,
    TYPE_SORT_ORDER,
    TYPE_LIST_HANDLE,
}PLUGIN_RESOURCE_TYPE;

#ifndef MAX_ULONG_VALUE
#define MAX_ULONG_VALUE (0xFFFFFFFFUL)
#endif

STATUS PluginGetResource(PLUGIN_RESOURCE_TYPE res_type,PLUGIN_RESOURCE_DATA **res_data);

STATUS PluginFreeResource(PLUGIN_RESOURCE_TYPE res_type,PLUGIN_RESOURCE_DATA *res_data);

STATUS ValidatePluginResource(PLUGIN_RESOURCE_TYPE res_type,PLUGIN_RESOURCE_DATA *resource);

STATUS ParseHexString(UBYTE *hex_string,UBYTE **data,ULONG *data_len);

STATUS ValidateUPNPBooleanString(char *boolean_string, BOOLEAN *value);

#endif
