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
#include <string.h>

/* Resourcepool specific headers */
#include "resourcepool.h"
#include "girgitresourcepack.h"
#include "resourcepoolutil.h"
#include "girgitfontdata.h"

#include "gimtypes.h"
#include "girgitmanager.h"

/* Logging specific headers */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define RP_DBG(params)  RP_RESOURCEPOOL_DBG(params)
#else
    #define RP_DBG(params)
#endif

UBYTE       g_respool_comp_id = 0;

extern STATUS APPMGRHandleLowMemory(void);

/**********************************************************
    Local Macros
***********************************************************/
#define GET_RESOURCEPOOL_ID(resource_pool_handle)       (resource_pool_handle & 0x0000FFFF)

#define SET_RESOURCEPOOL_ID(resource_pool_handle, resource_pool_id) resource_pool_handle = ((resource_pool_handle)|((resource_pool_id) & 0x0000FFFF))

#define GET_RESOURCEPOOL_TYPE(resource_pool_handle)     ((resource_pool_handle & 0x00FF0000)>>16)

#define SET_RESOURCEPOOL_TYPE(resource_pool_handle, resource_pool_type) resource_pool_handle = ((resource_pool_handle)|(((resource_pool_type) & 0x000000FF)<<16))

#define GET_RESOURCEPOOL_SHARABLE_PROPERTY(resource_pool_handle)        (resource_pool_handle & 0xFF000000)

#define SET_RESOURCEPOOL_SHARABLE_PROPERTY(resource_pool_handle, value)     resource_pool_handle = ((resource_pool_handle) |(((value) & 0x000000FF)<<24))


#define GET_RESOURCEPACK_ID(resource_pack_handle)       (resource_pack_handle & 0x0000FFFF)

#define SET_RESOURCEPACK_ID(resource_pack_handle, resource_pack_id) resource_pack_handle = ((resource_pack_handle)|((resource_pack_id) & 0x0000FFFF))

#define GET_RESOURCEPACK_SCHEMA_ID(resource_pack_handle)    ((resource_pack_handle & 0x00FF0000)>>16)

#define SET_RESOURCEPACK_SCHEMA_ID(resource_pack_handle, resource_pack_schema_id)   resource_pack_handle = ((resource_pack_handle)|(((resource_pack_schema_id) & 0x000000FF)<<16))

#define GET_RESOURCEPACK_PARSED_PROPERTY(resource_pack_handle)      ((resource_pack_handle & 0x01000000)>> 24)

#define SET_RESOURCEPACK_PARSED_PROPERTY(resource_pack_handle, value) resource_pack_handle = (((resource_pack_handle) & 0xFEFFFFFF) |(((value) & 0x00000001)<<24))

/**********************************************************
    Local Structures
***********************************************************/

/* Defines the Association between Filter Mask & Schema IDs */
typedef struct _Filter_Schema_Map
{
    RESOURCE_SCHEMA_FILTER  schema_filter_mask;
    RESOURCE_SCHEMA_ID  resourceschema_id;
}FILTER_SCHEMA_MAP;

/* Associate the Filter Masks to appropriate Schema IDs */
static FILTER_SCHEMA_MAP f_filter_to_schema_map[MAX_NUM_RESOURCESCHEMAS] = {
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_URL, RESOURCE_SCHEMA_GIRGIT_URL},
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_FONT, RESOURCE_SCHEMA_GIRGIT_FONT},
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_IMAGE, RESOURCE_SCHEMA_GIRGIT_IMAGE},
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_STRING, RESOURCE_SCHEMA_GIRGIT_STRING},
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_COLOR, RESOURCE_SCHEMA_GIRGIT_COLOR},
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_SCREEN, RESOURCE_SCHEMA_GIRGIT_SCREEN},
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_ANIMATIONMAP, RESOURCE_SCHEMA_GIRGIT_ANIMATIONMAP},
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_ANIMATIONSCHEME, RESOURCE_SCHEMA_GIRGIT_ANIMATIONSCHEME},
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_STYLE, RESOURCE_SCHEMA_GIRGIT_STYLE},
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_GROUP, RESOURCE_SCHEMA_GIRGIT_GROUP},
                                {RESOURCE_SCHEMA_FILTER_GIRGIT_CONTEXT, RESOURCE_SCHEMA_GIRGIT_CONTEXT},
								{RESOURCE_SCHEMA_FILTER_GIRGIT_FONT_DATA, RESOURCE_SCHEMA_GIRGIT_FONT_DATA},
                                {RESOURCE_SCHEMA_FILTER_CUSTOM, RESOURCE_SCHEMA_CUSTOM},
                               };


/**********************************************************
    Local Declarations
***********************************************************/

/*Start pointer of the ResourcePool List*/
static RESOURCEPOOL_LIST_ENTRY  *f_resourcepool_list     = NULL;
static USHORT       f_resourcepool_count    = 0;
static USHORT       f_resourcepack_count = 0;
static USHORT       f_resource_change_count = 0;
static RESOURCEPOOL_LISTENER_LIST_ENTRY* f_resourcepool_listener_list = NULL;

/********************************************* Resource Pool *********************************************/

static RESOURCE_POOL_HANDLE createResourcePool(_in_ RESOURCE_POOL_TYPE resourcepool_type,_in_ BOOLEAN sharable);

static RP_STATUS deleteResourcePool(_in_ RESOURCE_POOL_HANDLE resourcepool_handle);

static RP_STATUS flushResourcePool(_in_ RESOURCEPOOL* resourcepool,
                                                _in_ RESOURCE_SCHEMA_FILTER resourceschema_filter,
                                                _in_ BOOLEAN flush_resource_packs);

static RESOURCE_POOL_HANDLE getUniqueResourcePoolID(_in_ RESOURCE_POOL_TYPE resourcepool_type,_in_ BOOLEAN sharable);

static RESOURCEPOOL* getResourcePool(_in_ RESOURCE_POOL_HANDLE resourcepool_handle);

static RESOURCE_SCHEMA *getResourceSchemaFromResPool( _in_ const RESOURCEPOOL *resourcepool,
                                                                                _in_ RESOURCE_SCHEMA_ID resourceschema_id);

static RP_STATUS registerResourcePoolUpdateListener(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                                _in_ RPChangeListener listener,
                                                _in_ RESOURCE_SCHEMA_FILTER schema_mask);

static RP_STATUS deregisterResourcePoolUpdateListener(_in_ RESOURCE_POOL_HANDLE resourcepool_handle,
                                                _in_ RPChangeListener listener);

static void destroyResourcePoolUpdateListenerList(_in_ RESOURCE_POOL_HANDLE resourcepool_handle);

static void notifyResourcePoolUpdate(_in_ RESOURCE_POOL_HANDLE resourcepool_handle, _in_ RP_CHANGE_SUMMARY* rp_change_summary);


/********************************************* Resource Schema *********************************************/

static RP_STATUS deleteAllResourcesFromResourceSchema(_in_ RESOURCE_SCHEMA* resourceschema,
                                                            _in_     RESOURCE_POOL_TYPE resourcepool_type);

static RP_STATUS deleteAllResourcesPacksFromSchema(_in_ RESOURCE_SCHEMA* resourceschema,
                                                        _in_     RESOURCE_POOL_TYPE resourcepool_type);

static RESOURCEMAP_ENTRY* getResourceFromResourceSchema( _in_ RESOURCE_SCHEMA *resource_schema,
                                                                    _in_ ULONG resource_id);
static ULONG getResourceCountInResourceSchema( _in_ RESOURCE_SCHEMA *resourcepool_schema);
#if 0
static ULONG getSizeOfResourceSchema(_in_ RESOURCE_SCHEMA *resourcepool_schema);
#endif

/********************************************* Resource Packs *********************************************/

static RP_STATUS createResourcePack(_in_ RESOURCE_SCHEMA* resourceschema,
                                    _in_ UBYTE* resource_file_data,
                                    _in_ ULONG file_data_size,
                                    _in_ RESOURCE_PACK_SOURCE data_source,
                                    _out_ RESOURCE_PACK_HANDLE* resource_pack_handle);

static RP_STATUS deleteResourcePack(RESOURCE_SCHEMA* resourceschema, RESOURCE_PACK_HANDLE resource_pack_handle);

static RP_STATUS extractResourcesFromResourcePack(_in_ RESOURCE_SCHEMA* resourceschema, RESOURCE_PACK_HANDLE resource_pack_handle);

static RP_STATUS getDataFromResourcePack(_in_ RESOURCE_SCHEMA* resourceschema,
                                            _in_ RESOURCE_PACK_HANDLE resource_pack_handle,
                                            _out_ UBYTE** data,
                                            _out_ ULONG* size);

static RESOURCE_PACK_HANDLE getUniqueResourcePackHandle(RESOURCE_SCHEMA_ID schema_id);

static BOOLEAN isSameResourcePackHandle(RESOURCE_PACK_HANDLE handle_1, RESOURCE_PACK_HANDLE handle_2);
static void getResourceCountIdList( _in_ RESOURCE_SCHEMA *resourcepool_schema,ULONG *resource_id_list);

/********************************************* Resource Map *********************************************/


static RP_STATUS addNewResourceMapEntry( _in_ RESOURCE_SCHEMA* resourceschema,
                               _in_ ULONG resource_id,
                               _in_ ULONG size,
                               _in_ UBYTE* resource_data,
                               _in_ BOOLEAN is_external);

static RP_STATUS updateResourceMapEntry( _in_ RESOURCE_SCHEMA* resourceschema,
                                                       _in_ RESOURCEMAP_ENTRY* resource_map_entry,
                                                       _in_ ULONG size,
                                                       _in_ UBYTE* resource_data,
                                                       _in_ BOOLEAN is_external);

static RP_STATUS deleteResourceMapEntry( _in_ RESOURCE_SCHEMA* resourceschema,
                                                    _in_ ULONG resource_id,
                                                    _in_ BOOLEAN is_external);


/**********************************************************************************************************************
                                                Local function Definitions
***********************************************************************************************************************/

/**********************************************************
                    RESOURCE POOL
***********************************************************/

/*************************************************************
    Create Resource Pool with supplied ResourcePool ID
*************************************************************/
static RESOURCE_POOL_HANDLE createResourcePool(_in_ RESOURCE_POOL_TYPE resourcepool_type,_in_ BOOLEAN sharable)
{
    RESOURCEPOOL_LIST_ENTRY *resourcepool_list_entry    = NULL;
    RESOURCE_POOL_HANDLE                   return_value          = INVALID_RESOURCE_POOL_HANDLE;
    UBYTE iterator = 0;

    RP_ENTRY_DBG(("createResourcePool "));

    /* Get Memory for the ResourcePool entry */
    resourcepool_list_entry = RESOURCEPOOL_MALLOC_STRUCT( RESOURCEPOOL_LIST_ENTRY );
    if ( resourcepool_list_entry != NULL )
    {
        memset( resourcepool_list_entry, 0, sizeof(RESOURCEPOOL_LIST_ENTRY) );

        resourcepool_list_entry->resourcepool.resourcepool_handle = getUniqueResourcePoolID(resourcepool_type,sharable);

        for(iterator = RESOURCESCHEMA_START_ID; iterator < MAX_NUM_RESOURCESCHEMAS; iterator++)
        {
            resourcepool_list_entry->resourcepool.resource_schema[iterator].resourceschema_id = iterator;
            resourcepool_list_entry->resourcepool.resource_schema[iterator].resource_map = NULL;
            resourcepool_list_entry->resourcepool.resource_schema[iterator].resource_pack_list = NULL;
        }

        resourcepool_list_entry->next                         = NULL;

        RP_DBG(("createResourcePool ->  ResourcepoolID = %ld, ResourcepoolList = 0x%x, sharable = %d ",
                resourcepool_list_entry->resourcepool.resourcepool_handle, resourcepool_list_entry, sharable));

        /* Insert in resource pool list */
        if (f_resourcepool_list == NULL)
        {
            f_resourcepool_list = resourcepool_list_entry;
        }
        else
        {
            resourcepool_list_entry->next   = f_resourcepool_list;
            f_resourcepool_list = resourcepool_list_entry;
        }

        return_value = resourcepool_list_entry->resourcepool.resourcepool_handle;
    }
    else
    {
        RP_ERROR_DBG(("createResourcePool ->  Memory Allocation FAILED "));

        if(resourcepool_list_entry != NULL)
        RESOURCEPOOL_FREE(resourcepool_list_entry);
    }

    RP_EXIT_DBG(("createResourcePool "));

    return return_value;

}


