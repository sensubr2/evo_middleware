/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Global Search Engine
*  Task/Module Name    : GSA Utility functions
*  File Name           :
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*****************************************************************************/
/*lint -e652 -e830 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e19*/

#include <string.h>
#include "gsa_list.h"
#include "diag_log.h"
#include "gsa_int.h"
#include "gsa_util.h"
#include "gsa_mem_port.h"
/*lint +e652 +e830 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e19*/
#define LIST_MAX_LIST_OBJ   (32U)


PRIVATE GEN_LIST_OBJ f_list_obj[LIST_MAX_LIST_OBJ];

extern DIAG_LOG_uiSegmentId_t g_gsaDiagSegId;
static LIST_STATUS LIST_INT_SearchInsertLocation( const GEN_LIST_OBJ  *list_obj,
                                           const DATA_HANDLE   pDataHandle,
                                           const DATA_HANDLE   pUserPrivateData,
                                           int                 *insert_loc );
static GEN_LIST_OBJ* LIST_INT_GetListObjInstance(GEN_LIST_HANDLE list_handle);

static LIST_STATUS LIST_INT_SearchInsertLocationAscList( const GEN_LIST_OBJ  *list_obj,
                                                         const DATA_HANDLE   pDataHandle,
                                                         const DATA_HANDLE   pUserPrivateData,
                                                         uint32_t                 *insert_loc );

static LIST_STATUS LIST_INT_SearchInsertLocationDescList( const GEN_LIST_OBJ  *list_obj,
                                                          const DATA_HANDLE   pDataHandle,
                                                          const DATA_HANDLE   pUserPrivateData,
                                                          uint32_t                 *insert_loc );

PRIVATE int list_lock(void);
PRIVATE int list_unlock(void);



/*******************************************************************************
*
*    Function Name : list_lock
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
PRIVATE int list_lock(void)
{
    return 0;
}

/*******************************************************************************
*
*    Function Name : list_unlock
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
PRIVATE int list_unlock(void)
{
    return 0;
}

/*******************************************************************************
*
*    Function Name : LIST_API_CreateList
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
LIST_STATUS LIST_API_CreateList ( const GEN_LIST_DATA_HANDLERS *data_handling_function,
                                  const GEN_LIST_NOTIFY_CBS    *notify_cbs,
                                  const GEN_LIST_CONFIG_INFO   *config_info,
                                  GEN_LIST_HANDLE        *list_handle )
{
    uint32_t l_index;
    LIST_STATUS status = LIST_STATUS_NOT_OK;
    GEN_LIST_OBJ *temp_handle = NULL;
    int             ret          = 0;

    GSA_DBG_ENTER(("LIST_API_CreateList"));
    if(list_handle != NULL)
    {
        (void)list_lock();
        for( l_index = 0U; l_index < LIST_MAX_LIST_OBJ; l_index++ )
        {
            if( f_list_obj[l_index].state == LIST_OBJ_STATE_FREE )
            {
                status                                  = LIST_STATUS_OK;
                /*Adding 1 in order to not have handle as INVALID_HANDLE as index can hae a value zero which is
                the default value given to an INVALID_HANDLE*/
                *list_handle                            = l_index + 1U;
                temp_handle                             = &(f_list_obj[l_index]);
                temp_handle->state                      = LIST_OBJ_STATE_ALLOCATED;
                temp_handle->data_count                 = 0U;

                /* Register the data handling functions */
                temp_handle->data_handler.clientMalloc  = (data_handling_function->clientMalloc == NULL)?
                                                           GSA_PORT_malloc:
                                                           data_handling_function->clientMalloc;

                temp_handle->data_handler.clientFree    = (data_handling_function->clientMalloc == NULL)?
                                                           GSA_PORT_free:
                                                           data_handling_function->clientFree;

                temp_handle->data_handler.compare_func  = data_handling_function->compare_func;
                temp_handle->data_handler.client_data_copier = data_handling_function->client_data_copier;
                temp_handle->data_handler.get_data_size = data_handling_function->get_data_size;

                /* Register the notification callbacks */
                temp_handle->notify_cbs.client_DeleteNotifyCB = notify_cbs->client_DeleteNotifyCB;

                /* Copy list config info */
                temp_handle->config_info.max_capacity          = config_info->max_capacity;
                temp_handle->config_info.sort_field            = config_info->sort_field;
                temp_handle->config_info.compare_cntx          = config_info->compare_cntx;
                temp_handle->config_info.default_list_property = config_info->default_list_property;
                temp_handle->config_info.sort_order            = config_info->sort_order;
                temp_handle->config_info.search_lang           = config_info->search_lang;
                temp_handle->config_info.remove_duplicate      = config_info->remove_duplicate;

                GSA_DBG_INFO(("The search language configured while creating list = %d",temp_handle->config_info.search_lang));

                /* Allocating memory required for the HashTable */
                temp_handle->hash_table = (DATA_NODE *)temp_handle->data_handler.clientMalloc( sizeof(DATA_NODE)*
                                                                    temp_handle->config_info.max_capacity);

