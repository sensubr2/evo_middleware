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
*  Project Name             :  Resource Pool                                       *
*  Task/Module Name         :                                                 *
*  File Name                :                                                 *
*  Author                   :  Pranay J                                        *
*  Originated               :                                                 *
*                                                                             *
*  Description              :                                                 *
*******************************************************************************/

#ifndef _RESOURCEPOOL_H_
#define _RESOURCEPOOL_H_

/*****************************************************************************
*                               Includes                                    *
******************************************************************************/
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "girgitresource.h"

/************************************************************************
                                Constants
*************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

typedef USHORT  RP_STATUS;

#define RP_OK                  0x0000
#define RP_ERROR               0xFFFF

/* Defines for Resource Type*/
typedef enum
{
    RESOURCE_POOL_TYPE_RESOURCE_PACKS,
    RESOURCE_POOL_TYPE_RESOURCES
}RESOURCE_POOL_TYPE;

/* Defines for Resource Type*/
typedef enum
{
    RESOURCE_SCHEMA_GIRGIT_URL = 0,
    RESOURCE_SCHEMA_GIRGIT_FONT,
    RESOURCE_SCHEMA_GIRGIT_IMAGE,
    RESOURCE_SCHEMA_GIRGIT_STRING,
    RESOURCE_SCHEMA_GIRGIT_COLOR,
    RESOURCE_SCHEMA_GIRGIT_SCREEN,
    RESOURCE_SCHEMA_GIRGIT_ANIMATIONMAP,
    RESOURCE_SCHEMA_GIRGIT_ANIMATIONSCHEME,
    RESOURCE_SCHEMA_GIRGIT_STYLE,
    RESOURCE_SCHEMA_GIRGIT_GROUP,
    RESOURCE_SCHEMA_GIRGIT_CONTEXT,
    RESOURCE_SCHEMA_GIRGIT_FONT_DATA,
    RESOURCE_SCHEMA_CUSTOM,
    RESOURCE_SCHEMA_INVALID
}RESOURCE_SCHEMA_ID;

/* Defines for Resource Type Filter */
typedef enum
{
    RESOURCE_SCHEMA_FILTER_NONE = 0x0000,
    RESOURCE_SCHEMA_FILTER_GIRGIT_URL = 0x0001,
    RESOURCE_SCHEMA_FILTER_GIRGIT_FONT = 0x0002,
    RESOURCE_SCHEMA_FILTER_GIRGIT_IMAGE = 0x0004,
    RESOURCE_SCHEMA_FILTER_GIRGIT_STRING = 0x0008,
    RESOURCE_SCHEMA_FILTER_GIRGIT_COLOR = 0x0010,
    RESOURCE_SCHEMA_FILTER_GIRGIT_SCREEN = 0x0020,
    RESOURCE_SCHEMA_FILTER_GIRGIT_ANIMATIONMAP = 0x0040,
    RESOURCE_SCHEMA_FILTER_GIRGIT_ANIMATIONSCHEME = 0x0080,
    RESOURCE_SCHEMA_FILTER_GIRGIT_STYLE = 0x0100,
    RESOURCE_SCHEMA_FILTER_GIRGIT_GROUP = 0x0400,
    RESOURCE_SCHEMA_FILTER_GIRGIT_CONTEXT = 0x0800,
    RESOURCE_SCHEMA_FILTER_GIRGIT_FONT_DATA = 0x1000,
    RESOURCE_SCHEMA_FILTER_GIRGIT_ALL = 0x1FFF,
    RESOURCE_SCHEMA_FILTER_CUSTOM = 0x8000,
    RESOURCE_SCHEMA_FILTER_ALL = 0xFFFF
}RESOURCE_SCHEMA_FILTER;

typedef enum
    _RESOURCE_PACK_SOURCE
    {
        RP_SOURCE_FLASH,      /* Data source FLASH */
        RP_SOURCE_FFS,        /* Data source FFS   */
        RP_SOURCE_RAM,        /* Data source RAM */
        RP_SOURCE_DSMCC,      /* Data source DSMCC */
        RP_SOURCE_IP,         /* Data source IP */
        RP_SOURCE_ARCHIVE,    /* Data source Archive */
        RP_SOURCE_HDD,    /* Data source HDD */
        RP_SOURCE_MHC,    /* Data source MHC */
        RP_SOURCE_LAST
    }RESOURCE_PACK_SOURCE;