/*************************************************************
    Delete the Resource Pool from the ResourcePool List
*************************************************************/
static RP_STATUS deleteResourcePool(_in_ RESOURCE_POOL_HANDLE resourcepool_handle)
{
    RP_STATUS return_status = RP_ERROR;
    RESOURCEPOOL_LIST_ENTRY *resourcepool_list_iterator = f_resourcepool_list;
    RESOURCEPOOL_LIST_ENTRY *previous_resourcepool = f_resourcepool_list;
    BOOLEAN flush_resource_packs = FALSE;
    BOOLEAN is_found = FALSE;

    RP_ENTRY_DBG(("deleteResourcePool "));

    RP_DBG(("deleteResourcePool -> ResourcepoolID = %ld", resourcepool_handle));

    if( resourcepool_list_iterator != NULL )
    {
        while (resourcepool_list_iterator != NULL)
        {
            if(resourcepool_list_iterator->resourcepool.resourcepool_handle == resourcepool_handle)
            {
                /* If the First Node */
                if (resourcepool_list_iterator->resourcepool.resourcepool_handle == f_resourcepool_list->resourcepool.resourcepool_handle)
                {
                    /*update the new head*/
                    f_resourcepool_list = resourcepool_list_iterator->next;
                }
                else
                {
                    previous_resourcepool->next = resourcepool_list_iterator->next;
                }
                is_found = TRUE;
                break;
            }

            previous_resourcepool = resourcepool_list_iterator;
            resourcepool_list_iterator = resourcepool_list_iterator->next;
        }

        if((is_found == TRUE) && (resourcepool_list_iterator != NULL))
        {
            /*Clean Up Resource Pool*/
            if(GET_RESOURCEPOOL_TYPE(resourcepool_list_iterator->resourcepool.resourcepool_handle) == RESOURCE_POOL_TYPE_RESOURCE_PACKS)
            {
                flush_resource_packs = TRUE;
            }
            return_status = flushResourcePool(&(resourcepool_list_iterator->resourcepool), RESOURCE_SCHEMA_FILTER_ALL, flush_resource_packs);
            destroyResourcePoolUpdateListenerList(resourcepool_handle);

            RESOURCEPOOL_FREE(resourcepool_list_iterator);
        }
        else
        {
            RP_ERROR_DBG(("deleteResourcePool -> Invalid Resource Pool Handle"));
        }
    }

    RP_EXIT_DBG(("deleteResourcePool "));

    return return_status;
}


/*************************************************************
   Flush Resource/Resource Pack Content from Resource Pool
*************************************************************/
static RP_STATUS flushResourcePool(_in_ RESOURCEPOOL* resourcepool,
                                                _in_ RESOURCE_SCHEMA_FILTER resourceschema_filter,
                                                _in_ BOOLEAN flush_resource_packs)
{
    RP_STATUS   return_status    = RP_ERROR;
    RESOURCE_SCHEMA*        resourceschema = NULL;
    RESOURCE_SCHEMA_ID  schema_iterator = 0;
    RP_CHANGE_SUMMARY rp_change_summary ={0};

    if((resourcepool != NULL)&&
        (resourceschema_filter != RESOURCE_SCHEMA_FILTER_NONE))
    {
        for(schema_iterator = 0; schema_iterator < MAX_NUM_RESOURCESCHEMAS;  schema_iterator++ )
        {
            if((f_filter_to_schema_map[schema_iterator].schema_filter_mask) & (resourceschema_filter))
            {
                return_status = RP_OK;
                /* Get Resource Pool Schema from Resource Pool*/
                resourceschema = getResourceSchemaFromResPool(resourcepool, f_filter_to_schema_map[schema_iterator].resourceschema_id);
                if( resourceschema != NULL )
                {
                    return_status |= deleteAllResourcesFromResourceSchema(resourceschema, GET_RESOURCEPOOL_TYPE(resourcepool->resourcepool_handle));
                    if(return_status == RP_OK)
                    {
                        rp_change_summary.RP_ID = resourcepool->resourcepool_handle;
                        rp_change_summary.schema_id = resourceschema->resourceschema_id;
                        rp_change_summary.number_of_resources = 0;
                        rp_change_summary.RID_list = NULL;

                        notifyResourcePoolUpdate(resourcepool->resourcepool_handle, &rp_change_summary);

                        if(flush_resource_packs == TRUE)
                        {
                            return_status = deleteAllResourcesPacksFromSchema(resourceschema, GET_RESOURCEPOOL_TYPE(resourcepool->resourcepool_handle));
                        }
                    }
                }
                else
                {
                    RP_ERROR_DBG(("flushResourcePool -> Schema not found: resourceschema = %d", resourceschema));
                }
            }
        }
    }

    return return_status;
}


/*************************************************************
    GetUnique Resource Pool ID
*************************************************************/
static RESOURCE_POOL_HANDLE getUniqueResourcePoolID(_in_ RESOURCE_POOL_TYPE resourcepool_type,_in_ BOOLEAN sharable)
{
    RESOURCE_POOL_HANDLE new_handle = INVALID_RESOURCE_POOL_HANDLE;

    if(f_resourcepool_count != 0xFFFF)
    {
        SET_RESOURCEPOOL_ID(new_handle, ++f_resourcepool_count);
        SET_RESOURCEPOOL_TYPE(new_handle, resourcepool_type);
        SET_RESOURCEPOOL_SHARABLE_PROPERTY(new_handle, sharable);
    }

    return new_handle;
}


/*************************************************************
    Get Resource Pool from Resource Pool List
*************************************************************/
static RESOURCEPOOL* getResourcePool(_in_ RESOURCE_POOL_HANDLE resourcepool_handle)
{
    RESOURCEPOOL_LIST_ENTRY *resourcepool_list_iterator = f_resourcepool_list;
    RESOURCEPOOL* resourcepool = NULL;

    if(resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE)
    {
        for( resourcepool_list_iterator = f_resourcepool_list; resourcepool_list_iterator != NULL; resourcepool_list_iterator = resourcepool_list_iterator->next )
        {
            if( resourcepool_list_iterator->resourcepool.resourcepool_handle == resourcepool_handle )
            {
                resourcepool = &resourcepool_list_iterator->resourcepool;
                break;
            }
        }
    }

    return resourcepool;
}


/*************************************************************
    Get Resource Pool Schema from Resource Pool
*************************************************************/
static RESOURCE_SCHEMA *getResourceSchemaFromResPool( _in_ const RESOURCEPOOL *resourcepool,
                                                                                _in_ RESOURCE_SCHEMA_ID resourceschema_id)
{
    RESOURCE_SCHEMA* schema = NULL;

    if(resourceschema_id < MAX_NUM_RESOURCESCHEMAS)
    {
        /* Return the corresponding entry in the Schema List */
        schema = ((RESOURCE_SCHEMA*)&resourcepool->resource_schema[resourceschema_id]);
    }

    return schema;
}


/*************************************************************
    Register a Resource Pool Listener
*************************************************************/
static RP_STATUS registerResourcePoolUpdateListener(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                                _in_ RPChangeListener listener,
                                                _in_ RESOURCE_SCHEMA_FILTER schema_mask)
{
    RP_STATUS return_status = RP_ERROR;
    RESOURCEPOOL_LISTENER_LIST_ENTRY* new_rp_listener_list_entry = NULL;
    RESOURCEPOOL_LISTENER_LIST_ENTRY* rp_listener_list_iterator = NULL;

    if((listener != NULL) && (resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE))
    {
        new_rp_listener_list_entry = RESOURCEPOOL_MALLOC_STRUCT(RESOURCEPOOL_LISTENER_LIST_ENTRY);

        if(new_rp_listener_list_entry != NULL)
        {
            new_rp_listener_list_entry->resourcepool_listener = listener;
            new_rp_listener_list_entry->schema_mask = schema_mask;
            new_rp_listener_list_entry->resourcepool_handle = resourcepool_handle;
            new_rp_listener_list_entry->next = NULL;

            /* Add to RP Listener list*/
            if(f_resourcepool_listener_list == NULL)
            {
                /*RP Listener List Empty - Add as First Element */
                f_resourcepool_listener_list = new_rp_listener_list_entry;
                return_status = RP_OK;
            }
            else
            {
                /*Insert New element in RP Listener List */
                rp_listener_list_iterator = f_resourcepool_listener_list;

                while (rp_listener_list_iterator->next != NULL)
                {
                    if((rp_listener_list_iterator->resourcepool_handle == resourcepool_handle) &&
                        (rp_listener_list_iterator->resourcepool_listener == listener))
                    {
                        break;
                    }
                    rp_listener_list_iterator = rp_listener_list_iterator->next;
                }

                /*check if listener already exists*/
                if ((rp_listener_list_iterator->resourcepool_handle == resourcepool_handle) &&
                    (rp_listener_list_iterator->resourcepool_listener == listener))
                {
                    RESOURCEPOOL_FREE(new_rp_listener_list_entry);
                }
                else
                {
                    rp_listener_list_iterator->next = new_rp_listener_list_entry;
                    return_status = RP_OK;
                }
            }
        }
    }

    return return_status;
}


/*************************************************************
    Deregister a Resource Pool Listener
*************************************************************/
static RP_STATUS deregisterResourcePoolUpdateListener(_in_ RESOURCE_POOL_HANDLE resourcepool_handle,
                                                _in_ RPChangeListener listener)
{
    RP_STATUS return_status = RP_ERROR;
    RESOURCEPOOL_LISTENER_LIST_ENTRY *resourcepool_listener_list_entry = NULL;
    RESOURCEPOOL_LISTENER_LIST_ENTRY *prev_resourcepool_listener_list_entry = NULL;

    if((listener != NULL) && (resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE))
    {
        resourcepool_listener_list_entry = f_resourcepool_listener_list;

        while(resourcepool_listener_list_entry != NULL)
        {
            if((resourcepool_listener_list_entry->resourcepool_listener == listener) &&
                (resourcepool_listener_list_entry->resourcepool_handle == resourcepool_handle))
            {
                if (resourcepool_listener_list_entry == f_resourcepool_listener_list)
                {
                    /* reset the head */
                    f_resourcepool_listener_list = (RESOURCEPOOL_LISTENER_LIST_ENTRY*)resourcepool_listener_list_entry->next;
                }
                else
                {
                    /* link previous and next elements */
                    prev_resourcepool_listener_list_entry->next = resourcepool_listener_list_entry->next;
                }
                RESOURCEPOOL_FREE(resourcepool_listener_list_entry);
                return_status = RP_OK;
                break;
            }
            prev_resourcepool_listener_list_entry = resourcepool_listener_list_entry;
            resourcepool_listener_list_entry = (RESOURCEPOOL_LISTENER_LIST_ENTRY*)resourcepool_listener_list_entry->next;
        }
    }

    return return_status;

}