#ifdef __DEBUG__
                temp_handle->value_stored = (int*)temp_handle->data_handler.clientMalloc( sizeof(int)*
                                                                                          temp_handle->config_info.max_capacity);
#endif

                if(temp_handle->hash_table == NULL)
                {
                    /* This is a unpredictable world you know! */
                    status = LIST_STATUS_OUT_OF_MEMORY;
                    memset( temp_handle,
                            0,
                            sizeof(GEN_LIST_OBJ));
                    temp_handle->state  = LIST_OBJ_STATE_FREE;
                    *list_handle = 0U;
                }
                else
                {
                    memset( temp_handle->hash_table,
                            0,
                            sizeof(DATA_NODE)*temp_handle->config_info.max_capacity );
                }
                break;
            }
        }
        ret = list_unlock();
        ret = ret;
    }
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*    Function Name : LIST_API_DestroyList
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
PUBLIC LIST_STATUS LIST_API_DestroyList ( GEN_LIST_HANDLE list_handle )
{
    uint32_t l_index;
    LIST_STATUS status = LIST_STATUS_NOT_OK;
    GEN_LIST_OBJ *l_list_obj = NULL;

    l_list_obj = LIST_INT_GetListObjInstance(list_handle);

    if(l_list_obj != NULL)
    {
        if( (l_list_obj->state == LIST_OBJ_STATE_ALLOCATED) &&
            (l_list_obj->hash_table != NULL) )
        {
            for( l_index =0U; l_index < l_list_obj->data_count; l_index++)
            {
                l_list_obj->notify_cbs.client_DeleteNotifyCB( (int)l_index,
                                                              l_list_obj->hash_table[l_index].data,
                                                              l_list_obj->hash_table[l_index].private_data,
                                                              LIST_DELETION_SOURCE_LIST_DISTRUCTION,
                                                              NULL );       /* NULL, as this is given only while insert_op */
                if(l_list_obj->hash_table[l_index].data != NULL)
                {
                    /* Is it really required? */
                    l_list_obj->data_handler.clientFree(l_list_obj->hash_table[l_index].data);
                    l_list_obj->data_handler.clientFree(l_list_obj->hash_table[l_index].private_data);
                }
            }
            l_list_obj->data_handler.clientFree(l_list_obj->hash_table);

            memset(l_list_obj, 0, sizeof(GEN_LIST_OBJ));
            l_list_obj->state = LIST_OBJ_STATE_FREE;
            status = LIST_STATUS_OK;
        }
    }
    return status;
}

/*******************************************************************************
*
*    Function Name : LIST_INT_DestroySkippedData
*    Description      : This function will delete all the result nodes which were skipped from the aggregated result. Failing
*                           to do so will create memory leaks.
*    Parameters      : list_handle - GSA temporary list handle with the required result elements.
                             skip_index - Number of elements skipped from this temp list.
*    Changes          :
*    Returns           : void
******************************************************************************/
void LIST_INT_DestroySkippedData ( GEN_LIST_HANDLE list_handle, uint32_t skip_index )
{
    uint32_t l_index;
    GEN_LIST_OBJ *l_list_obj = NULL;
    DATA_HANDLE data_deleted = NULL;
    SYSTEMUTIL_DLIST_ListNode_t *l_user_data = NULL;

    l_list_obj = LIST_API_GetListObjInstance(list_handle);

    if(l_list_obj != NULL)
    {
        if((l_list_obj->state == LIST_OBJ_STATE_ALLOCATED) && (l_list_obj->hash_table != NULL))
        {
            for( l_index = 0U; l_index < skip_index; l_index++)
            {
                data_deleted = l_list_obj->hash_table[l_index].data;
                l_user_data = (SYSTEMUTIL_DLIST_ListNode_t *)data_deleted;

                if(*l_user_data != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    GSA_INT_DestroyResultElement( SYSTEMUTIL_DLIST_NodeGet(*l_user_data),
                                                  GSA_RESULT_TYPE_SEARCH_RESULT_ELEM );
                }
                (void)SYSTEMUTIL_DLIST_NodeDestroy(*l_user_data);
                *l_user_data = NULL;
            }
        }
    }
    return;
}

