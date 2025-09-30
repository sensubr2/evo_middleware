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
******************************************************************************/

#ifndef _INCLUDE_GSA_LIST_H_
#define _INCLUDE_GSA_LIST_H_

#include "stdint.h"

#include "gsa.h"

#define PUBLIC
#define PRIVATE static

#define LIST_DBG(x)

typedef unsigned long GEN_LIST_HANDLE;
typedef void* DATA_HANDLE;


/* Function prototype used by Gen_List for sorting, should be implemented
   by the caller,
   This function is supposed to send back these return values,

               Condition                           Return_Value
    1) pDataHandle_1 > pDataHandle_2                   +1

    2) pDataHandle_1 = pDataHandle_2                    0

    3) pDataHandle_1 < pDataHandle_2                   -1

*/


typedef enum _list_status
{
    LIST_STATUS_OK,
    LIST_STATUS_INVALID_PARAM,
    LIST_STATUS_OUT_OF_MEMORY,
    LIST_STATUS_NOT_OK,
    LIST_STATUS_ELEM_OUT_OF_RANGE,
    LIST_STATUS_DUPLICATE_ELEM
}LIST_STATUS;


typedef enum _list_obj_state
{
    LIST_OBJ_STATE_FREE         = 0,
    LIST_OBJ_STATE_ALLOCATED
}LIST_OBJ_STATE;

typedef enum _list_property
{
    LIST_PROPERTY_AUTO_SORTED,
    LIST_PROPERTY_AUTO_UNSORTED,
}LIST_PROPERTY;


typedef enum _list_sort_order
{
    LIST_SORT_ORDER_DEFAULT,
    LIST_SORT_ORDER_ASC,
    LIST_SORT_ORDER_DESC
}LIST_SORT_ORDER;

typedef enum _list_insert_options
{
    LIST_INSERT_OPTIONS_COPY_DATA,      /* This flag says that data given should be copied */
    LIST_INSERT_OPTIONS_DONT_COPY_DATA  /* Directly use the data ptr given, no need to copy, for performance reason */
}LIST_INSERT_OPTIONS;


typedef enum _list_data_type
{
    LIST_DATATYPE_DATA,
    LIST_DATATYPE_USER_PRIVATE_DATA
}LIST_DATA_TYPE;

typedef enum _list_deletion_source
{
    LIST_DELETION_SOURCE_OVER_FLOW,
    LIST_DELETION_SOURCE_LIST_DISTRUCTION
}LIST_DELETION_SOURCE;

typedef unsigned int (*get_data_size_fn) (LIST_DATA_TYPE data_type);

typedef int (*data_compare_fn)( DATA_HANDLE pDataHandle_1,          /* I hope we have to compare only the data and never ever privateData */
                                DATA_HANDLE pPrivateDataHandle_1,
                                DATA_HANDLE pDataHandle_2,
                                DATA_HANDLE pPrivateDataHandle_2,
                                uint32_t sort_field,
                                uint32_t compareFnCntx,
                                GSA_SEARCH_LANGUAGE search_lang);


/* Function prototype used by Gen_List to allocate memory for data storage
   This is done to make use of the client's memory for client's operations,
   this is to obviate the List_manager from using memory APIs directly */
typedef void* (*mem_allocator)( unsigned int size );

/* Function prototype used by Gen_List to free memory allocated for data storage */
typedef void (*mem_release)( DATA_HANDLE handle );

/* Function prototype used by Gen_List to copy the data given by the client,
   this avoids the problem of knowing and copying the pointers in the node */
typedef int (*copy_client_data)( DATA_HANDLE    dest_node,
                                 DATA_HANDLE    source_node,
                                 LIST_DATA_TYPE data_type,
                                 int            data_type_token );

/* Function prototype used by Gen_List to free memory allocated for data storage */
typedef void (*data_delete_notify)( int data_index,
                                    DATA_HANDLE data_deleted,
                                    DATA_HANDLE userPrivateData,
                                    LIST_DELETION_SOURCE deletion_source,
                                    void *notify_user_cntx);


typedef struct _gen_list_config_info
{
    unsigned int    max_capacity;
    uint32_t        sort_field;      /* This field will be passed to the Compare Func, This field will
                                                   be used only if the list is set as auto sort list */
    uint32_t        compare_cntx;
    bool            remove_duplicate;   /* This flag indicates whether we need to remove the duplicate results or not */
    LIST_PROPERTY   default_list_property;
    LIST_SORT_ORDER sort_order;                 /* Valid only if its a sorted list */
    GSA_SEARCH_LANGUAGE search_lang;
}GEN_LIST_CONFIG_INFO;