/*************************************************************
    Destroy Resource Pool Listners List
*************************************************************/
static void destroyResourcePoolUpdateListenerList(_in_ RESOURCE_POOL_HANDLE resourcepool_handle)
{
    RESOURCEPOOL_LISTENER_LIST_ENTRY* curr_resourcepool_listener_list_entry = f_resourcepool_listener_list;
    RESOURCEPOOL_LISTENER_LIST_ENTRY* next_resourcepool_listener_list_entry = NULL;

    while(curr_resourcepool_listener_list_entry != NULL)
    {
        next_resourcepool_listener_list_entry = curr_resourcepool_listener_list_entry->next;
        if(curr_resourcepool_listener_list_entry->resourcepool_handle == resourcepool_handle)
        {
            deregisterResourcePoolUpdateListener(resourcepool_handle,curr_resourcepool_listener_list_entry->resourcepool_listener);
        }
        curr_resourcepool_listener_list_entry = next_resourcepool_listener_list_entry;
    }
}


/*************************************************************
    Notify Resource Pool Update
*************************************************************/
static void notifyResourcePoolUpdate(_in_ RESOURCE_POOL_HANDLE resourcepool_handle, RP_CHANGE_SUMMARY* rp_change_summary)
{
    RESOURCEPOOL_LISTENER_LIST_ENTRY* rp_listener_list_iterator = NULL;
    RESOURCE_SCHEMA_FILTER schema_filter;

    rp_listener_list_iterator = f_resourcepool_listener_list;
    schema_filter = RESOURCEPOOL_GET_SCHEMA_MASK(rp_change_summary->schema_id);

    if(f_resource_change_count > 0)
    {
        f_resource_change_count = 0;
        APPMGRHandleLowMemory();
        while(rp_listener_list_iterator != NULL)
        {
            if((rp_listener_list_iterator->resourcepool_handle == resourcepool_handle) ||
                (rp_listener_list_iterator->resourcepool_handle == RESOURCE_POOL_HANDLE_ALL))
            {
                if(((rp_listener_list_iterator->schema_mask & schema_filter)== schema_filter)||
                ((rp_listener_list_iterator->schema_mask & schema_filter)== rp_listener_list_iterator->schema_mask))
                {
                    if(rp_listener_list_iterator->resourcepool_listener != NULL)
                    {
                        rp_listener_list_iterator->resourcepool_listener(rp_change_summary, NULL);
                    }
                }
            }
            rp_listener_list_iterator = rp_listener_list_iterator->next;
        }
    }
}


/**********************************************************
                    RESOURCE SCHEMA
***********************************************************/

/*************************************************************
    Delete all the Resources from Resource Pool schema list
*************************************************************/
static RP_STATUS deleteAllResourcesFromResourceSchema(_in_ RESOURCE_SCHEMA* resourceschema,
                                                            _in_     RESOURCE_POOL_TYPE resourcepool_type)
{
    RP_STATUS   return_value    =   RP_ERROR;
    RESOURCEMAP_ENTRY   * resource_map_entry_head = NULL;
    RESOURCEMAP_ENTRY   * resource_map_entry_temp = NULL;
    RESOURCE_PACK_LIST_ENTRY* resource_pack_list_entry = NULL;
    BOOLEAN is_external = FALSE;

    RP_ENTRY_DBG(("deleteAllResourcesFromResourceSchema "));

    if(resourceschema!=NULL)
    {
        return_value = RP_OK;
        resource_map_entry_head = resourceschema->resource_map;

        if(resourceschema->resourceschema_id == RESOURCE_SCHEMA_GIRGIT_FONT_DATA)
        {
            return_value = GIRGITFONTDATA_UnregisterFonts(resourceschema);
        }

        while(resource_map_entry_head != NULL)
        {
            resource_map_entry_temp = resource_map_entry_head->next;

            if(resourcepool_type == RESOURCE_POOL_TYPE_RESOURCES)
            {
                is_external = TRUE;
            }
            return_value |= deleteResourceMapEntry(resourceschema, resource_map_entry_head->resource_id,is_external);

            resource_map_entry_head = resource_map_entry_temp;
        }

        if(resourcepool_type == RESOURCE_POOL_TYPE_RESOURCE_PACKS)
        {
            resource_pack_list_entry = resourceschema->resource_pack_list;

            /* Make all Resource Packs UnParsed*/
            while(resource_pack_list_entry != NULL)
            {
                SET_RESOURCEPACK_PARSED_PROPERTY(resource_pack_list_entry->resource_pack.resource_pack_handle, FALSE);
                resource_pack_list_entry = resource_pack_list_entry->next;
            }
        }
    }

    RP_EXIT_DBG(("deleteAllResourcesFromResourceSchema "));

    return return_value;
}


/*************************************************************
    Delete all the Resources from Resource Pool schema list
*************************************************************/
static RP_STATUS deleteAllResourcesPacksFromSchema(_in_ RESOURCE_SCHEMA* resourceschema,
                                                        _in_     RESOURCE_POOL_TYPE resourcepool_type)
{
    RP_STATUS   return_value    =   RP_ERROR;
    RESOURCE_PACK_LIST_ENTRY    * resource_pack_entry_head = NULL;
    RESOURCE_PACK_LIST_ENTRY    * resource_pack_entry_next = NULL;

    RP_ENTRY_DBG(("deleteAllResourcesPacksFromSchema "));

    if((resourceschema!=NULL)&&
        (resourcepool_type == RESOURCE_POOL_TYPE_RESOURCE_PACKS))
    {
        return_value = RP_OK;
        resource_pack_entry_head = resourceschema->resource_pack_list;
        while(resource_pack_entry_head != NULL)
        {
            resource_pack_entry_next = resource_pack_entry_head->next;

            /* Delete resource pack*/
            return_value |= deleteResourcePack(resourceschema, resource_pack_entry_head->resource_pack.resource_pack_handle);

            resource_pack_entry_head = resource_pack_entry_next;
        }
    }

    RP_EXIT_DBG(("deleteAllResourcesPacksFromSchema "));

    return return_value;
}


/*************************************************************
    Get Resource from Resource Pool schema array
*************************************************************/
static RESOURCEMAP_ENTRY* getResourceFromResourceSchema( _in_ RESOURCE_SCHEMA *resource_schema,
                                                                    _in_ ULONG resource_id)
{
    RESOURCEMAP_ENTRY   *resource_map_iterator =    NULL;
    RESOURCEMAP_ENTRY* resource = NULL;

    if((resource_schema != NULL)&&
        (resource_schema->resource_map != NULL))
    {
        for(resource_map_iterator = resource_schema->resource_map; resource_map_iterator != NULL; resource_map_iterator = resource_map_iterator->next)
        {
            if(resource_map_iterator->resource_id == resource_id)
            {
                resource = resource_map_iterator;
                break;
            }
        }
    }

    return resource;
}

/*************************************************************
    Count the Resources in the supplied schema list
*************************************************************/
static ULONG getResourceCountInResourceSchema( _in_ RESOURCE_SCHEMA *resourcepool_schema)
{
    ULONG   resource_count  =   0;
    RESOURCEMAP_ENTRY   *resource_map_iterator = NULL;

    if(resourcepool_schema != NULL)
    {
        /* Loop through the resouce map & count number of resources present */
        for(resource_map_iterator = resourcepool_schema->resource_map; resource_map_iterator != NULL; resource_map_iterator = resource_map_iterator->next )
        {
            resource_count++;
        }
    }

    return resource_count;
}

static void getResourceCountIdList( _in_ RESOURCE_SCHEMA *resourcepool_schema,ULONG *resource_id_list)
{
    ULONG   resource_count  =   0;
    RESOURCEMAP_ENTRY   *resource_map_iterator = NULL;

    if(resourcepool_schema != NULL)
    {
        /* Loop through the resouce map & count number of resources present */
        for(resource_map_iterator = resourcepool_schema->resource_map; resource_map_iterator != NULL; resource_map_iterator = resource_map_iterator->next )
        {
            resource_id_list[resource_count++] = resource_map_iterator->resource_id;
        }
    }

}
#if 0

/*********************************************************************
    Summation of the size of Resources in the supplied schema list
*********************************************************************/
static ULONG getSizeOfResourceSchema(_in_ RESOURCE_SCHEMA *resourcepool_schema)
{
    ULONG   memory_count    =   0;
    RESOURCEMAP_ENTRY   *   resource_map_iterator = NULL;
    RESOURCE_PACK_LIST_ENTRY*   resource_pack_iterator = NULL;

    if(resourcepool_schema != NULL)
    {
        memory_count = sizeof(resourcepool_schema);

        /* Loop through the resouce map & count memory consumed by all resources present */
        for(resource_map_iterator = resourcepool_schema->resource_map; resource_map_iterator != NULL; resource_map_iterator = resource_map_iterator->next )
        {
            memory_count += (sizeof(resource_map_iterator) + resource_map_iterator->size);
        }

        /* Loop through the resouce packs & count memory consumed by all resource packs present */
        for(resource_pack_iterator = resourcepool_schema->resource_pack_list; resource_pack_iterator != NULL; resource_pack_iterator = resource_pack_iterator->next )
        {
            memory_count += (sizeof(resource_pack_iterator) + sizeof(resource_pack_iterator->resource_pack)  + resource_pack_iterator->resource_pack.size);
        }
    }

    return memory_count;
}
#endif


/**********************************************************
                    RESOURCE PACK
***********************************************************/

/*********************************************************************
    Create a New Resource Pack
    Returns : Resource Pack Handle
*********************************************************************/
static RP_STATUS createResourcePack(_in_ RESOURCE_SCHEMA* resourceschema,
                                    _in_ UBYTE* resource_file_data,
                                    _in_ ULONG file_data_size,
                                    _in_ RESOURCE_PACK_SOURCE data_source,
                                    _out_ RESOURCE_PACK_HANDLE* resource_pack_handle)
{
    RP_STATUS status = RP_ERROR;
    RESOURCE_PACK_LIST_ENTRY    *new_resource_pack_entry    =   NULL;
    RESOURCE_PACK_LIST_ENTRY    *resource_pack_iterator =  NULL;

    RP_ENTRY_DBG(("createResourcePack "));

    if((resourceschema != NULL) &&
        (resource_file_data != NULL)&&
        (file_data_size > 0))
    {
        *resource_pack_handle    = INVALID_RESOURCE_PACK_HANDLE;

        /*Allocate memory for new Resource Pack Element*/
        new_resource_pack_entry = RESOURCEPOOL_MALLOC_STRUCT(RESOURCE_PACK_LIST_ENTRY);
        if(new_resource_pack_entry != NULL)
        {
            new_resource_pack_entry->next = NULL;
            new_resource_pack_entry->resource_pack.resource_file_data = resource_file_data;
                /*Copy the resource file data to resource pack*/

            new_resource_pack_entry->resource_pack.size = file_data_size;
            new_resource_pack_entry->resource_pack.resource_pack_handle = getUniqueResourcePackHandle(resourceschema->resourceschema_id);
            new_resource_pack_entry->resource_pack.data_source = data_source;

            /* Add to resource pack list*/
            if(resourceschema->resource_pack_list == NULL)
            {
                /*Resource Pack List Empty - Add as First Element */
                resourceschema->resource_pack_list = new_resource_pack_entry;
                *resource_pack_handle = new_resource_pack_entry->resource_pack.resource_pack_handle;
            }
            else
            {
                /*Insert New element in Resource Pack List*/
                resource_pack_iterator = resourceschema->resource_pack_list;
                while(resource_pack_iterator->next != NULL)
                {
                    resource_pack_iterator = resource_pack_iterator->next;
                }
                resource_pack_iterator->next = new_resource_pack_entry;
                *resource_pack_handle = new_resource_pack_entry->resource_pack.resource_pack_handle;
            }
            status = RP_OK;            
        }
    }

    RP_EXIT_DBG(("createResourcePack "));

    return status;
}