/*******************************************************************************
*
*    Function Name : LIST_API_InsertData
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
LIST_STATUS LIST_API_InsertData ( GEN_LIST_HANDLE     list_handle,
                                  DATA_HANDLE         pDataHandle,
                                  DATA_HANDLE         pUserPrivateData,
                                  void                *notify_user_cntx,
                                  LIST_INSERT_OPTIONS insert_options )
{
    LIST_STATUS status   = LIST_STATUS_INVALID_PARAM;
    LIST_STATUS l_status = LIST_STATUS_INVALID_PARAM;
    GEN_LIST_OBJ *l_list_obj = NULL;
    int insert_loc;

    GSA_DBG_ENTER(("LIST_API_InsertData"));

    l_list_obj = LIST_INT_GetListObjInstance(list_handle);

    GSA_DBG_INFO(("List property = %d",l_list_obj->config_info.default_list_property));
    if(( l_list_obj != NULL ) &&
       ( pDataHandle != NULL ))
    {
        if(l_list_obj->config_info.default_list_property ==
           LIST_PROPERTY_AUTO_UNSORTED)
        {
           /* This is a unsorted list, so directly insert */
            insert_loc = (int)l_list_obj->data_count;
           if( insert_loc < (int)l_list_obj->config_info.max_capacity )
           {
                status = LIST_INT_InsertAtLocation( l_list_obj,
                                                    pDataHandle,
                                                    pUserPrivateData,
                                                    insert_loc,
                                                    notify_user_cntx,
                                                    insert_options );
           }
           else
           {
                l_list_obj->notify_cbs.client_DeleteNotifyCB( insert_loc,
                                                              pDataHandle,
                                                              pUserPrivateData,
                                                              LIST_DELETION_SOURCE_OVER_FLOW,
                                                              notify_user_cntx );
                status = LIST_STATUS_ELEM_OUT_OF_RANGE;
           }
        }
        else if( l_list_obj->config_info.default_list_property ==
                 LIST_PROPERTY_AUTO_SORTED )
        {
            /* This is a auto-sorted list, so you should find the place to insert
               move any data if required and then insert @ that location */
            l_status = LIST_INT_SearchInsertLocation( l_list_obj,
                                                      pDataHandle,
                                                      pUserPrivateData,
                                                      &insert_loc );
            if( l_status == LIST_STATUS_OK )
            {
                if( insert_loc < (int)l_list_obj->config_info.max_capacity )
                {
                    status = LIST_INT_InsertAtLocation( l_list_obj,
                                                        pDataHandle,
                                                        pUserPrivateData,
                                                        insert_loc,
                                                        notify_user_cntx,
                                                        insert_options );

                }
                else
                {
                    l_list_obj->notify_cbs.client_DeleteNotifyCB( insert_loc,
                                                                  pDataHandle,
                                                                  pUserPrivateData,
                                                                 LIST_DELETION_SOURCE_OVER_FLOW,
                                                                  notify_user_cntx );
                    status = LIST_STATUS_ELEM_OUT_OF_RANGE;
                }
            }
            else if (l_status == LIST_STATUS_DUPLICATE_ELEM)
            {
                GSA_DBG_INFO(("Duplicate element detected so deleting it"));
                /* Deletion of the element does not depend upon the insert_location anyway */
                insert_loc = (int)l_list_obj->config_info.max_capacity;
                l_list_obj->notify_cbs.client_DeleteNotifyCB( insert_loc,
                                                              pDataHandle,
                                                              pUserPrivateData,
                                                              LIST_DELETION_SOURCE_OVER_FLOW,
                                                              notify_user_cntx );
                status = LIST_STATUS_DUPLICATE_ELEM;
            }
            else
            {
                status = LIST_STATUS_NOT_OK;
            }
        }
        else
        {
            /*4 MISRA*/
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*    Function Name : LIST_API_GetFromIndex
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
LIST_STATUS LIST_API_GetFromIndex ( GEN_LIST_HANDLE       list_handle,
                                    DATA_HANDLE           pDataHandle,
                                    DATA_HANDLE           pUserPrivateData,
                                    int data_index)
{
    LIST_STATUS status = LIST_STATUS_NOT_OK;
    GEN_LIST_OBJ *l_list_obj = NULL;

    l_list_obj = LIST_INT_GetListObjInstance(list_handle);

    if( l_list_obj != NULL )
    {
        if( data_index < (int)(l_list_obj->data_count ))
        {
            if( NULL != pDataHandle )
            {
                (void)l_list_obj->data_handler.client_data_copier ( pDataHandle,
                                                              l_list_obj->hash_table[data_index].data,
                                                              LIST_DATATYPE_DATA,
                                                              0 );
            }
            if( NULL != pUserPrivateData )
            {
                (void)l_list_obj->data_handler.client_data_copier ( pUserPrivateData,
                                                              l_list_obj->hash_table[data_index].private_data,
                                                              LIST_DATATYPE_USER_PRIVATE_DATA,
                                                              0 );
            }
            status = LIST_STATUS_OK;
        }
    }
    return status;
}


/*******************************************************************************
*
*    Function Name :
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
/* This is not tested */
LIST_STATUS LIST_API_PurgeData (GEN_LIST_HANDLE list_handle)
{
    LIST_STATUS status = LIST_STATUS_OK;
    GEN_LIST_OBJ *l_list_obj = NULL;
    uint32_t data_index;

    l_list_obj = LIST_INT_GetListObjInstance(list_handle);

    if( NULL != l_list_obj )
    {
        for( data_index =0U; data_index < l_list_obj->data_count; data_index++)
        {
            l_list_obj->notify_cbs.client_DeleteNotifyCB( (int)data_index,
                                                          l_list_obj->hash_table[data_index].data,
                                                          l_list_obj->hash_table[data_index].private_data,
                                                       LIST_DELETION_SOURCE_LIST_DISTRUCTION,
                                                          NULL );
            if(l_list_obj->hash_table[data_index].data != NULL)
            {
                /* Is it really required? */
                l_list_obj->data_handler.clientFree(l_list_obj->hash_table[data_index].data);
                l_list_obj->data_handler.clientFree(l_list_obj->hash_table[data_index].private_data);
            }
        }
        (l_list_obj->data_count) = 0U;
    }
    return status;
}



/*******************************************************************************
*
*    Function Name :
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
LIST_STATUS LIST_API_GetListCount( GEN_LIST_HANDLE list_handle,
                                   uint32_t *pCount )
{
    LIST_STATUS status = LIST_STATUS_INVALID_PARAM;
    GEN_LIST_OBJ *l_list_obj = NULL;

    l_list_obj = LIST_INT_GetListObjInstance(list_handle);

    if( NULL != l_list_obj )
    {
        *pCount = l_list_obj->data_count;
    }

    return status;
}


/*******************************************************************************
*
*    Function Name : LIST_API_GetListObjInstance
*    Description      : Returns an instance of a given list_handle.
*    Parameters      : GSA list handle.
*    Changes          :
*    Returns           : An instance of the list object associated with the list handle.
*
******************************************************************************/
GEN_LIST_OBJ* LIST_API_GetListObjInstance(GEN_LIST_HANDLE list_handle)
{
    GEN_LIST_OBJ *l_list_obj = NULL;

    l_list_obj = LIST_INT_GetListObjInstance(list_handle);

    return (l_list_obj);
}


/*******************************************************************************
*
*    Function Name : LIST_API_InsertData
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       : *insert_loc uses the offset [0,1, 2 ... (n-1)] for obvious reasons
*
******************************************************************************/
static LIST_STATUS LIST_INT_SearchInsertLocationAscList( const GEN_LIST_OBJ  *list_obj,
                                                         const DATA_HANDLE   pDataHandle,
                                                         const DATA_HANDLE   pUserPrivateData,
                                                         uint32_t                 *insert_loc )
{
    LIST_STATUS status = LIST_STATUS_INVALID_PARAM;
    int comp_val, comp_val_1;
    uint32_t low, high, mid;

    GSA_DBG_ENTER(("LIST_INT_SearchInsertLocationAscList"));

    if( NULL != list_obj )
    {
        if( list_obj->data_count > 0U )
        {

            low  = 0U;
            high = (uint32_t)list_obj->data_count - 1U;    /* Will check data_count exceeding
                                                   max_elem @ other place */
            mid  = ((uint32_t)list_obj->data_count/2U);

            comp_val = list_obj->data_handler.compare_func( list_obj->hash_table[high].data,
                                                            list_obj->hash_table[high].private_data,
                                                            pDataHandle,
                                                            pUserPrivateData,
                                                            list_obj->config_info.sort_field,
                                                            list_obj->config_info.compare_cntx,
                                                            list_obj->config_info.search_lang);

            if(low != high)
            {
                comp_val_1 = list_obj->data_handler.compare_func( list_obj->hash_table[low].data,
                                                                  list_obj->hash_table[low].private_data,
                                                                  pDataHandle,
                                                                  pUserPrivateData,
                                                                  list_obj->config_info.sort_field,
                                                                  list_obj->config_info.compare_cntx,
                                                                  list_obj->config_info.search_lang);
            }
            else
            {
                comp_val_1 = comp_val;
            }

            if( comp_val == -1)
            {
                /* list_obj->hash_table[high].data < pDataHandle */
                LIST_DBG(( "LIST_INT_SearchInsertLocationAscList",
                           "Find value is greater than any other element in the list\n" ));
                *insert_loc = list_obj->data_count;
                status = LIST_STATUS_OK;
            }
            else if(comp_val == 0)
            {
                if (list_obj->config_info.remove_duplicate !=  TRUE)
                {
                    *insert_loc = high+1U;
                    status = LIST_STATUS_OK;
                }
                else
                {
                    /* If configured to remove duplicates,return status as  LIST_STATUS_DUPLICATE_ELEM*/
                    status = LIST_STATUS_DUPLICATE_ELEM;
                }
            }
            else if( comp_val_1 == +1)
            {
                LIST_DBG(( "LIST_INT_SearchInsertLocationAscList",
                           "Find value is less than any other elements in the list\n"));
                *insert_loc = 0U;
                status = LIST_STATUS_OK;
            }
            else if(comp_val_1 == 0)
            {
                if (list_obj->config_info.remove_duplicate !=  TRUE)
                {
                    *insert_loc = low+1U;
                    status = LIST_STATUS_OK;
                }
                else
                {
                    /* If configured to remove duplicates,return status as  LIST_STATUS_DUPLICATE_ELEM*/
                    status = LIST_STATUS_DUPLICATE_ELEM;
                }
            }
            else
            {
                comp_val = list_obj->data_handler.compare_func( list_obj->hash_table[mid].data,
                                                                list_obj->hash_table[mid].private_data,
                                                                pDataHandle,
                                                                pUserPrivateData,
                                                                list_obj->config_info.sort_field,
                                                                list_obj->config_info.compare_cntx,
                                                                list_obj->config_info.search_lang);

                while((low < high) && (comp_val != 0))
                {
                    comp_val = list_obj->data_handler.compare_func( list_obj->hash_table[mid].data,
                                                                    list_obj->hash_table[mid].private_data,
                                                                    pDataHandle,
                                                                    pUserPrivateData,
                                                                    list_obj->config_info.sort_field,
                                                                    list_obj->config_info.compare_cntx,
                                                                    list_obj->config_info.search_lang);
                    if(comp_val == 1)
                    {
                        high = mid;
                        mid  = (mid+low)/2U;
                    }
                    else if(comp_val == -1)
                    {
                        low = mid;
                        mid = (mid+high)/2U;
                    }
                    else
                    {
                        /* Mid has matched the given value, very rare to come here,
                        but it does, so don't try to remove this just like that :) */
                        break;
                    }

                    if((high-low) == 1U)
                    {
                        comp_val = list_obj->data_handler.compare_func( list_obj->hash_table[high].data,
                                                                        list_obj->hash_table[high].private_data,
                                                                        pDataHandle,
                                                                        pUserPrivateData,
                                                                        list_obj->config_info.sort_field,
                                                                        list_obj->config_info.compare_cntx,
                                                                        list_obj->config_info.search_lang);

                        comp_val_1 = list_obj->data_handler.compare_func( list_obj->hash_table[low].data,
                                                                          list_obj->hash_table[low].private_data,
                                                                          pDataHandle,
                                                                          pUserPrivateData,
                                                                          list_obj->config_info.sort_field,
                                                                          list_obj->config_info.compare_cntx,
                                                                          list_obj->config_info.search_lang);

                        if((comp_val == +1) && (comp_val_1 == -1))
                        {
                            *insert_loc = high;
                            status = LIST_STATUS_OK;
                        }
                        else
                        {
                            if( 0 == comp_val)
                            {
                                mid = high;
                            }
                            else if(0 == comp_val_1)
                            {
                                mid = low;
                            }
                            else
                            {
                                GSA_DBG_INFO(("mid : %d",mid));
                            }
                        }
                        break;
                    }
                }
                if ((comp_val != 0) && (comp_val_1 != 0))
                {
                    comp_val = list_obj->data_handler.compare_func( list_obj->hash_table[mid].data,
                                                            list_obj->hash_table[mid].private_data,
                                                            pDataHandle,
                                                            pUserPrivateData,
                                                            list_obj->config_info.sort_field,
                                                            list_obj->config_info.compare_cntx ,
                                                            list_obj->config_info.search_lang);
                }
                else
                {
                    comp_val = 0;
                }

                if (comp_val == 0)
                {
                    if (list_obj->config_info.remove_duplicate !=  TRUE)
                    {
                        *insert_loc = mid + 1U;
                        status = LIST_STATUS_OK;
                    }
                    else
                    {
                        status = LIST_STATUS_DUPLICATE_ELEM;
                    }
                }


            }
        }
        else
        {
            status = LIST_STATUS_OK;
            *insert_loc = 0U;
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*    Function Name : LIST_API_InsertData
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static LIST_STATUS LIST_INT_SearchInsertLocationDescList( const GEN_LIST_OBJ  *list_obj,
                                                          const DATA_HANDLE   pDataHandle,
                                                          const DATA_HANDLE   pUserPrivateData,
                                                          uint32_t                 *insert_loc )
{
    LIST_STATUS status = LIST_STATUS_INVALID_PARAM;
    int comp_val, comp_val_1;
    uint32_t low, high, mid;

    GSA_DBG_ENTER(("LIST_INT_SearchInsertLocationDescList"));

    if( NULL != list_obj )
    {
        if( list_obj->data_count > 0U )
        {

            low  = 0;
            high = (uint32_t)list_obj->data_count - 1U;    /* Will check data_count exceeding
                                                   max_elem @ other place */
            mid  = ((uint32_t)list_obj->data_count/2U);

            comp_val = list_obj->data_handler.compare_func( list_obj->hash_table[high].data,
                                                            list_obj->hash_table[high].private_data,
                                                            pDataHandle,
                                                            pUserPrivateData,
                                                            list_obj->config_info.sort_field,
                                                            list_obj->config_info.compare_cntx,
                                                            list_obj->config_info.search_lang);

            if(low != high)
            {
                comp_val_1 = list_obj->data_handler.compare_func( list_obj->hash_table[low].data,
                                                                  list_obj->hash_table[low].private_data,
                                                                  pDataHandle,
                                                                  pUserPrivateData,
                                                                  list_obj->config_info.sort_field,
                                                                  list_obj->config_info.compare_cntx,
                                                                  list_obj->config_info.search_lang);
            }
            else
            {
                comp_val_1 = comp_val;
            }

            if( comp_val == +1)
            {
                /* list_obj->hash_table[high].data < pDataHandle */
                LIST_DBG(( "LIST_INT_SearchInsertLocationAscList",
                           "Find value is greater than any other element in the list\n"));
                *insert_loc = (uint32_t)list_obj->data_count;
                status = LIST_STATUS_OK;
            }
            else if(comp_val == 0)
            {
                if (list_obj->config_info.remove_duplicate !=  TRUE)
                {
                    *insert_loc = high+1U;
                    status = LIST_STATUS_OK;
                }
                else
                {
                    status = LIST_STATUS_DUPLICATE_ELEM;
                }
            }
            else if( comp_val_1 == -1)
            {
                LIST_DBG(( "LIST_INT_SearchInsertLocationAscList",
                           "Find value is less than any other elements in the list\n"));
                *insert_loc = 0U;
                status = LIST_STATUS_OK;
            }
            else if(comp_val_1 == 0)
            {
                if (list_obj->config_info.remove_duplicate !=  TRUE)
                {
                    *insert_loc = low+1U;
                    status = LIST_STATUS_OK;
                }
                else
                {
                    status = LIST_STATUS_DUPLICATE_ELEM;
                }
            }
            else
            {
                comp_val = list_obj->data_handler.compare_func( list_obj->hash_table[mid].data,
                                                                list_obj->hash_table[mid].private_data,
                                                                pDataHandle,
                                                                pUserPrivateData,
                                                                list_obj->config_info.sort_field,
                                                                list_obj->config_info.compare_cntx,
                                                                list_obj->config_info.search_lang);

                while((low < high) && (comp_val != 0))
                {
                    comp_val = list_obj->data_handler.compare_func( list_obj->hash_table[mid].data,
                                                                    list_obj->hash_table[mid].private_data,
                                                                    pDataHandle,
                                                                    pUserPrivateData,
                                                                    list_obj->config_info.sort_field,
                                                                    list_obj->config_info.compare_cntx,
                                                                    list_obj->config_info.search_lang);
                    if(comp_val == -1)
                    {
                        high = mid;
                        mid  = (mid+low)/2U;
                    }
                    else if(comp_val == +1)
                    {
                        low = mid;
                        mid = (mid+high)/2U;
                    }
                    else
                    {
                        /* Mid has matched the given value, very rare to come here,
                        but it does, so don't try to remove this just like that :) */
                        break;
                    }

                    if((high-low) == 1U)
                    {
                        comp_val = list_obj->data_handler.compare_func( list_obj->hash_table[high].data,
                                                                        list_obj->hash_table[high].private_data,
                                                                        pDataHandle,
                                                                        pUserPrivateData,
                                                                        list_obj->config_info.sort_field,
                                                                        list_obj->config_info.compare_cntx,
                                                                        list_obj->config_info.search_lang);

                        comp_val_1 = list_obj->data_handler.compare_func( list_obj->hash_table[low].data,
                                                                          list_obj->hash_table[low].private_data,
                                                                          pDataHandle,
                                                                          pUserPrivateData,
                                                                          list_obj->config_info.sort_field,
                                                                          list_obj->config_info.compare_cntx,
                                                                          list_obj->config_info.search_lang);

                        if((comp_val == -1) && (comp_val_1 == +1))
                        {
                            *insert_loc = high;
                            status = LIST_STATUS_OK;
                        }
                        else
                        {
                            if( 0 == comp_val)
                            {
                                mid = high;
                            }
                            else if(0 == comp_val_1)
                            {
                                mid = low;
                            }
                            else
                            {
                                GSA_DBG_INFO(("mid: %d",mid));
                            }
                        }
                        break;
                    }
                }

                if ((comp_val != 0) && (comp_val_1 != 0))
                {
                    comp_val = list_obj->data_handler.compare_func( list_obj->hash_table[mid].data,
                                                                list_obj->hash_table[mid].private_data,
                                                                pDataHandle,
                                                                pUserPrivateData,
                                                                list_obj->config_info.sort_field,
                                                                list_obj->config_info.compare_cntx,
                                                                list_obj->config_info.search_lang);

                }
                else
                {
                     comp_val = 0;
                }

                if (comp_val == 0)
                {
                    if (list_obj->config_info.remove_duplicate !=  TRUE)
                    {
                        *insert_loc = mid + 1U;
                        status = LIST_STATUS_OK;
                    }
                    else
                    {
                        status = LIST_STATUS_DUPLICATE_ELEM;
                    }
                }
            }
        }
        else
        {
            status = LIST_STATUS_OK;
            *insert_loc = 0U;
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}



/*******************************************************************************
*
*    Function Name : LIST_INT_SearchInsertLocation
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static LIST_STATUS LIST_INT_SearchInsertLocation( const GEN_LIST_OBJ  *list_obj,
                                           const DATA_HANDLE   pDataHandle,
                                           const DATA_HANDLE   pUserPrivateData,
                                           int                 *insert_loc )
{
    LIST_STATUS status = LIST_STATUS_INVALID_PARAM;

    if( NULL != list_obj )
    {
        if( LIST_PROPERTY_AUTO_SORTED == list_obj->config_info.default_list_property )
        {
            switch(list_obj->config_info.sort_order)
            {
                case LIST_SORT_ORDER_ASC:
                {
                    status = LIST_INT_SearchInsertLocationAscList( list_obj,
                                                                   pDataHandle,
                                                                   pUserPrivateData,
                                                                   (uint32_t *)insert_loc );
                    break;
                }
                case LIST_SORT_ORDER_DESC:
                {
                    status = LIST_INT_SearchInsertLocationDescList( list_obj,
                                                                    pDataHandle,
                                                                    pUserPrivateData,
                                                                    (uint32_t *)insert_loc );
                    break;
                }
                default:
                {
                    /* treating default sort type to be Ascending sort, change it
                       as required */
                    status = LIST_INT_SearchInsertLocationAscList( list_obj,
                                                                   pDataHandle,
                                                                   pUserPrivateData,
                                                                   (uint32_t *)insert_loc );
                    break;
                }
            }
        }
        else if( LIST_PROPERTY_AUTO_UNSORTED == list_obj->config_info.default_list_property )
        {

        }
        else
        {
            /*MISRA*/
        }
    }
    return status;
}


/*******************************************************************************
*
*    Function Name : LIST_INT_InsertAtLocation
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
LIST_STATUS LIST_INT_InsertAtLocation ( GEN_LIST_OBJ         *list_obj,
                                        DATA_HANDLE          pDataHandle,
                                        DATA_HANDLE          pUserPrivateData,
                                        int                  insert_loc,
                                        void           *notify_user_cntx,
                                        LIST_INSERT_OPTIONS  insert_options )
{
    LIST_STATUS status = LIST_STATUS_INVALID_PARAM;
    DATA_HANDLE temp_data = NULL;
    DATA_HANDLE temp_privateData = NULL;
    uint32_t l_index;

    if( NULL != list_obj )
    {
        /* First try to allocate the reqd mem and create the data node */
        temp_data        = list_obj->data_handler.clientMalloc(list_obj->data_handler.get_data_size(LIST_DATATYPE_DATA));
        temp_privateData = list_obj->data_handler.clientMalloc(list_obj->data_handler.get_data_size(LIST_DATATYPE_USER_PRIVATE_DATA));
        if(( NULL != temp_data ) &&
           ( NULL != temp_privateData ))
        {
            (void)list_obj->data_handler.client_data_copier ( temp_data,
                                                        pDataHandle,
                                                        LIST_DATATYPE_DATA,
                                                        0 );
            (void)list_obj->data_handler.client_data_copier ( temp_privateData,
                                                        pUserPrivateData,
                                                        LIST_DATATYPE_USER_PRIVATE_DATA,
                                                        0 );
            if( insert_loc < (int)list_obj->data_count )
            {
                /* There are some items in the list after this loc, so shift them */
                for(l_index = (list_obj->data_count-1U); (int)l_index >= insert_loc ; l_index--)
                {
                    if( l_index >= (list_obj->config_info.max_capacity - 1U) )
                    {
                        /* Last element has to be removed as its going out of the list limit
                           so notify client on this and delete the data */
                        list_obj->notify_cbs.client_DeleteNotifyCB( (int)l_index,
                                                                    list_obj->hash_table[l_index].data,
                                                                    list_obj->hash_table[l_index].private_data,
                                                                    LIST_DELETION_SOURCE_OVER_FLOW,
                                                                    notify_user_cntx );
                        list_obj->data_handler.clientFree(list_obj->hash_table[l_index].data);
                        list_obj->data_handler.clientFree(list_obj->hash_table[l_index].private_data);
                    }
                    else
                    {
                        /* Pushing the data */
                        memcpy( &(list_obj->hash_table[l_index+1]),
                                &(list_obj->hash_table[l_index]),
                                sizeof(DATA_NODE) );
                    }
                }
                /* Place the given data @ the insert_loc */
                list_obj->hash_table[insert_loc].data         = temp_data;
                list_obj->hash_table[insert_loc].private_data = temp_privateData;

                if(list_obj->data_count < list_obj->config_info.max_capacity)
                {
                    list_obj->data_count++;
                }
                status = LIST_STATUS_OK;
            }
            else
            {
                /* Inserting @ the end, cool, no problem, just put the data here... */
                list_obj->hash_table[insert_loc].data         = temp_data;
                list_obj->hash_table[insert_loc].private_data = temp_privateData;
                list_obj->data_count++;
                status = LIST_STATUS_OK;
            }
        }
        else
        {
            status = LIST_STATUS_OUT_OF_MEMORY;
        }
    }

    return status;
}
/*******************************************************************************
*
*    Function Name : LIST_INT_GetListObjInstance
*    Description   : This function is used to get the particular list instance for the handle passed
*
*    Parameters    :
*    Changes       :
*    Returns       :the address of the particular list instance for the handle passed (Success)
*                   NULL (Failure)
*
******************************************************************************/

static GEN_LIST_OBJ* LIST_INT_GetListObjInstance(GEN_LIST_HANDLE list_handle)
{
    GEN_LIST_OBJ* list_instance = NULL;
    list_handle = list_handle - 1U;

    if(list_handle < LIST_MAX_LIST_OBJ)
    {
        list_instance = &(f_list_obj[list_handle]);
    }

    return (list_instance);
}