typedef enum
{
    IMAGE_MIRROR_TYPE_NO_MIRROR = 0,
    IMAGE_MIRROR_TYPE_MIRROR
}IMAGE_MIRROR_TYPE;

typedef enum
{
    IMAGE_RESOURCE_SYNTAX_VERSION_FIRST = 1,
    IMAGE_RESOURCE_SYNTAX_VERSION_MIRROR_TYPE,
    IMAGE_RESOURCE_SYNTAX_VERSION_PALLETE_SOURCE,
    IMAGE_RESOURCE_SYNTAX_VERSION_LAST
}IMAGE_RESOURCE_SYNTAX_VERSION;

typedef enum
{
    IMAGE_RESOURCE_DATA_OFFSET_CACHE_PRIORITY = 0,
    IMAGE_RESOURCE_DATA_OFFSET_IMAGE_TYPE,
    IMAGE_RESOURCE_DATA_OFFSET_MIRROR_TYPE,
    IMAGE_RESOURCE_DATA_OFFSET_PALLETE_SOURCE
}IMAGE_RESOURCE_DATA_OFFSET;

#define RESOURCEPOOL_GET_SCHEMA_MASK(schema_id) ((schema_id == RESOURCE_SCHEMA_INVALID)?RESOURCE_SCHEMA_FILTER_ALL :(1<<schema_id))

typedef ULONG RESOURCE_POOL_HANDLE;
typedef ULONG RESOURCE_PACK_HANDLE;

#define RESOURCESCHEMA_START_ID (RESOURCE_SCHEMA_GIRGIT_URL)
#define MAX_NUM_RESOURCESCHEMAS (RESOURCE_SCHEMA_INVALID)

#define GIRGIT_SCHEMA_START_ID (RESOURCE_SCHEMA_GIRGIT_URL)
#define GIRGIT_SCHEMA_END_ID (RESOURCE_SCHEMA_CUSTOM - 1)

#define INVALID_RESOURCE_ID             (0x7FFFFFFFUL)
#define INVALID_RESOURCE_POOL_HANDLE    (0)
#define INVALID_RESOURCE_PACK_HANDLE    (0)
#define RESOURCE_POOL_HANDLE_ALL        (0xFFFFFFFFUL)

#define MAX_RESOURCE_DATA_SIZE (0xFFFFFFFFUL)

typedef struct _RP_CHANGE_SUMMARY
{
    ULONG    RP_ID;
    ULONG    schema_id;
    ULONG   number_of_resources;    /* This will be 0 in case complete schema is changed */
    ULONG*  RID_list;
} RP_CHANGE_SUMMARY;

typedef void (*RPChangeListener)(RP_CHANGE_SUMMARY* summary, void* user_data);

/************************************************************************
            Custom Resource
*************************************************************************/

/* CUSTOM Resource elements */
typedef struct
_CUSTOM_RESOURCE
{
    ULONG   size;
    UBYTE   *resource_data;
}CUSTOM_RESOURCE;


/************************************************************************
            Resource Data
*************************************************************************/

typedef union
_RESOURCEDATA
{
    GIRGIT_URL_RESOURCE             url_girgit_resource;
    GIRGIT_FONT_RESOURCE                font_girgit_resource;
    GIRGIT_COLOR_RESOURCE           color_girgit_resource;
    GIRGIT_STRING_RESOURCE              string_girgit_resource;
    GIRGIT_IMAGE_RESOURCE               image_girgit_resource;
    GIRGIT_SCREEN_RESOURCE          screen_girgit_resource;
    GIRGIT_ANIMATIONMAP_RESOURCE        animationmap_girgit_resource;
    GIRGIT_ANIMATIONSCHEME_RESOURCE animationscheme_girgit_resource;
    GIRGIT_STYLE_RESOURCE               style_girgit_resource;
    GIRGIT_GROUP_RESOURCE               group_girgit_resource;
    GIRGIT_CONTEXT_RESOURCE               context_girgit_resource;
    GIRGIT_FONT_DATA_RESOURCE   font_data_girgit_resource;
    CUSTOM_RESOURCE                 custom_resource;
}RESOURCEDATA;


/************************************************************************
            Resource Map
*************************************************************************/

/* Resource Data LIST element */
typedef struct
_RESOURCEMAP_ENTRY
{
    struct _RESOURCEMAP_ENTRY   *next;
    ULONG   resource_id;
    ULONG   size;
    UBYTE*  resource;
}RESOURCEMAP_ENTRY ;