/*********************************************************************
    Delete a Resource Pack
*********************************************************************/
static RP_STATUS deleteResourcePack(RESOURCE_SCHEMA* resourceschema, RESOURCE_PACK_HANDLE resource_pack_handle)
{
    RP_STATUS   return_value    =   RP_ERROR;
    RESOURCE_PACK_LIST_ENTRY    * resource_pack_entry_prev = NULL;
    RESOURCE_PACK_LIST_ENTRY    * resource_pack_entry_iterator = NULL;
    BOOLEAN is_found = FALSE;

    RP_ENTRY_DBG(("deleteResourcePack "));

    if((resourceschema!=NULL)&&
        (resourceschema->resource_pack_list != NULL))
    {
        resource_pack_entry_iterator = resourceschema->resource_pack_list;
        resource_pack_entry_prev = resourceschema->resource_pack_list;

        /* Search for a match & update the list */
        while(resource_pack_entry_iterator != NULL)
        {
            if(isSameResourcePackHandle(resource_pack_entry_iterator->resource_pack.resource_pack_handle,resource_pack_handle))
            {
                if(GET_RESOURCEPACK_PARSED_PROPERTY(resource_pack_entry_iterator->resource_pack.resource_pack_handle) == FALSE)
                {
                    /* If the First Node */
                    if(resource_pack_entry_iterator == resourceschema->resource_pack_list)
                    {
                        /*update the new head*/
                        resourceschema->resource_pack_list = resourceschema->resource_pack_list->next;
                    }
                    else
                    {
                        resource_pack_entry_prev->next = resource_pack_entry_iterator->next;
                    }
                    is_found = TRUE;
                    break;
                }
            }
            resource_pack_entry_prev = resource_pack_entry_iterator;
            resource_pack_entry_iterator = resource_pack_entry_iterator->next;
        }

        if((is_found) && (resource_pack_entry_iterator != NULL))
        {
            if(resource_pack_entry_iterator->resource_pack.data_source == RP_SOURCE_FLASH)
            {
                /* NO need to Free FLASH data */
                resource_pack_entry_iterator->resource_pack.resource_file_data = NULL;
            }
            else
            {
                RESOURCEPOOL_FREE(resource_pack_entry_iterator->resource_pack.resource_file_data);
            }
            RESOURCEPOOL_FREE(resource_pack_entry_iterator);
            return_value = RP_OK;
        }
        else
        {
            RP_ERROR_DBG(("deleteResourcePack -> Invalid Resource Pack Handle"));
        }
    }

    RP_EXIT_DBG(("deleteResourcePack "));

    return return_value;

}


/*************************************************************
    Extract Resources From Resource Pack and add them to Resource Pool
*************************************************************/
static RP_STATUS extractResourcesFromResourcePack(_in_ RESOURCE_SCHEMA* resourceschema, RESOURCE_PACK_HANDLE resource_pack_handle)
{
    RP_STATUS return_status    = RP_ERROR;
    RESOURCE_PACK_LIST_ENTRY *resource_pack_iterator = NULL;

    if((resourceschema != NULL)&&
        (resource_pack_handle != INVALID_RESOURCE_PACK_HANDLE))
    {
        resource_pack_iterator = resourceschema->resource_pack_list;
        while(resource_pack_iterator != NULL)
        {
            if(isSameResourcePackHandle(resource_pack_iterator->resource_pack.resource_pack_handle, resource_pack_handle))
            {
                return_status = GIRGITRESOURCEPACK_ParseGirgitResourceContent(resource_pack_iterator->resource_pack.resource_file_data,
                                                                                resource_pack_iterator->resource_pack.size,
                                                                                resourceschema);
                if(return_status == RP_OK)
                {
                    SET_RESOURCEPACK_PARSED_PROPERTY(resource_pack_iterator->resource_pack.resource_pack_handle, TRUE);
                }
                break;
            }
            resource_pack_iterator = resource_pack_iterator->next;
        }
    }

    return return_status;
}


/*************************************************************
    Get Data From Resource Pack
*************************************************************/
static RP_STATUS getDataFromResourcePack(_in_ RESOURCE_SCHEMA* resourceschema,
                                            _in_ RESOURCE_PACK_HANDLE resource_pack_handle,
                                            _out_ UBYTE** data,
                                            _out_ ULONG* size)
{
    RP_STATUS return_status    = RP_ERROR;
    RESOURCE_PACK_LIST_ENTRY *resource_pack_iterator = NULL;

    if((resourceschema != NULL)&&
        (resource_pack_handle != INVALID_RESOURCE_PACK_HANDLE))
    {
        resource_pack_iterator = resourceschema->resource_pack_list;
        while(resource_pack_iterator != NULL)
        {
            if(isSameResourcePackHandle(resource_pack_iterator->resource_pack.resource_pack_handle,resource_pack_handle))
            {
                *data = resource_pack_iterator->resource_pack.resource_file_data;
                *size = resource_pack_iterator->resource_pack.size;
                return_status = RP_OK;
                break;
            }
            resource_pack_iterator = resource_pack_iterator->next;
        }
    }

    return return_status;
}


/*************************************************************
    GetUnique Resource Pack ID
*************************************************************/
static RESOURCE_PACK_HANDLE getUniqueResourcePackHandle(RESOURCE_SCHEMA_ID schema_id)
{
    ULONG new_resource_pack_handle = INVALID_RESOURCE_PACK_HANDLE;

    if(f_resourcepack_count != 0xFFFF)
    {
        SET_RESOURCEPACK_ID(new_resource_pack_handle, ++f_resourcepack_count);
        SET_RESOURCEPACK_SCHEMA_ID(new_resource_pack_handle, schema_id);
        SET_RESOURCEPACK_PARSED_PROPERTY(new_resource_pack_handle, FALSE);
    }

    return new_resource_pack_handle;
}


/*************************************************************
    Check if Resource Pack Handles are same
*************************************************************/
static BOOLEAN isSameResourcePackHandle(RESOURCE_PACK_HANDLE handle_1, RESOURCE_PACK_HANDLE handle_2)
{
    BOOLEAN is_same = FALSE;

    if(GET_RESOURCEPACK_ID(handle_1) == GET_RESOURCEPACK_ID(handle_2))
    {
        is_same = TRUE;
    }

    return is_same;
}


/**********************************************************
                    RESOURCE MAP
***********************************************************/

/*********************************************************************
    Add New Resource To Resource Map
*********************************************************************/
static RP_STATUS addNewResourceMapEntry( _in_ RESOURCE_SCHEMA* resourceschema,
                               _in_ ULONG resource_id,
                               _in_ ULONG size,
                               _in_ UBYTE* resource_data,
                               _in_ BOOLEAN is_external)
{
    RP_STATUS return_status    = RP_ERROR;
    RESOURCEMAP_ENTRY       *new_resource_map_entry =   NULL;
    RESOURCEMAP_ENTRY       *map_iterator =  NULL;
    UBYTE* new_resource_data = NULL;

    RP_ENTRY_DBG(("addNewResourceMapEntry "));

    if((resource_id < INVALID_RESOURCE_ID) &&
        (resource_data != NULL) &&
        (size > 0))
    {
        /*Allocate memory for new Resource Element*/
        new_resource_map_entry = RESOURCEPOOL_MALLOC_STRUCT(RESOURCEMAP_ENTRY);
        if(new_resource_map_entry != NULL)
        {
            /*Allocate memory and Copy the resource data to resource pool in case of an external resource*/
            if(is_external)
            {
                new_resource_data = (UBYTE*)RESOURCEPOOL_MALLOC(size);
                if(new_resource_data != NULL)
                {
                    memcpy((void*)new_resource_data, (void*)resource_data, size);
                    resource_data = new_resource_data;
                }
                else
                {
                    resource_data = NULL;
                }
            }

            if(resource_data != NULL)
            {
                new_resource_map_entry->resource_id = resource_id;
                new_resource_map_entry->size = size;
                new_resource_map_entry->resource = resource_data;
                new_resource_map_entry->next = NULL;

                /*Update resource Map*/
                if(resourceschema->resource_map == NULL)
                {
                    /*Resource Map Empty - Add as First Element */
                    resourceschema->resource_map = new_resource_map_entry;
                    resourceschema->num_of_resources = 0;
                }
                else
                {
                    /*Insert New element in Resource Map*/
                    map_iterator = resourceschema->resource_map;
                    while(map_iterator->next != NULL)
                    {
                        map_iterator = map_iterator->next;
                    }
                    map_iterator->next = new_resource_map_entry;
                }
                resourceschema->num_of_resources++;
                return_status = RP_OK;
            }
        }
    }

    RP_DBG(("addNewResourceMapEntry -> resource_id = %ld Size = %d", resource_id, size));

    RP_EXIT_DBG(("addNewResourceMapEntry "));

    return return_status;
}


/*********************************************************************
    Update Resource To Resource Map
*********************************************************************/
static RP_STATUS updateResourceMapEntry( _in_ RESOURCE_SCHEMA* resourceschema,
                                                       _in_ RESOURCEMAP_ENTRY* resource_map_entry,
                                                       _in_ ULONG size,
                                                       _in_ UBYTE* resource_data,
                                                       _in_ BOOLEAN is_external)
{
    RP_STATUS return_status    = RP_ERROR;
    UBYTE* new_resource_data = NULL;
    BOOLEAN is_update = TRUE;

    RP_ENTRY_DBG(("updateResourceMapEntry "));

    if((resourceschema != NULL) &&
        (resource_map_entry != NULL)&&
        (size > 0)&&
        (resource_data != NULL))
    {
        /*Allocate new memory and Copy the resource data to resource pool in case of an external resource*/
        if(is_external)
        {
            new_resource_data = (UBYTE*)RESOURCEPOOL_MALLOC(size);
            if(new_resource_data != NULL)
            {
                memcpy((void*)new_resource_data, (void*)resource_data, size);
                resource_data = new_resource_data;

                /*Free the memory allocated for previous data*/
                RESOURCEPOOL_FREE(resource_map_entry->resource);
            }
            else
            {
                resource_data = NULL;
            }
        }

        if(resource_data != NULL)
        {
            if(resourceschema->resourceschema_id == RESOURCE_SCHEMA_GIRGIT_IMAGE)
            {
                if(resourceschema->syntax_version >= IMAGE_RESOURCE_SYNTAX_VERSION_MIRROR_TYPE)
                {
                    is_update = FALSE;
                    /*Update the image only if mirror type matches with existing image mirror type OR currently set mirror type*/
                    if((GIRGITMANAGER_GetImageMirrorType() == resource_data[IMAGE_RESOURCE_DATA_OFFSET_MIRROR_TYPE]) ||
                        (resource_map_entry->resource[IMAGE_RESOURCE_DATA_OFFSET_MIRROR_TYPE] == resource_data[IMAGE_RESOURCE_DATA_OFFSET_MIRROR_TYPE]))
                    {
                        is_update = TRUE;
                    }
                }
            }

            if(is_update == TRUE)
            {
                resource_map_entry->size = size;
                resource_map_entry->resource = resource_data;
                f_resource_change_count++;
            }
            return_status = RP_OK;
        }
    }

    RP_EXIT_DBG(("updateResourceMapEntry "));

    return return_status;
}