/* Function pointers registered by the client with the Gen_List for handling
   data */
typedef struct _gen_list_data_handlers
{
    get_data_size_fn    get_data_size;
    data_compare_fn     compare_func;
    copy_client_data    client_data_copier;
    mem_allocator       clientMalloc;
    mem_release         clientFree;
 }GEN_LIST_DATA_HANDLERS;

typedef struct _gen_list_notify_cbs
{
    data_delete_notify  client_DeleteNotifyCB;
    /*Add here any other event notifications required later*/
}GEN_LIST_NOTIFY_CBS;

typedef struct _data_node
{
    DATA_HANDLE data;
    DATA_HANDLE private_data;
    /*Any any more fields required here*/
}DATA_NODE;


/* List Object */
typedef struct _list_obj
{
    LIST_OBJ_STATE          state;

    DATA_NODE               *hash_table;
    GEN_LIST_DATA_HANDLERS  data_handler;   /* Registered Functions */
    GEN_LIST_NOTIFY_CBS     notify_cbs;     /* Notification functions registered by client */
    GEN_LIST_CONFIG_INFO    config_info;    /* Max elements to be stored, more
                                               elements will be deleted, ruthlessly :) */
    unsigned int            data_count;     /* Number of elements in the list */
#ifdef __DEBUG__
	int *value_stored;
#endif

}GEN_LIST_OBJ;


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
LIST_STATUS LIST_API_CreateList ( const GEN_LIST_DATA_HANDLERS *hada_handling_function,
                                  const GEN_LIST_NOTIFY_CBS    *notify_cbs,
                                  const GEN_LIST_CONFIG_INFO   *config_info,
                                  GEN_LIST_HANDLE        *list_handle );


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
LIST_STATUS LIST_API_DestroyList ( GEN_LIST_HANDLE list_handle );


/*******************************************************************************
*
*    Function Name : LIST_API_DestroySkippedData
*    Description      : This function will delete all the result nodes which were skipped from the aggregated result. Failing
*                           to do so will create memory leaks.
*    Parameters      : list_handle - GSA temporary list handle with the required result elements.
                             skip_index - Number of elements skipped from this temp list.
*    Changes          :
*    Returns           : void
******************************************************************************/
void LIST_INT_DestroySkippedData ( GEN_LIST_HANDLE list_handle, uint32_t skip_index );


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
/*
LIST_STATUS LIST_API_InsertData ( GEN_LIST_HANDLE       list_handle,
                                  DATA_HANDLE           pDataHandle,
                                  unsigned int          data_size,
                                  LIST_INSERT_OPTIONS   insert_options );
*/
LIST_STATUS LIST_API_InsertData ( GEN_LIST_HANDLE       list_handle,
                                  DATA_HANDLE           pDataHandle,
                                  DATA_HANDLE           pUserPrivateData,
                                  void                  *notify_user_cntx,
                                  LIST_INSERT_OPTIONS   insert_options );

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
LIST_STATUS LIST_API_Sort ( GEN_LIST_HANDLE       list_handle,
                            int sort_field );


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
LIST_STATUS LIST_API_Filter ( GEN_LIST_HANDLE       inputListHandle,
                              int field_field,
                              GEN_LIST_HANDLE       *outputListHandle );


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
LIST_STATUS LIST_API_PurgeData (GEN_LIST_HANDLE list_handle);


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
LIST_STATUS LIST_API_GetFromIndex ( GEN_LIST_HANDLE       list_handle,
                                    DATA_HANDLE           pDataHandle,
                                    DATA_HANDLE           pUserPrivateData,
                                    int data_index);



LIST_STATUS LIST_INT_InsertAtLocation ( GEN_LIST_OBJ         *list_obj,
                                        DATA_HANDLE          pDataHandle,
                                        DATA_HANDLE          pUserPrivateData,
                                        int                  insert_loc,
                                        void                 *notify_user_cntx,
                                        LIST_INSERT_OPTIONS  insert_options );

LIST_STATUS LIST_API_GetListCount( GEN_LIST_HANDLE list_handle,
                                   uint32_t *pCount);

GEN_LIST_OBJ* LIST_API_GetListObjInstance(GEN_LIST_HANDLE list_handle);

#endif