/************************************************************************
            Resource Pack
*************************************************************************/

typedef struct
_RESOURCE_PACK
{
    RESOURCE_PACK_HANDLE        resource_pack_handle;  /*(MSB) First Byte -Is Parsed, Next Byte - Resource Schema ID, Last 2 Bytes - Unique Resource Pack ID (LSB)*/
    RESOURCE_PACK_SOURCE       data_source;
    UBYTE       *resource_file_data;
    ULONG       size;
}RESOURCE_PACK;


/* Resource File LIST element */
typedef struct
_RESOURCE_PACK_LIST_ENTRY
{
    struct _RESOURCE_PACK_LIST_ENTRY   *next;
    RESOURCE_PACK                       resource_pack;
}RESOURCE_PACK_LIST_ENTRY ;


/************************************************************************
            Resource Schema
*************************************************************************/

/* Resource Schema LIST element */
typedef struct
_RESOURCE_SCHEMA
{
    RESOURCE_SCHEMA_ID resourceschema_id;
    RESOURCE_PACK_LIST_ENTRY* resource_pack_list;
    RESOURCEMAP_ENTRY* resource_map;
    UBYTE syntax_version;
    void *extra_info;
    ULONG num_of_resources;
}RESOURCE_SCHEMA;


/************************************************************************
            Resource Pool Listener
*************************************************************************/

typedef struct
_RESOURCEPOOL_LISTENER_LIST_ENTRY
{
    struct _RESOURCEPOOL_LISTENER_LIST_ENTRY*   next;
    RESOURCE_POOL_HANDLE resourcepool_handle;
    RESOURCE_SCHEMA_FILTER schema_mask;
    RPChangeListener resourcepool_listener;
}RESOURCEPOOL_LISTENER_LIST_ENTRY;


/************************************************************************
            Resource Pool
*************************************************************************/

typedef struct _RESOURCEPOOL
{
    RESOURCE_POOL_HANDLE    resourcepool_handle; /*(MSB) First Byte -Is sharable, Next Byte - Resourcepool Type, Last 2 Bytes - Unique Resource Pool ID (LSB)*/
    RESOURCE_SCHEMA resource_schema[MAX_NUM_RESOURCESCHEMAS];
}RESOURCEPOOL;


/************************************************************************
            Resource Pool List
*************************************************************************/

/* Resource Pool LIST element */
typedef struct
_RESOURCEPOOL_LIST_ENTRY
{
    struct _RESOURCEPOOL_LIST_ENTRY     *next;
    RESOURCEPOOL            resourcepool;
}RESOURCEPOOL_LIST_ENTRY;


/************************************************************************
*************************************************************************/

/*************************************************************************/
/*                                  Internal Functions exposed                                  */
/*************************************************************************/

/**************************************************************************************************
    Add Resource to the Resource Schema
    Note :- External resources are ones for which resource_data points to memory i.e. not allocated by Resource Pool
            and others are termed as Internal
**************************************************************************************************/
RP_STATUS RESOURCEPOOL_AddResourceToResourceSchema( _in_ RESOURCE_SCHEMA* resourceschema,
                                                               _in_ ULONG resource_id,
                                                               _in_ ULONG size,
                                                               _in_ UBYTE* resource_data,
                                                               _in_ BOOLEAN is_external);


/*************************************************************
    Delete Resource from Resource Pool schema list
*************************************************************/
RP_STATUS RESOURCEPOOL_DeleteResourceFromResourceSchema(_in_ RESOURCE_SCHEMA *resourceschema,
                                                                _in_ ULONG resource_id,
                                                                _in_ BOOLEAN is_external);


/************************************************************************
            External Functions exposed
*************************************************************************/

/********************************************************************************************************
    Function: RPAPICreateResourcePool

    Description:  Creates a ResourcePool

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.

    Parameters:
    RESOURCE_POOL_TYPE      resourcepool_type   IN      Type of ResourcePool to be created
    RESOURCE_POOL_HANDLE    resourcepool_handle     OUT     Handle to uniquely identify the ResourcePool
*********************************************************************************************************/
RP_STATUS
RPAPICreateResourcePool(_in_ RESOURCE_POOL_TYPE resourcepool_type, _out_ RESOURCE_POOL_HANDLE *resourcepool_handle);