/*********************************************************************
    Delete Resource Map Entry
*********************************************************************/
static RP_STATUS deleteResourceMapEntry( _in_ RESOURCE_SCHEMA* resourceschema,
                                                    _in_ ULONG resource_id,
                                                    _in_ BOOLEAN is_external)
{
    RP_STATUS   return_value    =   RP_ERROR;
    RESOURCEMAP_ENTRY   * resource_map_entry_prev = NULL;
    RESOURCEMAP_ENTRY   * resource_map_entry_iterator = NULL;
    BOOLEAN is_found = FALSE;

    RP_ENTRY_DBG(("deleteResourceMapEntry "));

    if((resourceschema!=NULL)&&
        (resourceschema->resource_map != NULL))
    {
        /* Search for a match & update the list */
        resource_map_entry_iterator = resourceschema->resource_map;
        resource_map_entry_prev = resourceschema->resource_map;

        while (resource_map_entry_iterator != NULL)
        {
            if(resource_map_entry_iterator->resource_id == resource_id)
            {
                /* If the First Node */
                if (resource_map_entry_iterator == resourceschema->resource_map)
                {
                    /*Update the new head*/
                    resourceschema->resource_map = resource_map_entry_iterator->next;
                }
                else
                {
                    resource_map_entry_prev->next = resource_map_entry_iterator->next;
                }
                is_found = TRUE;
                break;
            }
            resource_map_entry_prev = resource_map_entry_iterator;
            resource_map_entry_iterator = resource_map_entry_iterator->next;
        }

        if(is_found)
        {
            /*If External resource - Deallocate the memory reserved for resource data*/
            if((is_external) && (resource_map_entry_iterator != NULL))
            {
                RESOURCEPOOL_FREE(resource_map_entry_iterator->resource);
            }

            RESOURCEPOOL_FREE(resource_map_entry_iterator);
            resourceschema->num_of_resources--;
            f_resource_change_count++;
            return_value = RP_OK;
        }
        else
        {
            RP_ERROR_DBG(("deleteResourceMapEntry -> Invalid Resource ID"));
        }
    }

    RP_EXIT_DBG(("deleteResourceMapEntry "));

    return return_value;
}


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
                                                               _in_ BOOLEAN is_external)
{
    RP_STATUS return_status    = RP_ERROR;
    RESOURCEMAP_ENTRY* resource_map_entry = NULL;

    RP_ENTRY_DBG(("RESOURCEPOOL_AddResourceToResourceSchema "));

    if((resource_id < INVALID_RESOURCE_ID) &&
        (resource_data != NULL))
    {
        /* Get Resource from Resource Pool schema array */
        resource_map_entry = getResourceFromResourceSchema(resourceschema, resource_id);
        if(resource_map_entry != NULL)
        {
            return_status = updateResourceMapEntry(resourceschema,resource_map_entry, size, resource_data, is_external);
        }
        else
        {
            return_status = addNewResourceMapEntry(resourceschema, resource_id, size, resource_data, is_external);
        }
        RP_DBG(("RESOURCEPOOL_AddResourceToResourceSchema :: schema_id = %d \t resource_id = %d \t return_status = %d",
            resourceschema->resourceschema_id,resource_id,return_status));
    }

    RP_EXIT_DBG(("RESOURCEPOOL_AddResourceToResourceSchema "));

    return return_status;
}


/*************************************************************
    Delete Resource from Resource Pool schema list
*************************************************************/
RP_STATUS RESOURCEPOOL_DeleteResourceFromResourceSchema(_in_ RESOURCE_SCHEMA *resourceschema,
                                                                _in_ ULONG resource_id,
                                                                _in_ BOOLEAN is_external)
{
    RP_STATUS return_status    = RP_ERROR;

    RP_ENTRY_DBG(("RESOURCEPOOL_DeleteResourceFromResourceSchema "));

    if((resource_id < INVALID_RESOURCE_ID) &&
        (resourceschema != NULL))
    {
        return_status = deleteResourceMapEntry(resourceschema, resource_id, is_external);
        RP_DBG(("RESOURCEPOOL_DeleteResourceFromResourceSchema :: schema_id = %d \t resource_id = %d \t return_status = %d",
            resourceschema->resourceschema_id,resource_id,return_status));
    }

    RP_EXIT_DBG(("RESOURCEPOOL_DeleteResourceFromResourceSchema "));

    return return_status;
}


/*************************************************************************/
/*                                  External Functions exposed                                  */
/*************************************************************************/

/*********************************************************************
    Creates a ResourcePool
*********************************************************************/
RP_STATUS
RPAPICreateResourcePool(_in_ RESOURCE_POOL_TYPE resourcepool_type, _out_ RESOURCE_POOL_HANDLE *resourcepool_handle)
{
    RESOURCE_POOL_HANDLE   resourcepool_id         = INVALID_RESOURCE_POOL_HANDLE;
    RP_STATUS  return_status           = RP_ERROR;

    RP_ENTRY_DBG(("RPAPICreateResourcePool "));

    APPDebugRegisterCompXDebug("ResourcePool",&g_respool_comp_id);

    /* Create a resource pool with sharable option as false */
    resourcepool_id  = createResourcePool(resourcepool_type, FALSE);

    RP_DBG(("RPAPICreateResourcePool -> ResourcePoolID = %ld", resourcepool_id));

    /* update the resourcepool handle */
    if(resourcepool_id != INVALID_RESOURCE_POOL_HANDLE)
    {
        *resourcepool_handle = resourcepool_id ;
        return_status = RP_OK;
    }

    RP_EXIT_DBG(("RPAPICreateResourcePool "));

    return return_status;
}


RP_STATUS
RPAPIRegisterResourcePoolUpdateListener(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle, _in_ RPChangeListener listener, _in_ RESOURCE_SCHEMA_FILTER schema_mask)
{
    RP_STATUS          return_status           =   RP_ERROR;

    RP_ENTRY_DBG(("RPAPIRegisterResourcePoolUpdateListener "));

    if((listener != NULL) && (resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE))
    {
        return_status =  registerResourcePoolUpdateListener(resourcepool_handle,listener,schema_mask);
    }

    RP_EXIT_DBG(("RPAPIRegisterResourcePoolUpdateListener "));

    return return_status;
}


RP_STATUS
RPAPIDeregisterResourcePoolUpdateListener(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle, _in_ RPChangeListener listener)
{
    RP_STATUS          return_status           =   RP_ERROR;

    RP_ENTRY_DBG(("RPAPIDeregisterResourcePoolUpdateListener "));

    if((listener != NULL) && (resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE))
    {
        return_status =  deregisterResourcePoolUpdateListener(resourcepool_handle,listener);
    }

    RP_EXIT_DBG(("RPAPIDeregisterResourcePoolUpdateListener "));

    return return_status;
}


/*********************************************************************
    Create a Resource Pack
*********************************************************************/
RP_STATUS
RPAPICreateResourcePack(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                    _in_ RESOURCE_SCHEMA_ID     resourceschema_id,
                                    _in_ UBYTE*     resource_file_data,
                                    _in_ ULONG  file_data_size,
                                    _in_ RESOURCE_PACK_SOURCE data_source,
                                    _out_ RESOURCE_PACK_HANDLE* resource_pack_handle)
{
    RP_STATUS          return_status           =   RP_ERROR;
    RESOURCEPOOL   *resourcepool           =   NULL;
    RESOURCE_SCHEMA *resourceschema    =   NULL;

    RP_ENTRY_DBG(("RPAPICreateResourcePack "));

    /* Validate the parameters */
    if((resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE)&&
        (resourceschema_id < MAX_NUM_RESOURCESCHEMAS) &&
        (resource_file_data != NULL) &&
        (resource_pack_handle != NULL))
    {
        /*Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);
        if((resourcepool != NULL)&&
            (GET_RESOURCEPOOL_TYPE(resourcepool->resourcepool_handle) == RESOURCE_POOL_TYPE_RESOURCE_PACKS))
        {
            /* Get Resource Pool Schema from Resource Pool */
            resourceschema = getResourceSchemaFromResPool(resourcepool, resourceschema_id);
            if(resourceschema != NULL)
            {
                /* Create Resource Pack  */
                return_status = createResourcePack(resourceschema, resource_file_data, file_data_size, data_source,resource_pack_handle);
            }
            else /* Invalid Schema */
            {
                RP_ERROR_DBG(("RPAPICreateResourcePack -> Invalid Schema"));
            }
        }
        else /* Invalid Resource Pool */
        {
            RP_ERROR_DBG(("RPAPICreateResourcePack -> Invalid Resource Pool"));
        }
    }
    else
    {
        RP_ERROR_DBG(("RPAPICreateResourcePack -> Parameter validation FAILED : \
                        ResourcePoolID = %ld, ResourceSchemaID = %ld, resource_file_data = %ld",
                        resourcepool_handle, resourceschema_id, resource_file_data));
    }

    RP_EXIT_DBG(("RPAPICreateResourcePack "));

    return return_status;
}


/*******************************************************************************
    Extracts and adds resources from the resource pack to the corresponding resource map
*******************************************************************************/
RP_STATUS
RPAPIAddResourcePackList(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                  _in_ RESOURCE_SCHEMA_ID resourceschema_id,
                            _in_ RESOURCE_PACK_HANDLE *resource_pack_handle_list,
                            _in_ USHORT num_of_resource_packs)
{
    RP_STATUS return_status =  RP_ERROR;
    RESOURCEPOOL   *resourcepool =   NULL;
    RESOURCE_SCHEMA *resourceschema    =   NULL;
    RP_CHANGE_SUMMARY rp_change_summary ={0};
    USHORT resource_pack_index = 0;

    /* Validate the parameters */
    if((resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE) && (resourceschema_id < MAX_NUM_RESOURCESCHEMAS) &&
        (resource_pack_handle_list != NULL) && (num_of_resource_packs > 0))
    {
        /*Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);
        if((resourcepool != NULL)&&
            (GET_RESOURCEPOOL_TYPE(resourcepool->resourcepool_handle) == RESOURCE_POOL_TYPE_RESOURCE_PACKS))
        {
            resourceschema = getResourceSchemaFromResPool(resourcepool, resourceschema_id);
            if(resourceschema != NULL)
            {
                do  /* Extract Resource Pack  */
                {
                    return_status = extractResourcesFromResourcePack(resourceschema, resource_pack_handle_list[resource_pack_index++]);
                }while((return_status == RP_OK) && (resource_pack_index < num_of_resource_packs));

                if(return_status == RP_OK)
                {
                    rp_change_summary.RP_ID = resourcepool->resourcepool_handle;
                    rp_change_summary.schema_id = resourceschema_id;
                    rp_change_summary.number_of_resources = 0;
                    rp_change_summary.RID_list = NULL;

                    notifyResourcePoolUpdate(resourcepool->resourcepool_handle, &rp_change_summary);
                }
                else
                {
                    RP_ERROR_DBG(("RPAPIAddResourcePackList -> extractResourcesFromResourcePack Failed"));
                }
            }
            else /* Invalid Schema */
            {
                RP_ERROR_DBG(("RPAPIAddResourcePackList -> Invalid Schema"));
            }
        }
        else
        {
            RP_ERROR_DBG(("RPAPIAddResourcePackList -> Invalid Resource Pool"));
        }
    }
    return return_status;
}

RP_STATUS
RPAPIAddResourcePack(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                            _in_ RESOURCE_PACK_HANDLE resource_pack_handle)
{
    RP_STATUS          return_status           =   RP_ERROR;
    RESOURCEPOOL   *resourcepool           =   NULL;
    RESOURCE_SCHEMA *resourceschema    =   NULL;
    RESOURCE_SCHEMA_ID resourceschema_id = RESOURCE_SCHEMA_INVALID;
    RP_CHANGE_SUMMARY rp_change_summary ={0};

    RP_ENTRY_DBG(("RPAPIAddResourcePack "));

    /* Validate the parameters */
    if((resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE)&&
        (resource_pack_handle != INVALID_RESOURCE_PACK_HANDLE))
    {
        /*Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);
        if((resourcepool != NULL)&&
            (GET_RESOURCEPOOL_TYPE(resourcepool->resourcepool_handle) == RESOURCE_POOL_TYPE_RESOURCE_PACKS))
        {
            /*Fetch schema ID from Resource Pack Handle*/
            resourceschema_id = GET_RESOURCEPACK_SCHEMA_ID(resource_pack_handle);

            /* Get Resource Pool Schema from Resource Pool */
            resourceschema = getResourceSchemaFromResPool(resourcepool, resourceschema_id);
            if(resourceschema != NULL)
            {
                /* Extract Resource Pack  */
                return_status = extractResourcesFromResourcePack(resourceschema, resource_pack_handle);
                if(return_status == RP_OK)
                {
                    rp_change_summary.RP_ID = resourcepool->resourcepool_handle;
                    rp_change_summary.schema_id = resourceschema_id;
                    rp_change_summary.number_of_resources = 0;
                    rp_change_summary.RID_list = NULL;

                    notifyResourcePoolUpdate(resourcepool->resourcepool_handle, &rp_change_summary);
                }
            }
            else /* Invalid Schema */
            {
                RP_ERROR_DBG(("RPAPIAddResourcePack -> Invalid Schema"));
            }
        }
        else
        {
            RP_ERROR_DBG(("RPAPIAddResourcePack -> Invalid Resource Pool"));
        }
    }
    else
    {
        RP_ERROR_DBG(("RPAPIAddResourcePack -> Parameter validation FAILED : \
                        ResourcePoolID = %ld,  ResourceSchemaID = %d, resource_pack_handle = %ld",
                        resourcepool_handle,  resourceschema_id, resource_pack_handle));
    }

    RP_EXIT_DBG(("RPAPIAddResourcePack "));

    return return_status;
}


/*******************************************************************************
    Get data from resource pack
*******************************************************************************/
RP_STATUS
RPAPIGetDataFromResourcePack(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                            _in_ RESOURCE_PACK_HANDLE resource_pack_handle,
                            _out_ UBYTE** data,
                            _out_ ULONG* size)
{
    RP_STATUS          return_status           =   RP_ERROR;
    RESOURCEPOOL   *resourcepool           =   NULL;
    RESOURCE_SCHEMA *resourceschema    =   NULL;
    RESOURCE_SCHEMA_ID resourceschema_id = RESOURCE_SCHEMA_INVALID;

    RP_ENTRY_DBG(("RPAPIGetDataFromResourcePack "));

    /* Validate the parameters */
    if((resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE)&&
        (resource_pack_handle != INVALID_RESOURCE_PACK_HANDLE))
    {
        /*Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);
        if((resourcepool != NULL)&&
            (GET_RESOURCEPOOL_TYPE(resourcepool->resourcepool_handle) == RESOURCE_POOL_TYPE_RESOURCE_PACKS))
        {
            /*Fetch schema ID from Resource Pack Handle*/
            resourceschema_id = GET_RESOURCEPACK_SCHEMA_ID(resource_pack_handle);

            /* Get Resource Pool Schema from Resource Pool */
            resourceschema = getResourceSchemaFromResPool(resourcepool, resourceschema_id);
            if(resourceschema != NULL)
            {
                /* Get data Resource Pack  */
                return_status = getDataFromResourcePack(resourceschema, resource_pack_handle, data, size);
            }
            else /* Invalid Schema */
            {
                RP_ERROR_DBG(("RPAPIGetDataFromResourcePack -> Invalid Schema"));
            }
        }
        else
        {
            RP_ERROR_DBG(("RPAPIGetDataFromResourcePack -> Invalid Resource Pool"));
        }
    }
    else
    {
        RP_ERROR_DBG(("RPAPIGetDataFromResourcePack -> Parameter validation FAILED : \
                        ResourcePoolID = %ld,  ResourceSchemaID = %d, resource_pack_handle = %ld",
                        resourcepool_handle,  resourceschema_id, resource_pack_handle));
    }

    RP_EXIT_DBG(("RPAPIGetDataFromResourcePack "));

    return return_status;
}


/*********************************************************************
    Destroys the resource Pack
*********************************************************************/
RP_STATUS
RPAPIDestroyResourcePack(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                    _in_ RESOURCE_PACK_HANDLE resource_pack_handle)
{
    RP_STATUS          return_status           =   RP_ERROR;
    RESOURCEPOOL   *resourcepool           =   NULL;
    RESOURCE_SCHEMA *resourceschema    =   NULL;
    RESOURCE_SCHEMA_ID resourceschema_id = RESOURCE_SCHEMA_INVALID;

    RP_ENTRY_DBG(("RPAPIDestroyResourcePack "));

    /* Validate the parameters */
    if((resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE)&&
        (resource_pack_handle != INVALID_RESOURCE_PACK_HANDLE))
    {
        /*Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);
        if((resourcepool != NULL)&&
            (GET_RESOURCEPOOL_TYPE(resourcepool->resourcepool_handle) == RESOURCE_POOL_TYPE_RESOURCE_PACKS))
        {
            /*Fetch schema ID from Resource Pack Handle*/
            resourceschema_id = GET_RESOURCEPACK_SCHEMA_ID(resource_pack_handle);

            /* Get Resource Pool Schema from Resource Pool */
            resourceschema = getResourceSchemaFromResPool(resourcepool, resourceschema_id);
            if(resourceschema != NULL)
            {
                /* Destroy Resource Pack  */
                return_status = deleteResourcePack(resourceschema, resource_pack_handle);
            }
            else /* Invalid Schema */
            {
                RP_ERROR_DBG(("RPAPIDestroyResourcePack -> Invalid Schema"));
            }
        }
        else
        {
            RP_ERROR_DBG(("RPAPIDestroyResourcePack -> Invalid Resource Pool"));
        }
    }
    else
    {
        RP_ERROR_DBG(("RPAPIDestroyResourcePack -> Parameter validation FAILED : ResourcePoolID = %ld,  ResourceSchemaID = %d, resource_pack_handle = %ld",
                        resourcepool_handle,  resourceschema_id, resource_pack_handle));
    }

    RP_EXIT_DBG(("RPAPIDestroyResourcePack "));

    return return_status;
}


/*********************************************************************
    Adds the resource to the ResourcePool.
    No duplicates of ResourceIDs are allowed.
*********************************************************************/
RP_STATUS
RPAPIAddResource(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                        _in_ RESOURCE_SCHEMA_ID  resourceschema_id,
                        _in_ ULONG  resource_id,
                        _in_ ULONG  size,
                        _in_ UBYTE *resource_data)
{
    RP_STATUS          return_status           =   RP_ERROR;
    RESOURCEPOOL   *resourcepool           =   NULL;
    RESOURCE_SCHEMA *resourceschema    =   NULL;
    RP_CHANGE_SUMMARY rp_change_summary = {0};

    RP_ENTRY_DBG(("RPAPIAddResource "));

    /* Validate the parameters */
    if((resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE)&&
        (resourceschema_id < MAX_NUM_RESOURCESCHEMAS) &&
        (resource_id < INVALID_RESOURCE_ID) &&
        (resource_data != NULL))
    {
        /*Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);
        if((resourcepool != NULL)&&
            (GET_RESOURCEPOOL_TYPE(resourcepool->resourcepool_handle) == RESOURCE_POOL_TYPE_RESOURCES))
        {
            /* Get Resource Pool Schema from Resource Pool */
            resourceschema = getResourceSchemaFromResPool(resourcepool, resourceschema_id);
            if(resourceschema != NULL)
            {
                /* Add External Resource to the Resource Schema  */
                return_status = RESOURCEPOOL_AddResourceToResourceSchema(resourceschema, resource_id, size, resource_data, TRUE);
                if(return_status == RP_OK)
                {
                    rp_change_summary.RP_ID = resourcepool->resourcepool_handle;
                    rp_change_summary.schema_id = resourceschema_id;
                    rp_change_summary.number_of_resources = 1;
                    rp_change_summary.RID_list = &resource_id;

                    notifyResourcePoolUpdate(resourcepool->resourcepool_handle, &rp_change_summary);
                }
            }
            else /* Invalid Schema */
            {
                RP_ERROR_DBG(("RPAPIAddResource -> Invalid Schema"));
            }
        }
        else
        {
            RP_ERROR_DBG(("RPAPIAddResource -> Invalid Resource Pool"));
        }
    }
    else
    {
        RP_ERROR_DBG(("RPAPIAddResource -> Parameter validation FAILED : \
                        ResourcePoolID = %ld, ResourceID = %ld, ResourceSchemaID = %d, ResourceData = 0x%x",
                        resourcepool_handle, resource_id, resourceschema_id, resource_data));
    }

    RP_EXIT_DBG(("RPAPIAddResource "));

    return return_status;
}


/*********************************************************************
    Remove the specified data from the ResourcePool
*********************************************************************/
RP_STATUS
RPAPIRemoveResource(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                            _in_ RESOURCE_SCHEMA_ID resourceschema_id,
                            _in_ ULONG resource_id)
{
    RP_STATUS          return_status           =   RP_ERROR;
    RESOURCEPOOL   *resourcepool           =   NULL;
    RESOURCE_SCHEMA *resourceschema    =   NULL;
    RP_CHANGE_SUMMARY rp_change_summary ={0};

    RP_ENTRY_DBG(("RPAPIRemoveResource "));

    /* Validate the parameters */
    if((resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE)&&
        (resourceschema_id < MAX_NUM_RESOURCESCHEMAS) &&
        (resource_id < INVALID_RESOURCE_ID))
    {
        /*Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);
        if((resourcepool != NULL)&&
            (GET_RESOURCEPOOL_TYPE(resourcepool->resourcepool_handle) == RESOURCE_POOL_TYPE_RESOURCES))
        {
            /* Get Resource Pool Schema from Resource Pool */
            resourceschema = getResourceSchemaFromResPool(resourcepool, resourceschema_id);
            if(resourceschema != NULL)
            {
                /* Remove External Resource from the Resource Schema  */
                return_status = RESOURCEPOOL_DeleteResourceFromResourceSchema(resourceschema, resource_id, TRUE);
                if(return_status == RP_OK)
                {
                    rp_change_summary.RP_ID = resourcepool->resourcepool_handle;
                    rp_change_summary.schema_id = resourceschema_id;
                    rp_change_summary.number_of_resources = 1;
                    rp_change_summary.RID_list = &resource_id;

                    notifyResourcePoolUpdate(resourcepool->resourcepool_handle, &rp_change_summary);
                }
            }
            else /* Invalid Schema */
            {
                RP_ERROR_DBG(("RPAPIRemoveResource -> Invalid Schema"));
            }
        }
        else
        {
            RP_ERROR_DBG(("RPAPIRemoveResource -> Invalid Resource Pool"));
        }
    }
    else
    {
        RP_ERROR_DBG(("RPAPIRemoveResource -> Parameter validation FAILED : ResourcePoolID = %ld, ResourceID = %ld, ResourceSchemaID = %d",
                        resourcepool_handle, resource_id, resourceschema_id));
    }

    RP_EXIT_DBG(("RPAPIRemoveResource "));

    return return_status;
}