/********************************************************************************************************
    Function: RPAPIRegisterResourcePoolUpdateListener

    Description:  Registers a ResourcePool Callback Function

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.

    Parameters:
    RESOURCE_POOL_HANDLE    resourcepool_handle     IN      Handle to uniquely identify the ResourcePool
    RPChangeListener        listener                IN      CallBack Function
    RESOURCE_SCHEMA_FILTER  schema_mask             IN      Resource schema mask
*********************************************************************************************************/
RP_STATUS
RPAPIRegisterResourcePoolUpdateListener(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle, _in_ RPChangeListener listener, _in_ RESOURCE_SCHEMA_FILTER schema_mask);

/********************************************************************************************************
    Function: RPAPIDeregisterResourcePoolUpdateListener

    Description:  Deregisters a ResourcePool Callback Function

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.

    Parameters:
    RESOURCE_POOL_HANDLE    resourcepool_handle     IN      Handle to uniquely identify the ResourcePool
    RPChangeListener        listener                IN      CallBack Function
*********************************************************************************************************/
RP_STATUS
RPAPIDeregisterResourcePoolUpdateListener(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle, _in_ RPChangeListener listener);


/********************************************************************************************************
    Function: RPAPICreateResourcePack

    Description:  Creates a Resource Pack
                (Resouce file data is added in the form of Resource Pack to the Resource Pool)

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE        resourcepool_handle     IN  Unique ResourcePool Handle
    RESOURCE_SCHEMA_ID      resourceschema_id           IN  Schema type of the resource
    UBYTE                       *resource_file_data             IN  Resource Data
    ULONG                       file_data_size                  IN  Size of the resource file data
   RESOURCE_PACK_SOURCE                      data_source
    RESOURCE_PACK_HANDLE        *resource_pack_handle       OUT  Resource Pack Handle
*********************************************************************************************************/
RP_STATUS
RPAPICreateResourcePack(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                    _in_ RESOURCE_SCHEMA_ID     resourceschema_id,
                                    _in_ UBYTE*     resource_file_data,
                                    _in_ ULONG  file_data_size,
                                    _in_ RESOURCE_PACK_SOURCE data_source,
                                    _out_ RESOURCE_PACK_HANDLE* resource_pack_handle);

/********************************************************************************************************
    Function: RPAPIDestroyResourcePack

    Description:  Destroys a Resource Pack
                (Resouce file data is added in the form of Resource Pack to the Resource Pool)

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE        resourcepool_handle     IN  Unique ResourcePool Handle
    RESOURCE_PACK_HANDLE        resource_pack_handle        IN  Resource Pack Handle
*********************************************************************************************************/
RP_STATUS
RPAPIDestroyResourcePack(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                    _in_ RESOURCE_PACK_HANDLE resource_pack_handle);

/********************************************************************************************************
    Function: RPAPIAddResourcePackList

    Description:  Adds the resources present in the specified Resource pack to the ResourcePool

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE        resourcepool_handle      IN  Unique ResourcePool Handle
    RESOURCE_PACK_HANDLE        resource_pack_handle        IN  Resource pack handle
*********************************************************************************************************/
RP_STATUS
RPAPIAddResourcePackList(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                  _in_ RESOURCE_SCHEMA_ID resourceschema_id,
                            _in_ RESOURCE_PACK_HANDLE *resource_pack_handle_list,
                            _in_ USHORT num_of_resource_packs);
/********************************************************************************************************
    Function: RPAPIAddResourcePack

    Description:  Adds the resources present in the specified Resource pack to the ResourcePool

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE        resourcepool_handle      IN  Unique ResourcePool Handle
    RESOURCE_PACK_HANDLE        resource_pack_handle        IN  Resource pack handle
*********************************************************************************************************/
RP_STATUS
RPAPIAddResourcePack(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                            _in_ RESOURCE_PACK_HANDLE resource_pack_handle);

/********************************************************************************************************
    Function: RPAPIGetDataFromResourcePack

    Description:  Gets the resource data from the Resource Pack

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE            resourcepool_handle IN  Unique ResourcePool Handle
    RESOURCE_PACK_HANDLE        resource_pack_handle    IN  Resource pack handle
    UBYTE                       **data                  OUT  Resource file Data
    ULONG                       size                    OUT  Size of the resource file data
*********************************************************************************************************/
RP_STATUS
RPAPIGetDataFromResourcePack(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                            _in_ RESOURCE_PACK_HANDLE resource_pack_handle,
                            _out_ UBYTE** data,
                            _out_ ULONG* size);