/*********************************************************************
    Get the Resource data for the specified Resource
*********************************************************************/
RP_STATUS
RPAPIGetResource(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                        _in_ RESOURCE_SCHEMA_ID     resourceschema_id,
                                        _in_ ULONG  resource_id,
                                        _out_ RESOURCEDATA  *resource_data)
{
    RP_STATUS          return_status           =   RP_ERROR;
    RESOURCEPOOL    *resourcepool           =   NULL;
    RESOURCE_SCHEMA *resourceschema =   NULL;
    RESOURCEMAP_ENTRY*  resource_map_entry = NULL;

    RP_ENTRY_DBG(("RPAPIGetResource "));

    /*Check if the ResourcePool is available */
    resourcepool = getResourcePool(resourcepool_handle);

    RP_DBG(("RPAPIGetResource -> ResourcePoolID = %ld, ResourceID = %ld, ResourceSchemaID = %d, ResourcePool = 0x%x ",
                resourcepool_handle, resource_id, resourceschema_id, resourcepool));

    /* Validate the parameters */
    if( (resourcepool != NULL) &&
        (resourceschema_id < MAX_NUM_RESOURCESCHEMAS) &&
        (resource_id < INVALID_RESOURCE_ID)&&
        (resource_data != NULL))
    {
        /* Get Resource Pool Schema from Resource Pool */
        resourceschema = getResourceSchemaFromResPool(resourcepool, resourceschema_id);
        if( resourceschema != NULL )
        {
            /* Get Resource from Resource Pool schema array */
            resource_map_entry = getResourceFromResourceSchema(resourceschema, resource_id);

            /* If valid, pass the resource data back */
            if((resource_map_entry != NULL)&&
                (resource_map_entry->resource != NULL))
            {
                if(resourceschema->resourceschema_id == RESOURCE_SCHEMA_CUSTOM)
                {
                    resource_data->custom_resource.resource_data = resource_map_entry->resource;
                    resource_data->custom_resource.size = resource_map_entry->size;
                    return_status = RP_OK;
                }
                else if((resourceschema->resourceschema_id >= GIRGIT_SCHEMA_START_ID)&&
                    (resourceschema->resourceschema_id <= GIRGIT_SCHEMA_END_ID))
                {
                    return_status = GIRGITRESOURCE_GetResourceData(resourceschema,resource_map_entry,resource_data);
                }
            }
        }
        else
        {
            RP_ERROR_DBG(("RPAPIGetResource -> Schema not found : ResourceSchemaID = %d", resourceschema_id));
        }
    }
    else
    {
        RP_ERROR_DBG(("RPAPIGetResource -> Parameter validation FAILED : ResourcePoolID = %ld, ResourceID = %ld, ResourceSchemaID = %d, ResourcePool = 0x%x ",
                        resourcepool_handle, resource_id, resourceschema_id, resourcepool));
    }
	RP_DBG(("RPAPIGetResource status = %d",return_status));

    RP_EXIT_DBG(("RPAPIGetResource "));

    return return_status;
}


/*********************************************************************
    Get the palette info for specified resource pool ID
*********************************************************************/
RP_STATUS
RPAPIGetPalette(_in_ RESOURCE_POOL_HANDLE resourcepool_handle,
                   _out_ ULONG *resource_data,
                   _out_ ULONG *resource_length,
                   _out_ UBYTE *mode)
{
    RP_STATUS status = RP_ERROR;
    RESOURCEPOOL *resourcepool = NULL;
    RESOURCE_SCHEMA *resourceschema = NULL;
    RESOURCEMAP_ENTRY *resource_map_entry = NULL;
    RESOURCEDATA color_resource_data = {{0}};
    ULONG resource_index = 0;

    RP_ENTRY_DBG(("RPAPIGetPalette "));

    if((resource_data != NULL) && ((resource_length != NULL) && (*resource_length > 0)))
    {
        /*Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);

        RP_DBG(("RPAPIGetPalette -> ResourcePoolID = %ld, ResourcePool = 0x%x ", resourcepool_handle, resourcepool));

        if( resourcepool != NULL )
        {
            /* Get Resource Pool Schema from Resource Pool */
            resourceschema = getResourceSchemaFromResPool(resourcepool, RESOURCE_SCHEMA_GIRGIT_COLOR);
            if(resourceschema != NULL)
            {
                *mode = (UBYTE)(ULONG)resourceschema->extra_info;

                resource_map_entry = resourceschema->resource_map;

                /* Iterate through all the entries in the list  and get the resource data*/
                while((resource_map_entry != NULL) && (resource_map_entry->resource != NULL) &&
                    (resource_index < *resource_length))
                {
                    status = GIRGITRESOURCE_GetResourceData(resourceschema,resource_map_entry,&color_resource_data);
                    if(RP_OK == status)
                    {
                        /* Convert RGBA to ARGB */
                        resource_data[resource_index] = ((color_resource_data.color_girgit_resource.rgbx << 24) |
                                                         (color_resource_data.color_girgit_resource.rgbx >> 8));
                        resource_index += 1;
                        resource_map_entry = resource_map_entry->next;
                    }
                    else
                    {
                        break;
                    }
                }
               *resource_length = resource_index;
            }
        }
    }
    RP_EXIT_DBG(("RPAPIGetPalette "));
    return status;
}

/*********************************************************************
    Get the Raw Resource data for the specified Resource
*********************************************************************/
RP_STATUS
RPAPIGetResourceData(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                        _in_ RESOURCE_SCHEMA_ID     resourceschema_id,
                                        _in_ ULONG  resource_id,
                                        _in_ ULONG  offset,
                                        _out_ UBYTE  **resource_data,
                                        _in_out_ ULONG* size)
{
    RP_STATUS          return_status           =   RP_ERROR;
    RESOURCEPOOL    *resourcepool           =   NULL;
    RESOURCE_SCHEMA *resourceschema =   NULL;
    RESOURCEMAP_ENTRY*  resource_map_entry = NULL;

    RP_ENTRY_DBG(("RPAPIGetResourceData "));

    /*Check if the ResourcePool is available */
    resourcepool = getResourcePool(resourcepool_handle);

    RP_DBG(("RPAPIGetResourceData -> ResourcePoolID = %ld, ResourceID = %ld, ResourceSchemaID = %d, ResourcePool = 0x%x ",
                resourcepool_handle, resource_id, resourceschema_id, resourcepool));

    /* Validate the parameters */
    if( (resourcepool != NULL) &&
        (resource_data != NULL) &&
        (size != NULL) &&
        (resourceschema_id < MAX_NUM_RESOURCESCHEMAS) &&
        (resource_id < INVALID_RESOURCE_ID))
    {
        /* Get Resource Pool Schema from Resource Pool */
        resourceschema = getResourceSchemaFromResPool(resourcepool, resourceschema_id);
        if( resourceschema != NULL )
        {
            /* Get Resource from Resource Pool schema array */
            resource_map_entry = getResourceFromResourceSchema(resourceschema, resource_id);

            /* If valid, pass the resource data back */
            if((resource_map_entry != NULL)&&
                (resource_map_entry->resource != NULL)&&
                (resource_map_entry->size > offset))
            {
                *resource_data = (resource_map_entry->resource + offset);
                *size = ((resource_map_entry->size - offset) > (*size) ? (*size) : (resource_map_entry->size - offset));
                return_status = RP_OK;
            }
        }
        else
        {
            RP_ERROR_DBG(("RPAPIGetResourceData -> Schema not found : ResourceSchemaID = %d", resourceschema_id));
        }
    }
    else
    {
        RP_ERROR_DBG(("RPAPIGetResourceData -> Parameter validation FAILED : ResourcePoolID = %ld, ResourceID = %ld, ResourceSchemaID = %d, ResourcePool = 0x%x ",
                        resourcepool_handle, resource_id, resourceschema_id, resourcepool));
    }
	RP_DBG(("RPAPIGetResourceData status = %d",return_status));

    RP_EXIT_DBG(("RPAPIGetResourceData "));

    return return_status;
}


/********************************************************************************************
    Releases all the resources belonging to ResourceSchemas in the specified ResourcePool.
*********************************************************************************************/
RP_STATUS
RPAPIFlushResourcePool(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                            _in_ RESOURCE_SCHEMA_FILTER resourceschema_filter)
{
    RP_STATUS          return_status               =   RP_ERROR;
    RESOURCEPOOL   *resourcepool               =   NULL;

    RP_ENTRY_DBG(("RPAPIFlushResourcePool "));

    RP_DBG(("RPAPIFlushResourcePool -> ResourcePoolID = %ld, ResourceSchemaFilter = 0x%x",
                    resourcepool_handle, resourceschema_filter ));

    if((resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE)&&
        (resourceschema_filter <= RESOURCE_SCHEMA_FILTER_ALL))
    {
        /* Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);

        /* Flush if found */
        if(resourcepool != NULL)
        {
            return_status = flushResourcePool(resourcepool, resourceschema_filter, FALSE);
        }
        else
        {
            RP_ERROR_DBG(("RPAPIFlushResourcePool -> ResourcePool not Found : ResourcePoolID = %ld ", resourcepool_handle));
        }
    }

    RP_EXIT_DBG(("RPAPIFlushResourcePool "));

    return return_status;

}


/*********************************************************************
    Destroy the  ResourcePool & all the Resources stored in it.
*********************************************************************/
RP_STATUS
RPAPIDestroyResourcePool(_in_ RESOURCE_POOL_HANDLE resourcepool_handle)
{
    RP_STATUS          return_status            =   RP_ERROR;
    RESOURCEPOOL   *resourcepool            =   NULL;

    RP_ENTRY_DBG(("RPAPIDestroyResourcePool "));

    /*Check if the ResourcePool is available */
    resourcepool = getResourcePool(resourcepool_handle);

    RP_DBG(("RPAPIDestroyResourcePool -> ResourcePoolID = %ld, ResourcePool = 0x%x ",
                resourcepool_handle, resourcepool ));

    /*If found, delete the resourcepool */
    if( resourcepool != NULL )
    {
        return_status = deleteResourcePool(resourcepool_handle);
        if(RPAPIGetResourcePoolCount() == 0)
        {
            destroyResourcePoolUpdateListenerList(RESOURCE_POOL_HANDLE_ALL);
        }
    }
    else
    {
        RP_ERROR_DBG(("RPAPIDestroyResourcePool -> ResourcePool not found:  ResourcePoolID = %ld ", resourcepool_handle));
    }

    RP_EXIT_DBG(("RPAPIDestroyResourcePool "));

    return return_status;
}