/********************************************************************************************************
    Function: RPAPIAddResource

    Description:  Adds the resource to the ResourcePool. No duplicates of ResourceIDs are allowed.
                (Allocates Memory based on Schema ID, Parses and Copies the resource data to it)

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE            resourcepool_handle     IN  Unique ResourcePool Handle
    RESOURCE_SCHEMA_ID      resourceschema_id           IN  Schema type of the resource
    ULONG                       resource_id             IN  ID of the resource
    ULONG                       size                        IN  Size of the resource data
    UBYTE                       *resource_data              IN  Resource Data
*********************************************************************************************************/
RP_STATUS
RPAPIAddResource(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                    _in_ RESOURCE_SCHEMA_ID  resourceschema_id,
                                    _in_ ULONG  resource_id,
                                    _in_ ULONG  size,
                                    _in_ UBYTE *resource_data);

/********************************************************************************************************
    Function: RPAPIRemoveResource

    Description:  Remove the specified data from the ResourcePool
                (Frees the momory allocated for the Resource)

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE            resourcepool_handle         IN  Unique ResourcePool Handle
    RESOURCE_SCHEMA_ID      resourceschema_id           IN  Schema type of the resource
    ULONG                       resource_id             IN  ID of the resource
*********************************************************************************************************/
RP_STATUS
RPAPIRemoveResource(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                            _in_ RESOURCE_SCHEMA_ID resourceschema_id,
                                            _in_ ULONG resource_id);


/********************************************************************************************************
    Function: RPAPIGetResource

    Description:  Get the Resource data for the specified Resource

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE            resourcepool_handle         IN  Unique ResourcePool Handle
    RESOURCE_SCHEMA_ID      resourceschema_id           IN  Schema type of the resource
    ULONG                       resource_id             IN  ID of the resource
    RESOURCEDATA                *resource_data              OUT Resource Data
*********************************************************************************************************/
RP_STATUS
RPAPIGetResource(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                        _in_ RESOURCE_SCHEMA_ID     resourceschema_id,
                                        _in_ ULONG  resource_id,
                                        _out_ RESOURCEDATA  *resource_data);

/********************************************************************************************************
    Function: RPAPIGetResourceData

    Description:  Get the Raw Resource data for the specified Resource

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE            resourcepool_handle         IN  Unique ResourcePool Handle
    RESOURCE_SCHEMA_ID      resourceschema_id           IN  Schema type of the resource
    ULONG                       resource_id             IN  ID of the resource
    ULONG                       offset                  IN  Offset in the Resource Data
    UBYTE                       **resource_data             OUT Resource Data
    ULONG                       *size                   OUT Resource Data Size
*********************************************************************************************************/
RP_STATUS
RPAPIGetResourceData(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                        _in_ RESOURCE_SCHEMA_ID     resourceschema_id,
                                        _in_ ULONG  resource_id,
                                        _in_ ULONG  offset,
                                        _out_ UBYTE  **resource_data,
                                        _out_ ULONG* size);

/********************************************************************************************************
    Function: RPAPIFlushResourcePool

    Description:  Releases all the resources belonging to ResourceSchemas in the specified ResourcePool.

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE        resourcepool_handle        IN  Unique ResourcePool Handle
    RESOURCE_SCHEMA_FILTER                          resourceschema_filter     IN  Bitwise ORed bitmask of the Schema Filters.
*********************************************************************************************************/
RP_STATUS
RPAPIFlushResourcePool(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                            _in_ RESOURCE_SCHEMA_FILTER resourceschema_filter);


/********************************************************************************************************
    Function: RPAPIDestroyResourcePool

    Description:  Destroy the  ResourcePool & all the Resources stored in it.

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE        resourcepool_handle       IN  Unique ResourcePool Handle
*********************************************************************************************************/
RP_STATUS
RPAPIDestroyResourcePool(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle);

/********************************************************************************************************
    Function: RPAPIGetResourceCount

    Description:  Count the resources available in the ResourceSchemas

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE        resourcepool_handle         IN  Unique ResourcePool Handle
    RESOURCE_SCHEMA_FILTER      resourceschema_filter               IN  Bitwise ORed bitmask of the Schema Filters.
    ULONG                       *resource_count             OUT Resource Count.
*********************************************************************************************************/
RP_STATUS
RPAPIGetResourceCount(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                    _in_ RESOURCE_SCHEMA_FILTER     resourceschema_filter,
                                    _out_ ULONG     *resource_count);