/********************************************************************************************
    Count the resources available in the ResourceSchemas
*********************************************************************************************/
RP_STATUS
RPAPIGetResourceCount(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                    _in_ RESOURCE_SCHEMA_FILTER     resourceschema_filter,
                                    _out_ ULONG     *resource_count)
{
    RP_STATUS          return_status               =   RP_ERROR;
    RESOURCEPOOL   *resourcepool               =   NULL;
    RESOURCE_SCHEMA            *resourceschema        =   NULL;
    RESOURCE_SCHEMA_ID  schema_iterator = 0;

    RP_ENTRY_DBG(("RPAPIGetResourceCount "));

    RP_DBG(("RPAPIGetResourceCount -> ResourcePoolID = %ld, ResourceSchemaFilter = 0x%x",
                    resourcepool_handle, resourceschema_filter ));

    if((resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE)&&
        (resourceschema_filter <= RESOURCE_SCHEMA_FILTER_ALL))
    {
        /* Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);

        /* If found, get to the RPSchemaID */
        if(resourcepool != NULL)
        {
            *resource_count = 0;

            /* loop through the schema masks till all the supplied filters are catered */
            for(schema_iterator = 0; schema_iterator < MAX_NUM_RESOURCESCHEMAS;  schema_iterator++ )
            {
                if((f_filter_to_schema_map[schema_iterator].schema_filter_mask) & (resourceschema_filter))
                {
                    return_status = RP_OK;
                    /* Get Resource Pool Schema from Resource Pool*/
                    resourceschema = getResourceSchemaFromResPool(resourcepool,  f_filter_to_schema_map[schema_iterator].resourceschema_id);
                    if( resourceschema != NULL )
                    {
                        /*Get resource count in the schema*/
                        *resource_count += getResourceCountInResourceSchema(resourceschema);
                    }
                    else
                    {
                        RP_ERROR_DBG(("RPAPIGetResourceCount -> Schema not found: ResourceSchemaID = %d", resourceschema));
                    }
                }
            }
        }
        else
        {
            RP_ERROR_DBG(("RPAPIGetResourceCount -> ResourcePool not Found : ResourcePoolID = %ld ", resourcepool_handle));
        }
    }

    RP_EXIT_DBG(("RPAPIGetResourceCount "));

    return return_status;

}

RP_STATUS
RPAPIGetResourceIdList(_in_ RESOURCE_POOL_HANDLE  resourcepool_handle,
                                     _in_ RESOURCE_SCHEMA_ID     resourceschema_id,
                                     _in_ ULONG     resource_count,
                                    _out_ ULONG    *resource_id_list)
{
    RP_STATUS          return_status               =   RP_ERROR;
    RESOURCEPOOL   *resourcepool               =   NULL;
    RESOURCE_SCHEMA            *resourceschema        =   NULL;

    RP_ENTRY_DBG(("RPAPIGetResourceCount "));

    RP_DBG(("RPAPIGetResourceCount -> ResourcePoolID = %ld, resourceschema_id = 0x%x",
                    resourcepool_handle, resourceschema_id ));

    if((resourcepool_handle != INVALID_RESOURCE_POOL_HANDLE)&&
        (resourceschema_id < MAX_NUM_RESOURCESCHEMAS))
    {
        /* Check if the ResourcePool is available */
        resourcepool = getResourcePool(resourcepool_handle);

        /* If found, get to the RPSchemaID */
        if(resourcepool != NULL)
        {
            return_status = RP_OK;

            /* Get Resource Pool Schema from Resource Pool*/
            resourceschema = getResourceSchemaFromResPool(resourcepool,  resourceschema_id);
            if( resourceschema != NULL )
            {
                /*Get resource count in the schema*/
                if(resource_count == getResourceCountInResourceSchema(resourceschema))
                {
			getResourceCountIdList(resourceschema,resource_id_list);
                }
                else
                {
	                RP_ERROR_DBG(("RPAPIGetResourceCount -> ~~~~~~~~~~~~~~~~~~~~~~"));
                }
            }
            else
            {
                RP_ERROR_DBG(("RPAPIGetResourceCount -> Schema not found: ResourceSchemaID = %d", resourceschema_id));
            }

        }
        else
        {
            RP_ERROR_DBG(("RPAPIGetResourceCount -> ResourcePool not Found : ResourcePoolID = %ld ", resourcepool_handle));
        }
    }

    RP_EXIT_DBG(("RPAPIGetResourceCount "));

    return return_status;


}

/*********************************************************************
    Get the Resource Pool Count
    Note:  Used only by JNI layer
*********************************************************************/
UBYTE
RPAPIGetResourcePoolCount(void)
{
    RESOURCEPOOL_LIST_ENTRY *resourcepool_list_iterator = f_resourcepool_list;
    UBYTE num_active_resource_pools = 0;

    RP_ENTRY_DBG(("RPAPIGetResourcePoolCount "));

    for( resourcepool_list_iterator = f_resourcepool_list; resourcepool_list_iterator != NULL; resourcepool_list_iterator = resourcepool_list_iterator->next )
    {
        num_active_resource_pools++;
    }

    RP_EXIT_DBG(("RPAPIGetResourcePoolCount "));

    return num_active_resource_pools;
}

RESOURCE_SCHEMA_FILTER RPAPIGetFilterTypeForSchema(RESOURCE_SCHEMA_ID schema_id)
{
    return f_filter_to_schema_map[schema_id].schema_filter_mask;
}
#ifdef FEATURE_RP_UNITTEST
/*********************************************************************
    Get the Resource Pool Entry
    Note:  Used only by JNI layer
*********************************************************************/
void
RPAPIGetNativeResourcePool(_in_ RESOURCE_POOL_HANDLE resourcepoolKey, void** resourcepool)
{
    RP_ENTRY_DBG(("RPAPIGetNativeResourcePool "));

    *resourcepool = getResourcePool(resourcepoolKey);

    RP_DBG(("RPAPIGetNativeResourcePool -> ResourcePoolID = %ld, ResourcePool = 0x%x ", resourcepoolKey, *resourcepool));

    RP_EXIT_DBG(("RPAPIGetNativeResourcePool "));
}

#endif

#if 0
/*********************************************************************
    Creates a ResourcePool & associates it with the specified Key
*********************************************************************/
RP_STATUS
RPAPICreateResourcePoolEx(_in_ ULONG resourcepool_key,
                                _in_ BOOLEAN sharable,
                                _out_ RESOURCE_POOL_HANDLE *resourcepool_handle)
{
    RESOURCE_POOL_HANDLE           resourcepool_id        =   0;
    RP_STATUS          return_status          =   RP_ERROR;
    RESOURCEPOOL   *resourcepool          =   NULL;

    RP_ENTRY_DBG(("RPAPICreateResourcePoolEx "));

    RP_DBG(("RPAPICreateResourcePoolEx -> ResourcePoolID = %ld", resourcepool_key));

    /*Check if the ResourcePool is available */
    resourcepool = getResourcePool(resourcepool_key);
    if(resourcepool == NULL )
    {
        /* Create a fresh Shared ResourcePool */
        resourcepool_id  = createResourcePool(resourcepool_key, RESOURCE_POOL_TYPE_RESOURCES, sharable);

        /* update the ResourcePool handle */
        if( resourcepool_id )
        {
            *resourcepool_handle = resourcepool_id ;
            return_status = RP_OK;
        }
    }
    else
    {
        RP_ERROR_DBG(("RPAPICreateResourcePoolEx -> ResourcePoolID = %ld, ResourcePool not found ", resourcepool_key));
    }

    RP_EXIT_DBG(("RPAPICreateResourcePoolEx "));

    return return_status;
}


/********************************************************************************************
    Get a Unique Key for ResourcePool
********************************************************************************************/
RP_STATUS
RPAPIGetUniqueResourcePoolKey(_out_ RESOURCE_POOL_HANDLE *resourcepool_key)
{
    RP_ENTRY_DBG(("RPAPIGetUniqueResourcePoolKey "));

    *resourcepool_key = getUniqueResourcePoolID();
    return RP_OK;

    RP_EXIT_DBG(("RPAPIGetUniqueResourcePoolKey "));
}


/********************************************************************************************
    Cleanup the non-sharable resourcepool & associated resources on a platform shutdown
********************************************************************************************/
void ResourcePool_ShutDown(void)
{
    RESOURCEPOOL               *resourcepool                       =   NULL;
    RESOURCEPOOL_LIST_ENTRY     *resourcepool_list_iterator         =   f_resourcepool_list;
    RESOURCEPOOL_LIST_ENTRY     *next_resourcepool_list_entry         =   NULL;

    RP_ENTRY_DBG(("com_nds_core_epg_ResourcePool_shutdown "));

    /* For all the Resource pools in the list */
    while(resourcepool_list_iterator)
    {
        next_resourcepool_list_entry = resourcepool_list_iterator->next;
        RPAPIDestroyResourcePool(resourcepool_list_iterator.resourcepool.resourcepool_handle);
        resourcepool_list_iterator = next_resourcepool_list_entry;
    }

    RP_EXIT_DBG(("com_nds_core_epg_ResourcePool_shutdown "));
}


/********************************************************************************************
    Print the memory statistics of the all the available Resource Pool
********************************************************************************************/
void ResourcePool_PrintMemoryStats(void)
{
    RESOURCEPOOL           *resourcepool                   =   NULL;
    RESOURCE_SCHEMA                    *resourceschema            =   NULL;
    ULONG                   total_resource_schema_memory    =   0,
                                grand_total             =   0,
    RESOURCEPOOL_LIST_ENTRY *resourcepool_list_iterator     =   NULL;
    RESOURCE_SCHEMA_ID  resourceschema_id       =   RESOURCE_SCHEMA_INVALID;

    RP_ENTRY_DBG(("PrintResourcePoolMemoryStats "));

    /*PDdbg_msg("***************************************************************** \n");*/

    for( resourcepool_list_iterator = f_resourcepool_list; resourcepool_list_iterator != NULL; resourcepool_list_iterator = resourcepool_list_iterator->next )
    {
        resourcepool = getResourcePool(resourcepool_list_iterator->resourcepool.resourcepool_handle);

        /*PDdbg_msg(" \n******************* RESID[%ld]- %s ****************** ",
                    resourcepool->resourcepool_handle,
                    resourcepool->sharable ? "SHAREABLE":"NON-SHAREABLE");*/

        if( resourcepool != NULL )
        {
            grand_total += sizeof(RESOURCEPOOL_LIST_ENTRY);

            for(resourceschema_id = 0; resourceschema_id < MAX_NUM_RESOURCESCHEMAS; resourceschema_id++)
            {
                resourceschema = getResourceSchemaFromResPool(resourcepool, resourceschema_id);
                if(resourceschema != NULL)
                {
                    total_resource_schema_memory  =  getSizeOfResourceSchema(resourceschema);

                    /* grand_total += size of each schema */
                    grand_total += total_resource_schema_memory;

                    /*PDdbg_msg("RESID[%ld], schID[%ld], Memory[%ld]",
                                resourcepool->resourcepool_handle,
                                resourceschema_id,
                                total_resource_schema_memory);*/
                }
                else
                {
                    RP_ERROR_DBG(("PrintResourcePoolMemoryStats -> Schema not found "));
                }
            }
        }
        else
        {
            RP_ERROR_DBG(("PrintResourcePoolMemoryStats -> ResourcePool not Found : ResourcePoolID = %d ", resourcepool->resourcepool_handle));
        }

        RP_DBG(("***************************************************************** \n"));
    }

    /*PDdbg_msg("GrandTotalMemory[%ld]", grand_total);*/

    RP_EXIT_DBG(("PrintResourcePoolMemoryStats "));

}
#endif