/********************************************************************************************************
    Function: RPAPIGetResourceIdList

    Description:  Count the resources available in the ResourceSchemas

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    RESOURCE_POOL_HANDLE        resourcepool_handle         IN  Unique ResourcePool Handle
    RESOURCE_SCHEMA_ID      resourceschema_id               IN  schema Id.
    ULONG                       *resource_id             OUT Resource id list.
*********************************************************************************************************/
RP_STATUS
RPAPIGetResourceIdList(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                     _in_ RESOURCE_SCHEMA_ID     resourceschema_id,
                                     _in_ ULONG     resource_count,
                                    _out_ ULONG     *resource_id_list);

/********************************************************************************************************
    Function: RPAPIGetPalette

    Description:  Get the palette from the resource pool

    Returns:
                          RP_STATUS     RP_OK       : if successful.
            :                                RP_ERROR : on failure.

    Parameters:
                          RESOURCE_POOL_HANDLE   resourcepool_handle   IN          key to indentify the resource pool
                          ULONG                              *resource_data            OUT       palette information
                          ULONG                              *resource_length          OUT       resource count in the palette
                          UBYTE                              *color_mode                OUT       color mode 8bit/16bit or 32 bit
*********************************************************************************************************/

RP_STATUS
RPAPIGetPalette(_in_   RESOURCE_POOL_HANDLE   resourcepool_handle,
                   _out_  ULONG                 *resource_data,
                   _out_  ULONG                 *resource_length,
                   _out_  UBYTE                 *color_mode);


/********************************************************************************************************
    Function: RPAPIGetResourcePoolCount

    Description:  Get active resourcepool count

    Returns:
    UBYTE   number of active resource pools

    Parameters:
*********************************************************************************************************/
UBYTE
RPAPIGetResourcePoolCount(void);

RESOURCE_SCHEMA_FILTER
    RPAPIGetFilterTypeForSchema(RESOURCE_SCHEMA_ID schema_id);

#ifdef FEATURE_RP_UNITTEST
/********************************************************************************************************
    Function: RPAPIGetNativeResourcePool

    Description:  Get resourcepool Based on resourcepool key

    Returns:

    Parameters:
    ULONG                   resourcepool_key        IN      Key to identify the ResourcePool
    RESOURCE_POOL_HANDLE    respool                 OUT     Pointer to the ResourcePool
*********************************************************************************************************/
void
RPAPIGetNativeResourcePool(_in_ ULONG resourcepool_key, void** respool);

#endif

#if 0
/********************************************************************************************************
    Function: RPAPICreateResourcePoolEx

    Description:  Creates a ResourcePool & associates it with the specified Key

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    ULONG                   resourcepool_key        IN      Key to identify the ResourcePool
    BOOLEAN             sharable                IN      Indicates if the resourcepool is sharable or not
    RESOURCE_POOL_HANDLE    resourcepool_handle     OUT     Handle to uniquely identify the ResourcePool
*********************************************************************************************************/
RP_STATUS
RPAPICreateResourcePoolEx(_in_ ULONG resourcepool_key,
                                _in_ BOOLEAN sharable,
                                _out_ RESOURCE_POOL_HANDLE *resourcepool_handle);

/********************************************************************************************************
    Function: RPAPIGetUniqueResourcePoolKey

    Description:  Get a Unique Key for ResourcePool

    Returns:
    RP_STATUS     RP_OK     : if successful.
                      : error on failure.
    Parameters:
    int*        resourcepool_key            OUT  Unique Key for ResourcePool
*********************************************************************************************************/

RP_STATUS
RPAPIGetUniqueResourcePoolKey(_out_ int *resourcepool_key);

/********************************************************************************************
    Cleanup the non-sharable resourcepool & associated resources on a platform shutdown
********************************************************************************************/
void ResourcePool_ShutDown(void);

/********************************************************************************************
    Print the memory statistics of the all the available Resource Pool
********************************************************************************************/
void ResourcePool_PrintMemoryStats(void);

#endif

#ifdef __cplusplus
}
#endif

#endif /* _RESOURCEPOOL_H_ */



