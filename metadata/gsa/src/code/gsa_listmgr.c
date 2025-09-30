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
*  Task/Module Name    : API Implementation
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
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/

#include <string.h>
#include "system_common.h"
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemtime.h"


#include "gsa_types.h"
#include "gsa.h"
#include "gsa_api.h"
#include "gsa_int.h"
#include "gsa_mem_port.h"
#include "gsa_sessmgr.h"
#include "gsa_list.h"
#include "gsa_util.h"
#include "gsa_listmgr.h"
#include "gsa_pluginmgr.h"
#include "gsa_parammgr.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/


/* Defines */
#define GSA_LISTMGR_MAX_SUBLIST               (GSA_MAX_NUM_OF_PLUGINS)    /* Should be equal to max_plugins handled by pluginmgr */

#define GSA_MAX_LISTMGR_INSTANCE              (GSA_MAX_SEARCH_SESSIONS)
#define GSA_LISTMGR_CACHE_SIZE                (0U)     /* Defines the caching limit */

#define GSA_LISTMGR_MAX_RETRIEVE_SIZE         (50U)

#define GSA_MAX_LISTMGR_AUTOCOMPLETE_INSTANCE (GSA_MAX_AUTOCOMPLETE_SESSIONS)

#define GSA_IS_ATTRIB_SET(ATTRIB, FLAG) (((FLAG) == ((FLAG) & (ATTRIB)))? 1: 0)
extern DIAG_LOG_uiSegmentId_t g_gsaDiagSegId;
extern SYSTEMUTIL_CTX_Context g_gsa_context;
extern int32_t g_gsa_max_skip_count;

/* Structures definitions */
typedef enum _gsa_sublist_property
{
    GSA_SUBLIST_PROPERTY_INVALID,
    GSA_SUBLIST_PROPERTY_SORTED,
    GSA_SUBLIST_PROPERTY_UNSORTED
}GSA_SUBLIST_PROPERTY;

/* Cache overlap type */
typedef enum _gsa_listmgr_cache_overlap_type
{
    GSA_LISTMGR_CACHE_OVERLAP_TYPE_TOP_NO_OVERLAP,
    GSA_LISTMGR_CACHE_OVERLAP_TYPE_TOP_PARTIAL_OVERLAP,
    GSA_LISTMGR_CACHE_OVERLAP_TYPE_FULL_OVERLAP,
    GSA_LISTMGR_CACHE_OVERLAP_TYPE_END_PARTIAL_OVERLAP,
    GSA_LISTMGR_CACHE_OVERLAP_TYPE_END_NO_OVERLAP,
}GSA_LISTMGR_CACHE_OVERLAP_TYPE;

/* This is used as user_cntx for LIST_INSERT_API */
typedef enum _gsa_listmgr_gen_list_user_cntx_type
{
    GSA_LISTMGR_GEN_LIST_USER_CNTX_TYPE_INVALID,
    GSA_LISTMGR_GEN_LIST_USER_CNTX_TYPE_RETRIEVE_INFO
}GSA_LISTMGR_GEN_LIST_USER_CNTX_TYPE;


typedef enum _gsa_int_listmgr_private_data_type
{
    GSA_INT_LISTMGR_PRIVATE_DATA_TYPE_INVALID,
    GSA_INT_LISTMGR_PRIVATE_DATA_TYPE_RETRIEVE
}GSA_INT_LISTMGR_PRIVATE_DATA_TYPE;

/* Structures definitions */
/* Got to share this with the Pluginmgr !!! */
typedef struct _gsa_sublist_info
{
    uint32_t             sublist_id;            /* Should I use int32_t instead? */
    int32_t              next_index;
    int32_t              prev_index;
    uint32_t             num_results;           /* results to be retreived */
    uint32_t             total_result_count;    /*Total result count from each plugin*/
    uint32_t             result_available_skip; /*Total result available from each plugin to perform the skip*/
    GSA_SUBLIST_PROPERTY sublist_property;
    GSA_PLUGINMGR_SUBLIST_STATE state;
    GSA_BOOLEAN          update_indices;        /* Indicates whether plugin indices be updated or not */
}GSA_SUBLIST_INFO;


typedef struct _gsa_listmgr_sub_lists
{
    GSA_SUBLIST_INFO sublist_info[GSA_LISTMGR_MAX_SUBLIST];  /* List of all the sublists */
    uint32_t         num_sublists;
}GSA_LISTMGR_SUB_LISTS;


typedef struct _gsa_list_cache_info
{
    GEN_LIST_HANDLE list_handle;
    int16_t        index_low;
    int16_t        index_high;
}GSA_LIST_CACHE_INFO;


typedef struct _gsa_listmgr_list_property
{
    GSA_LISTMGR_INITDATA property;
}GSA_LISTMGR_LIST_PROPERTY;


typedef struct _gsa_listmgr_list_state
{
    uint32_t                        start_index; /* Start index of current retrieval (CQ01143779) */
    uint32_t                        end_index;   /* End index of current retrieval   (CQ01143779) */
    GSA_LISTMGR_SUBLIST_STATE     listmgr_state;   /* maintain list mgr state*/
    /* Add any other state info reqd here */
}GSA_lISTMGR_LIST_STATE;


typedef struct _gsa_listmgr_obj
{
    GSA_INT_AVAILABILITY        status;
    GSA_lISTMGR_LIST_STATE      state;
    GSA_LISTMGR_SUB_LISTS       sub_lists;
    GSA_LISTMGR_LIST_PROPERTY   list_property;
    GSA_LIST_CACHE_INFO         cache;
    uint32_t                    num_elems; /* Number of elements requested by the application.*/
    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION retrieval_direction; /* Direction of retreival. Initialised with DIRECTION_UNDEF initially */
    int32_t                     skip_count;  /* Skip count requested by application. Before making retrieval request to plugin, this is updated with 0.*/
    GEN_LIST_HANDLE             aggregation_list_handle; /* Initialised with GSA_INVALID_HANDLE and is used to store temproray results from plugin */
    GSA_INT_LISTMGR_GEN_LIST_USER_CNTX retrieve_user_cntx; /* Initialised with zero. This is used to store retrieval related gsa list context */
    GSA_LISTMGR_SORT_INFO       sort_info; /* Initialised with zero. This is used to store sort related context information */
    uint32_t                    sublist_num_skipped[GSA_MAX_NUM_OF_PLUGINS];
}GSA_LISTMGR_OBJ;

typedef struct _list_mgr_cache_data_info
{/* This will be used to track the sub_list indices associated with cached results */
 /* OR -- Should cache just have start & end indices of all the sublists in one copy???
    Let this work first... */
    GSA_LISTMGR_SUB_LISTS sublist_state;
}LIST_MGR_CACHE_DATA_INFO;

typedef struct _gsa_int_listmgr_retrieve_private_data
{
    int sublist_index;
    int result_index;
}GSA_INT_LISTMGR_RETRIEVE_PRIVATE_DATA;


typedef struct _gsa_int_listmgr_private_data
{
    GSA_INT_LISTMGR_PRIVATE_DATA_TYPE type;
    union
    {
        GSA_INT_LISTMGR_RETRIEVE_PRIVATE_DATA retrieve_private_data;
    }data;
}GSA_INT_LISTMGR_PRIVATE_DATA;

/* AutoComplete instance */
typedef struct _gsa_listmgr_autocomplete_instance
{
    GSA_INT_AVAILABILITY    availability;
    GSA_LISTMGR_AUTOCOMPLETE_CONFIG config_info;
}GSA_LISTMGR_AUTOCOMPLETE_INSTANCE;


#ifdef _GSA_ENABLE_TIME_TRACES_
extern RETRIVE_TIMING     g_retrieve_time;
#endif
/* externs if any */


/* Global Variable declarations */
static GSA_LISTMGR_OBJ f_listmgr_obj[GSA_MAX_LISTMGR_INSTANCE];
static GSA_LISTMGR_AUTOCOMPLETE_INSTANCE  f_listmgr_autocomplete_instance[GSA_MAX_LISTMGR_AUTOCOMPLETE_INSTANCE];

/* Local functions prototypes */
static GSA_BASIC_STATUS GSA_INT_ListMgr_CreateList( GEN_LIST_HANDLE *list_handle,
                                                    uint32_t max_capacity,
                                                    const GSA_LISTMGR_SORT_CRITERIA_LIST *sort_criteria,
                                                    uint32_t compare_cntx,
                                                    GSA_SEARCH_LANGUAGE search_lang);

static GSA_BASIC_STATUS GSA_INT_ListMgr_CreateListAutoComplete(GEN_LIST_HANDLE *list_handle,
                                                               const GSA_LISTMGR_AUTOCOMPLETE_CONFIG *ac_config_info);

static GSA_BASIC_STATUS GSA_INT_LISTMGR_ListStatusConvert (LIST_STATUS status);

static int GSA_INT_LISTMGR_DataCmpCB( DATA_HANDLE pDataHandle_1,
                                      DATA_HANDLE pPrivateDataHandle_1,
                                      DATA_HANDLE pDataHandle_2,
                                      DATA_HANDLE pPrivateDataHandle_2,
                                      uint32_t sort_field,
                                      uint32_t compareFnCntx,
                                      GSA_SEARCH_LANGUAGE search_lang);
static int GSA_INT_LISTMGR_DataCopyCB_func( DATA_HANDLE dest_node,
                                       DATA_HANDLE source_node,
                                       LIST_DATA_TYPE data_type,
                                       int data_type_token );

static void data_delete_notifyCB_func( int data_index,
                                       DATA_HANDLE data_deleted,
                                       DATA_HANDLE userPrivateData,
                                       LIST_DELETION_SOURCE list_deletion_source,
                                       void *notify_user_cntx );

static unsigned int get_data_size_CB (LIST_DATA_TYPE data_type);

GSA_BASIC_STATUS GSA_LISTMGR_INT_UpdateSublistIndices( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                       GSA_LISTMGR_OBJ *l_list_obj,
                                                       const GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *l_retrieve_user_cntx,
                                                       GSA_PLUGINMGR_INSTANCE plugin_mgr_handle,
                                                       int32_t skip_count);

static GSA_BASIC_STATUS GSA_LISTMGR_INT_UpdateSublistIndicesAfterSkip( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                           GSA_LISTMGR_OBJ *l_list_obj,
                                                           const GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *l_retrieve_user_cntx,
                                                           GSA_PLUGINMGR_INSTANCE plugin_mgr_handle);

static GSA_BASIC_STATUS GSA_INT_LISTMGR_CheckRequiredNumResults( GSA_LISTMGR_OBJ *list_obj,
                                                                 uint32_t num_results_reqd,
                                                                 GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                                 GSA_PLUGINMGR_INSTANCE pluginmgr_hndl );

static GSA_BASIC_STATUS GSA_LISTMGR_INT_UpdateIndices( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                               GSA_LISTMGR_OBJ *l_list_obj,
                                               uint32_t *pStart_index,
                                               uint32_t num_elems,
                                               GSA_PLUGINMGR_INSTANCE plugin_mgr_handle,
                                               int32_t skip_count);

static void GSA_LISTMGR_INT_CalculateSkipIndex(GEN_LIST_HANDLE list_handle, GSA_LISTMGR_OBJ *l_list_obj, uint32_t skip_count);


static int GSA_INT_LISTMGR_ResultElemComp( DATA_HANDLE pDataHandle_1,
                                      DATA_HANDLE pDataHandle_2,
                                      int sort_field,
                                      const GSA_LISTMGR_SORT_INFO *p_sort_info,
                                      GSA_SEARCH_LANGUAGE search_lang);

static GSA_BASIC_STATUS GSA_INT_LISTMGR_GetSublistTotalCount(GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                                uint32_t sublist_id,
                                                                uint32_t *count);


static GSA_BASIC_STATUS GSA_INT_LISTMGR_GetState(GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                    GSA_LISTMGR_SUBLIST_STATE *state);


static GSA_BASIC_STATUS GSA_INT_LISTMGR_InsertACResultsToList( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                               GSA_LISTMGR_AUTOCOMPLETE_CONFIG auto_config_info,
                                                               const uint32_t *sublist_ids,
                                                               uint32_t num_sublists,
                                                               GSA_SYSTEM_STRING *next_char_set,
                                                               uint32_t *max_results_avail,
                                                               uint32_t reqd_count );
static GSA_LISTMGR_SORT_CRITERIA_LIST * GSA_INT_LISTMGR_GetListmgrSortCriteriaInstance(GSA_LISTMGR_INSTANCE handle);

static GSA_LISTMGR_AUTOCOMPLETE_INSTANCE * GSA_INT_LISTMGR_GetListmgrAutocompleteInstance(GSA_LISTMGR_INSTANCE handle);

static GSA_LISTMGR_SORT_INFO * GSA_INT_LISTMGR_GetListmgrSortInfoInstance(GSA_LISTMGR_INSTANCE handle);

static GSA_LISTMGR_OBJ * GSA_INT_LISTMGR_GetListmgrObjInstance(GSA_LISTMGR_INSTANCE handle);

static uint32_t GSA_INT_LISTMGR_GetExtParamBagIntProperty(GSA_RESULT_EXT_FIELD_PARAMETER_BAG ext_pb_handle,
                                                          GSA_PARAM_TYPE int_param_type,
                                                          GSA_RESULT_ELEMENT_TYPE result_type);

static GSA_BASIC_STATUS GSA_LISTMGR_INT_PrepareRetrieveResults( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                         GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                         GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                         int32_t skip_count,
                                                         uint32_t num_elems,
                                                         bool multiple_plugin_wth_skip,
                                                         GSA_SEARCH_RESULT_RETRIEVAL_STATUS *plist_status);

static GSA_BASIC_STATUS GSA_LISTMGR_INT_AggregateSearchResult(GSA_LISTMGR_INSTANCE listmgr_handle,
                                                       uint32_t l_index,
                                                       GSA_RESULT_SYSTEM_DLIST result_dlist,
                                                       GEN_LIST_HANDLE  list_handle,
                                                       GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *list_user_ctx);

static GSA_BASIC_STATUS GSA_LISTMGR_INT_CreateTempListForSorting(GSA_LISTMGR_INSTANCE listmgr_handle,
                                                          GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                          uint32_t num_elems,
                                                          GEN_LIST_HANDLE  *list_handle,
                                                          GSA_LISTMGR_SORT_INFO *sort_info);

static GSA_BASIC_STATUS GSA_LISTMGR_INT_PrepareRetrieveResultsNotify(GSA_LISTMGR_INSTANCE listmgr_instance,
                                                   GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                   GEN_LIST_HANDLE  list_handle,
                                                   const GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *list_user_ctx,
                                                   GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                   int32_t skip_count,
                                                   uint32_t *pStart_index,
                                                   uint32_t *pNum_elems,
                                                   GSA_RESULT_SYSTEM_DLIST *result_list,
                                                   uint32_t skip_index,
                                                   bool multiple_plugin_wth_skip);

static GSA_BASIC_STATUS GSA_LISTMGR_INT_CalculateListLengthAndSkipValue( GSA_LISTMGR_OBJ *list_obj,
                                                              GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                              uint32_t num_results_reqd,
                                                              int32_t skip_count,
                                                              uint32_t *list_length,
                                                              uint32_t *skip_value);

static void GSA_LISTMGR_INT_CalculateForwardDirectionSkip( const GSA_LISTMGR_OBJ *list_obj,
                                                              int32_t *skip_count,
                                                              int32_t num_results,
                                                              int32_t *new_skip_value);

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_CreateInstance
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_CreateInstance ( GSA_LISTMGR_INSTANCE *listmgr_handle,
                                              const GSA_LISTMGR_INITDATA *init_data )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GEN_LIST_HANDLE  l_list_handle = GSA_INVALID_HANDLE;
    uint32_t l_index = 0U;
    uint8_t source_index = 0U;

    GSA_DBG_ENTER(("GSA_LISTMGR_CreateInstance"));

    if( NULL != listmgr_handle )
    {
        for( l_index = 0U; l_index < GSA_MAX_LISTMGR_INSTANCE; l_index++)
        {
            if( f_listmgr_obj[l_index].status == GSA_FREE )
            {
            /*Fill the sort info */
                f_listmgr_obj[l_index].sort_info.list_order_type = GSA_LISTMGR_GEN_LIST_ORDER_NORMAL;
                f_listmgr_obj[l_index].sort_info.search_lang = init_data->lang;
                f_listmgr_obj[l_index].sort_info.source_ordering_info.num_sources =
                            init_data->source_ordering_info.num_sources;
                for(source_index = 0U;
                    source_index < init_data->source_ordering_info.num_sources;
                                                            source_index ++)
                {
                    f_listmgr_obj[l_index].sort_info.source_ordering_info.source[source_index] =
                        init_data->source_ordering_info.source[source_index];
                }

                /* This will be filled later... in the if block below */
                status = GSA_INT_ListMgr_CreateList( &l_list_handle,
                                                     GSA_LISTMGR_MAX_RETRIEVE_SIZE,
                                                     &(f_listmgr_obj[l_index].list_property.property.list_sort_criteria),
                                                     l_index + 1U,
                                                     init_data->lang);
                if( GSA_STATUS_OK == status )
                {
                    status = GSA_STATUS_OK;
                    f_listmgr_obj[l_index].status                   = GSA_ALLOCATED;
                    /* Initialize the cache */
                    f_listmgr_obj[l_index].cache.index_low          = -1;
                    f_listmgr_obj[l_index].cache.index_high         = -1;
                    f_listmgr_obj[l_index].cache.list_handle        = l_list_handle;

                    /* List property */
                   (void)GSA_PORT_memcpy( &(f_listmgr_obj[l_index].list_property.property),
                                     init_data,
                                     sizeof(GSA_LISTMGR_INITDATA) );

                    /* Initialize ListState */
                    f_listmgr_obj[l_index].state.start_index        = 0U;
                    f_listmgr_obj[l_index].state.end_index          = 0U;
                    /* Initialize sublist info */
                    f_listmgr_obj[l_index].sub_lists.num_sublists   = 0U;
                    f_listmgr_obj[l_index].state.listmgr_state      = GSA_LISTMGR_SUBLIST_STATE_UNDEF;

                    f_listmgr_obj[l_index].num_elems            = 0;
                    f_listmgr_obj[l_index].retrieval_direction  = GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_UNDEF;
                    f_listmgr_obj[l_index].skip_count           = 0;

                    (void)GSA_PORT_memset(&(f_listmgr_obj[l_index].aggregation_list_handle),0, sizeof(GEN_LIST_HANDLE));
                    (void)GSA_PORT_memset(&(f_listmgr_obj[l_index].retrieve_user_cntx),0, sizeof(GSA_INT_LISTMGR_GEN_LIST_USER_CNTX));

                    /*Adding 1 in order to not have handle as INVALID_HANDLE as index can hae a value zero which is
                    the default value given to an INVALID_HANDLE*/
                    (*listmgr_handle) = l_index + 1U;
                }
                break;
            }
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_DestroyInstance
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_DestroyInstance( GSA_LISTMGR_INSTANCE handle )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_LISTMGR_OBJ *l_listmgr = NULL;
    LIST_STATUS gsa_list_status;

    l_listmgr = GSA_INT_LISTMGR_GetListmgrObjInstance(handle);

    if( NULL != l_listmgr )
    {
        status = GSA_STATUS_OK;

        l_listmgr->status = GSA_FREE;
        gsa_list_status = LIST_API_DestroyList( l_listmgr->cache.list_handle );
        gsa_list_status = gsa_list_status;

        l_listmgr->cache.list_handle       = GSA_INVALID_HANDLE;
        l_listmgr->cache.index_low         = -1;
        l_listmgr->cache.index_high        = -1;

        l_listmgr->sub_lists.num_sublists  = 0U;

        l_listmgr->state.start_index                            = 0U;
        l_listmgr->state.end_index                              = 0U;

        l_listmgr->sort_info.source_ordering_info.num_sources   = 0U;
        /* Clean-up */
    }
    return status;
}

GSA_BASIC_STATUS GSA_LISTMGR_DestroyAutoCompleteInstance (GSA_LISTMGR_INSTANCE handle)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    uint32_t l_index = 0U;
    LIST_STATUS gsa_list_status;
    GSA_LISTMGR_AUTOCOMPLETE_INSTANCE* listmgr_autocomplete_instance = NULL;

    GSA_DBG_ENTER(("GSA_LISTMGR_DestroyAutoCompleteInstance"));

    listmgr_autocomplete_instance = GSA_INT_LISTMGR_GetListmgrAutocompleteInstance(handle);

    GSA_DBG_INFO(("Value of listmgr_instance = %d", handle));

    if( (GSA_LISTMGR_INSTANCE)NULL != handle )
    {
        for( l_index = 0U; l_index < GSA_MAX_LISTMGR_AUTOCOMPLETE_INSTANCE; l_index++ )
        {
            if(( listmgr_autocomplete_instance == &f_listmgr_autocomplete_instance[l_index]) &&
               ( GSA_ALLOCATED == f_listmgr_autocomplete_instance[l_index].availability ))
            {
                status = GSA_STATUS_OK;

                /*deletes the collating general result list */
                if(GSA_INVALID_HANDLE != f_listmgr_autocomplete_instance[l_index].config_info.sort_list_handle)
                {
                    gsa_list_status = LIST_API_DestroyList( f_listmgr_autocomplete_instance[l_index].config_info.sort_list_handle );

                    status = GSA_INT_LISTMGR_ListStatusConvert( gsa_list_status );

                    f_listmgr_autocomplete_instance[l_index].config_info.sort_list_handle = GSA_INVALID_HANDLE;

                    GSA_DBG_INFO(("sort handle destroyed status = %u", status));
                }

                memset( &f_listmgr_autocomplete_instance[l_index].config_info,
                        0,
                        sizeof(GSA_LISTMGR_AUTOCOMPLETE_CONFIG) );

                f_listmgr_autocomplete_instance[l_index].availability = GSA_FREE;
                break;
            }
        }
    }

    GSA_DBG_EXIT((status));
    return status;
}


/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_LISTMGR_CheckRequiredNumResults( GSA_LISTMGR_OBJ *list_obj,
                                                                 uint32_t num_results_reqd,
                                                                 GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                                 GSA_PLUGINMGR_INSTANCE pluginmgr_hndl )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_OK;
    GSA_SUBLIST_INFO *l_sublist_info = NULL;
    uint32_t l_index;
    uint32_t count = 0U;

    if(GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT == direction )
    {/* Need to check for only the next retrieval as the previous results will
        always be available */

        for( l_index = 0U; l_index < list_obj->sub_lists.num_sublists; l_index++)
        {
            l_sublist_info = &(list_obj->sub_lists.sublist_info[l_index]);
            count  = 0U;

            gsa_status = GSA_PLUGINMGR_GetSublistState( pluginmgr_hndl,
                                           l_sublist_info->sublist_id,
                                           &(l_sublist_info->state));

            gsa_status = GSA_PLUGINMG_GetSublistResultCount( pluginmgr_hndl,
                                                    l_sublist_info->sublist_id,
                                                    &count );
            gsa_status = gsa_status;
            l_sublist_info->total_result_count = count;
            if( GSA_PLUGINMGR_SUBLIST_STATE_INCOMPLETE == l_sublist_info->state )
            {
                if(count < ((uint32_t)l_sublist_info->next_index + num_results_reqd))
                {
                    status = GSA_STATUS_NOT_OK;
                    break;  /* Failed even if one of the sublist doesn't have it */
                }
            }
            else
            {/* Complete lists could be used always to retrieve results as count is
                constant */
                status = GSA_STATUS_OK;
            }
        }
    }
    else if(GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV == direction )
    {
        for( l_index = 0U; l_index < list_obj->sub_lists.num_sublists; l_index++)
        {
            l_sublist_info = &(list_obj->sub_lists.sublist_info[l_index]);

            gsa_status = GSA_PLUGINMGR_GetSublistState( pluginmgr_hndl,
                                           l_sublist_info->sublist_id,
                                           &(l_sublist_info->state));

            gsa_status = GSA_PLUGINMG_GetSublistResultCount( pluginmgr_hndl,
                                                    l_sublist_info->sublist_id,
                                                    &count );
            l_sublist_info->total_result_count = count ;
            status = GSA_STATUS_OK;
        }
    }
    else
    {
        status = GSA_STATUS_NOT_OK;
    }

    return status;
}


/****************************************************************************
*
*  Function Name : GSA_LISTMGR_INT_CalculateIndices
*
******************************************************************************/
/*!
*  \brief : Calculate start index of plug-in and number of elements to be
*           retrieved from the plug-in
*
*  \param[in] : GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction  : Direction or retrieval
*  \param[in] : GSA_PLUGINMGR_INSTANCE pluginmgr_hndl           : Pluginmgr handle
*  \param[in] : uint32_t num_results_reqd                       : number of elements required
*  \param[in/out] :GSA_SUBLIST_INFO *sublist_info               : Plug-in information
*  \param[out]: int32_t *start_index                            : Start index of Plug-in
*  \param[in] : int32_t skip_count                              : skip_count
*  \param[in] : bool multiple_plugin_wth_skip                              : Flag indicating whether its a single plugin
*                                                                             or multiple plugin environment.
*  \return    : GSA_STATUS_OK    : Success
*               !(GSA_STATUS_OK) : Failure
******************************************************************************/
static GSA_BASIC_STATUS GSA_LISTMGR_INT_CalculateIndices( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                          GSA_SUBLIST_INFO *sublist_info,
                                                          int32_t *start_index,
                                                          uint32_t num_results_reqd,
                                                          GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                          int32_t skip_count,
                                                          bool multiple_plugin_wth_skip)
{
    GSA_BASIC_STATUS            status = GSA_STATUS_NOT_OK;
    uint32_t                    max_sublist_results = 0;
    int32_t                     prev_index = 0;
    GSA_CAROUSEL_MODE           crousel_mode = GSA_CAROUSEL_MODE_OFF;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_CalculateIndices"));

    /* Null check */
    if((NULL != start_index) && (NULL != sublist_info))
    {
        /* This is intialised to zero, hence this holds zero value incase of error */
        sublist_info->num_results = 0;

        /* In case of multiple plugin with skip count, as per our logic the skip count value has to be zero while calculating the start index.
                 This is only in case if the skip count is a positive value. If its a negative value it is maintained as it is. Also in a multi-plugin environment,
                 if the skip count is specified then the total number of elements requested will be the actual number of elements plus the skip count*/
        if(multiple_plugin_wth_skip == true)
        {
            if(skip_count > GSA_ZERO_SKIP_VALUE)
            {
                num_results_reqd = (num_results_reqd + skip_count);
                skip_count = 0;
            }
            else
            {
                num_results_reqd = (num_results_reqd + (skip_count * -1));
            }
        }

        if( GSA_STATUS_OK != (status = GSA_PLUGINMGR_INT_GetCarouselMode(pluginmgr_hndl, &crousel_mode)) )
        {
            GSA_DBG_ERROR(("GetCarouselMode failed"));
        }
        else if( GSA_STATUS_OK != (status = GSA_PLUGINMG_GetSublistResultCount(pluginmgr_hndl, sublist_info->sublist_id, &max_sublist_results)) )
        /*CQ 966881: The number of results returned by a plugin for each iteration of
        result retrieval, should  not exceed the total available results of the plugin*/
        {
            GSA_DBG_ERROR(("GSA_PLUGINMG_GetSublistResultCount failed = %d",status));
        }
        else if(GSA_ZERO_NUMBER_OF_RESULTS == max_sublist_results)/* max_sublist_results should be non-zero */
        {
            GSA_DBG_ERROR(("Zero number of result"));
            status = GSA_STATUS_NOT_OK;
        }
        /* PluginMgr Sublist state is required, if plugin has reported unknown
        Please handle sublist_info->num_results for the particular plugin*/
        else if( GSA_STATUS_OK != (status = GSA_PLUGINMGR_GetSublistState(pluginmgr_hndl, sublist_info->sublist_id, &(sublist_info->state))) )
        {
            GSA_DBG_ERROR(("GSA_PLUGINMGR_GetSublistState failed = %d",status));
        }
        else
        {
            if( GSA_PLUGINMGR_SUBLIST_STATE_UNKNOWN != sublist_info->state)
            {
                /* If the requested result count is more than available,
                   only available results can be retrieved */
                if(num_results_reqd > max_sublist_results)
                {
                    num_results_reqd = max_sublist_results;
                }
            }
            else
            {
                /* If the state of plugin is unknown. ask plugin - number of results requested by Application*/
                GSA_DBG_INFO(("Plugin State GSA_PLUGINMGR_SUBLIST_STATE_UNKNOWN num_results_reqd = %d",num_results_reqd));
            }

            if (GSA_STATUS_OK == status)
            {
                switch(direction)
                {
                    case GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT:
                    {
                        /* Get start_index of plugin from expected next_index */
                        *start_index = sublist_info->next_index + skip_count;

                        if(GSA_CAROUSEL_MODE_ON != crousel_mode)
                        {

                            /* If index is crossing boundary, calculate the number of element can be read */
                            if((*start_index >= 0) && (max_sublist_results >= (uint32_t)*start_index))
                            {
                                if( GSA_PLUGINMGR_SUBLIST_STATE_UNKNOWN != sublist_info->state)
                                {
                                    /* If next_index is less than the max result available, check number of elements can be read */
                                    sublist_info->num_results = (max_sublist_results - (uint32_t)*start_index);

                                    if (sublist_info->num_results > num_results_reqd)
                                    {
                                        sublist_info->num_results = num_results_reqd;
                                    }
                                }
                                else
                                {
                                    /* As Plugin state is unknown , Please ask plugin for
                                        number of results requested by application
                                        max_sublist_results can not be considered as total results from that plugin*/
                                    sublist_info->num_results = num_results_reqd;
                                }
                            }
                            else
                            {
                                if((multiple_plugin_wth_skip == true) && (*start_index < 0))
                                {
                                    /* In a multi-plugin scenario with skip count, the start index can go beyond zero when the
                                                              skip value is negative. We should not ignore that plugin and need to handle it.*/
                                    *start_index = 0;
                                    sublist_info->num_results = num_results_reqd;
                                }
                                else
                                {
                                    sublist_info->num_results = 0;
                                }
                            }
                        }
                        else
                        {
                            /* Since crousel is supported, we can get retrieve the results across boundary */
                            sublist_info->num_results = num_results_reqd;

                            /* If index is crossing boundary, correct the start index */
                            *start_index = *start_index % (int32_t)max_sublist_results;

                            if(*start_index < 0)
                            {
                                /* Make the start index as positive */
                                *start_index = *start_index + max_sublist_results;
                            }
                        }
                        break;
                    }
                    case GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV:
                    {
                        sublist_info->num_results = num_results_reqd;
                        prev_index = sublist_info->prev_index - skip_count;

                        /* Get start_index of plugin from previous index and no of results required  */
                        *start_index = ((prev_index - (int32_t)num_results_reqd )+ 1);

                        if(GSA_CAROUSEL_MODE_ON != crousel_mode)
                        {
                            if( *start_index < 0)
                            {
                                if(prev_index >= 0 )
                                {
                                    *start_index = 0;
                                    sublist_info->num_results = (uint32_t)prev_index + 1U;
                                }
                                else
                                {
                                    sublist_info->num_results = 0;
                                    *start_index = 0;
                                }
                            }
                            else if (*start_index >= (int32_t)max_sublist_results)
                            {
                                /* Retrieval beyond max results available is not possible*/
                                sublist_info->num_results = 0;
                                *start_index = 0;
                            }
                            else
                            {
                                /* Valid range */
                            }
                        }
                        else
                        {
                            /* If index is crossing boundary, correct the start index */
                            *start_index = *start_index % (int32_t)max_sublist_results;

                            if( *start_index < 0)
                            {
                                /* Since carousel mode is on, it is possible to retrieve after boundary */
                                *start_index = *start_index  + max_sublist_results;
                            }
                        }
                        break;
                    }
                    default:
                    {
                        /* Debug */
                        break;
                    }
                }
            }

            GSA_DBG_INFO(("direction %d, *start_index = %d sublist_info->num_results %d, skip_count %d",
                direction,*start_index, sublist_info->num_results, skip_count));

            GSA_DBG_INFO(("sublist_info->prev_index %d, sublist_info->next_index %d, max_sublist_results %d",
                sublist_info->prev_index, sublist_info->next_index, max_sublist_results));
        }
    }
    else
    {
        GSA_DBG_ERROR(("Null input"));
    }
    GSA_DBG_EXIT((status));

    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_INT_UpdateIndices
*
******************************************************************************/
/*!
*  \brief Updating indices of GSA after result retrieval
*
*  \param[in]       : GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction : direction of retrieval
*  \param[in/out]   : GSA_LISTMGR_OBJ *l_list_obj                    : list object
*  \param[out]      : uint32_t *pStart_index                         : start index
*  \param[in]       : uint32_t num_elems                             : number of elements
*  \param[in]       : GSA_PLUGINMGR_INSTANCE plugin_mgr_handle       : plug-in manager handle
*  \param[in]       : int32_t skip_count                             : skip count
*  \return  #GSA_STATUS_OK              : success
*           Not equql to #GSA_STATUS_OK : failure
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_LISTMGR_INT_UpdateIndices( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                               GSA_LISTMGR_OBJ *l_list_obj,
                                               uint32_t *pStart_index,
                                               uint32_t num_elems,
                                               GSA_PLUGINMGR_INSTANCE plugin_mgr_handle,
                                               int32_t skip_count)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    uint32_t result_count = 0;
    int32_t l_start_index = 0;
    int32_t l_end_index = 0;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_UpdateIndices"));

    /* Null check */
    if((NULL != pStart_index) && (NULL != l_list_obj))
    {
        if( GSA_STATUS_OK != (status = GSA_PLUGINMGR_INT_GetResultCount(plugin_mgr_handle, &result_count)) )/* Get total result count */
        {
            GSA_DBG_ERROR(("GSA_PLUGINMGR_INT_GetResultCount failed = %d",status));
        }
        else if(GSA_ZERO_NUMBER_OF_RESULTS == result_count)/* result_count should be non-zero */
        {
            GSA_DBG_ERROR(("Zero number of result\n"));
            status = GSA_STATUS_NOT_OK;
        }
        /* We need to know, the state of list mgr to decide on end index and start index
        if the plugin has reported unknown we need to avoid do upper boundary check*/
        else if( GSA_STATUS_OK != (status = GSA_INT_LISTMGR_GetState(plugin_mgr_handle, &(l_list_obj->state.listmgr_state))) )
        {
            GSA_DBG_ERROR(("GSA_INT_LISTMGR_GetState failed = %d",status));
        }
        else
        {
            GSA_DBG_INFO(("direction = %d, *pStart_index = %d, num_elems = %d, result_count = %d",
                direction, *pStart_index, num_elems, result_count));

            GSA_DBG_INFO(("l_list_obj->state.start_index = %d, l_list_obj->state.end_index = %d, skip_count = %d",
                l_list_obj->state.start_index, l_list_obj->state.end_index, skip_count));


            if(0 == num_elems)/* If number of elements is zero, index update is not required */
            {
                GSA_DBG_INFO(("Number of elements to be retrieved is zero. No need to update indices"));
            }
            else if( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT == direction )
            {
                l_start_index = l_list_obj->state.end_index + skip_count;
                l_end_index   = l_list_obj->state.end_index + skip_count + num_elems;

                if(GSA_CAROUSEL_MODE_ON != l_list_obj->list_property.property.crousel_mode)
                {
                    /* If carousel mode is off, index will not exceed the upper boundary
                     * in forward direction of retrieval
                     */
                    if(l_start_index > (int32_t)result_count)
                    {
                        /* Crossing upper boundary. Retrieve only available result till the upper boundary */
                        l_list_obj->state.start_index = result_count;
                    }
                    else if(l_start_index < 0)
                    {
                        /* Crossing lower boundary. Retrieve only available from lower boundary */
                        l_list_obj->state.start_index = 0;
                    }
                    else
                    {
                        /* Proper range of start index */
                        l_list_obj->state.start_index = (uint32_t)l_start_index;
                    }

                    if(l_end_index > (int32_t)result_count)
                    {
                        /* Crossing upper boundary. Retrieve only available result till the upper boundary */
                        l_list_obj->state.end_index = result_count;
                    }
                    else if(l_end_index < 0)
                    {
                        /* Crossing lower boundary. Reset the end index */
                        l_list_obj->state.end_index = 0;
                    }
                    else
                    {
                        l_list_obj->state.end_index = (uint32_t)l_end_index;
                    }
                }
                else
                {
                    /* Carousel mode is ON, hence retrieval beyond the result boundary is possible */
                    if(l_start_index > (int32_t)result_count)
                    {
                        /* Making the start index with the range */
                        l_list_obj->state.start_index = (uint32_t)l_start_index % result_count;
                    }
                    else if(l_start_index < 0)
                    {
                        /* Make the index as +ve value
                            1. There is a possibility of getting (l_start_index < (-result_count)).
                               Modulus in negative make this value in the range of (0 to (-result_count))
                            2. Since result of the first step is negative, result_count is added to make
                               the value to +ve
                            3. There is possibility of getting zero in the first step if l_start_index is
                               multiple of result_count. After second step l_start_index becomes result_count.
                               Since the accepted range of start index is (0 to (result_count-1), one more
                               modulus operation is required.
                         */
                        l_start_index = l_start_index % (int32_t)result_count;
                        l_start_index = l_start_index + result_count;
                        l_start_index = l_start_index % (int32_t)result_count;
                        l_list_obj->state.start_index = l_start_index;
                    }
                    else
                    {
                        /* Crossing lower boundary. Retrieve only available from lower boundary */
                        l_list_obj->state.start_index = (uint32_t)l_start_index % result_count;
                    }

                    if(l_end_index > (int32_t)result_count)
                    {
                        /* Making the end index with the range */
                        l_list_obj->state.end_index = (uint32_t)l_end_index % result_count;
                    }
                    else if(l_end_index < 0)
                    {
                        /* Make the index as +ve value
                            1. There is a possibility of getting (l_end_index < (-result_count)).
                               Modulus in negative make this value in the range of (0 to (-result_count))
                            2. Since result of the first step is negative, result_count is added to make
                               the value to +ve
                            3. There is possibility of getting zero in the first step if l_end_index is
                               multiple of result_count. After second step l_end_index becomes result_count.
                               Since the accepted range of start index is (0 to (result_count-1), one more
                               modulus operation is required.
                         */
                        l_end_index = l_end_index % (int32_t)result_count;
                        l_end_index = l_end_index + result_count;
                        l_end_index = l_end_index % (int32_t)result_count;
                        l_list_obj->state.end_index = l_end_index;
                    }
                    else
                    {
                        /* Range within the boundary */
                        l_list_obj->state.end_index = (uint32_t)l_end_index % result_count;
                    }
                }
            }
            else if ( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV == direction )
            {
                l_start_index = l_list_obj->state.start_index - skip_count - num_elems;
                l_end_index   = l_list_obj->state.start_index - skip_count;

                if(GSA_CAROUSEL_MODE_ON != l_list_obj->list_property.property.crousel_mode)
                {
                    /* If carousel mode is off, index will not exceed the upper boundary
                     * in forward direction of retrieval
                     */
                    if(l_start_index > (int32_t)result_count)
                    {
                        /* Crossing upper boundary. Retrieve only available result till the upper boundary */
                        l_list_obj->state.start_index = result_count;
                    }
                    else if(l_start_index < 0)
                    {
                        /* Crossing lower boundary. Reset the end index */
                        l_list_obj->state.start_index = 0;
                    }
                    else
                    {
                        /* Proper range of start index */
                        l_list_obj->state.start_index = (uint32_t)l_start_index;
                    }

                    if(l_end_index > (int32_t)result_count)
                    {
                        /* Crossing upper boundary. Retrieve only available result till the upper boundary */
                        l_list_obj->state.end_index = result_count;
                    }
                    else if(l_end_index < 0)
                    {
                        /* Crossing lower boundary. Reset the end index */
                        l_list_obj->state.end_index = 0;
                    }
                    else
                    {
                        /* Proper range of end index */
                        l_list_obj->state.end_index = (uint32_t)l_end_index;
                    }
                }
                else
                {
                    /* Carousel mode is ON, hence retrieval beyond the result boundary is possible */
                    if(l_start_index > (int32_t)result_count)
                    {
                        /* Making the start index with the range */
                        l_list_obj->state.start_index = (uint32_t)l_start_index % result_count;
                    }
                    else if(l_start_index < 0)
                    {
                        /* Make the index as +ve value
                            1. There is a possibility of getting (l_start_index < (-result_count)).
                               Modulus in negative make this value in the range of (0 to (-result_count))
                            2. Since result of the first step is negative, result_count is added to make
                               the value to +ve
                            3. There is possibility of getting zero in the first step if l_start_index is
                               multiple of result_count. After second step l_start_index becomes result_count.
                               Since the accepted range of start index is (0 to (result_count-1), one more
                               modulus operation is required.
                         */
                        l_start_index = l_start_index % (int32_t)result_count;
                        l_start_index = l_start_index + result_count;
                        l_start_index = l_start_index % (int32_t)result_count;
                        l_list_obj->state.start_index = l_start_index;
                    }
                    else
                    {
                        /* Range within the boundary */
                        l_list_obj->state.start_index = (uint32_t)l_start_index % result_count;
                    }

                    if(l_end_index > (int32_t)result_count)
                    {
                        /* Making the end index with the range */
                        l_list_obj->state.end_index = (uint32_t)l_end_index % result_count;
                    }
                    else if(l_end_index < 0)
                    {
                        /* Make the index as +ve value
                            1. There is a possibility of getting (l_end_index < (-result_count)).
                               Modulus in negative make this value in the range of (0 to (-result_count))
                            2. Since result of the first step is negative, result_count is added to make
                               the value to +ve
                            3. There is possibility of getting zero in the first step if l_end_index is
                               multiple of result_count. After second step l_end_index becomes result_count.
                               Since the accepted range of start index is (0 to (result_count-1), one more
                               modulus operation is required.
                         */
                        l_end_index = l_end_index % (int32_t)result_count;
                        l_end_index = l_end_index + result_count;
                        l_end_index = l_end_index % (int32_t)result_count;
                        l_list_obj->state.end_index = l_end_index;
                    }
                    else
                    {
                        /* Range within the boundary */
                        l_list_obj->state.end_index = (uint32_t)l_end_index % result_count;
                    }
                }
            }
            else
            {
                GSA_DBG_ERROR(("The Result retreival direction is %d which is not proper",direction));
            }

            if((GSA_STATUS_OK == status) && (0 != num_elems))
            {
                *pStart_index = l_list_obj->state.start_index;

                 GSA_DBG_INFO(("direction = %d, *pStart_index = %d, num_elems = %d, result_count = %d",
                     direction, *pStart_index, num_elems, result_count));

                 GSA_DBG_INFO(("l_list_obj->state.start_index = %d, l_list_obj->state.end_index = %d",
                     l_list_obj->state.start_index, l_list_obj->state.end_index));
            }
        }
    }
    else
    {
        GSA_DBG_ERROR(("Null input"));
    }

    GSA_DBG_EXIT((status));

    return status;
}


/****************************************************************************
*
*  Function Name : GSA_LISTMGR_INT_UpdateSublistIndices
*
******************************************************************************/
/*!
*  \brief Updating indices of sublist (plugin)
*
*  \param[in]  : GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction : direction of retrieval
*  \param[in/out] : GSA_LISTMGR_OBJ *l_list_obj  : list manager information
*  \param[in]  : GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *l_retrieve_user_cntx : retrieve user context
*  \param[in]  : GSA_PLUGINMGR_INSTANCE plugin_mgr_handle : plugin mgr handle
*  \param[in]  : int32_t skip_count  : skip count value
*  \return     : #GSA_STATUS_OK              : success
*                not equal to #GSA_STATUS_OK : failure
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_INT_UpdateSublistIndices( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                       GSA_LISTMGR_OBJ *l_list_obj,
                                                       const GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *l_retrieve_user_cntx,
                                                       GSA_PLUGINMGR_INSTANCE plugin_mgr_handle,
                                                       int32_t skip_count)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    int l_index;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_UpdateSublistIndices"));

    switch(direction)
    {
        case GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT:
        {
            for(l_index = 0; l_index < (int32_t)(l_list_obj->sub_lists.num_sublists); l_index++)
            {
                if ((l_list_obj->sub_lists.sublist_info[l_index].state !=
                    GSA_PLUGINMGR_SUBLIST_STATE_FAILED) &&
                    (GSA_ZERO_NUMBER_OF_RESULTS != l_list_obj->sub_lists.sublist_info[l_index].total_result_count)) /* total_result_count should be non-zero */
                {
                    l_list_obj->sub_lists.sublist_info[l_index].next_index += skip_count;
                    l_list_obj->sub_lists.sublist_info[l_index].prev_index = l_list_obj->sub_lists.sublist_info[l_index].next_index - 1;
                    l_list_obj->sub_lists.sublist_info[l_index].next_index += (l_list_obj->sub_lists.sublist_info[l_index].num_results
                        - l_retrieve_user_cntx->sublist_num_rejects[l_index]);

                    if(GSA_CAROUSEL_MODE_ON == l_list_obj->list_property.property.crousel_mode)
                    {
                        /* If index is more than or equal to max number of results available, keep the index with in the max result */
                        if(l_list_obj->sub_lists.sublist_info[l_index].prev_index >= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].prev_index %= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                        }
                        else if(l_list_obj->sub_lists.sublist_info[l_index].prev_index < 0)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].prev_index %= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                            l_list_obj->sub_lists.sublist_info[l_index].prev_index += l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                        }
                        else
                        {
                            GSA_DBG_INFO(("Previous index: %d",l_list_obj->sub_lists.sublist_info[l_index].prev_index));
                        }

                        /* If index is more than or equal to max number of results available, keep the index with in the max result */
                        if(l_list_obj->sub_lists.sublist_info[l_index].next_index >= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].next_index %= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                        }
                        else if(l_list_obj->sub_lists.sublist_info[l_index].next_index < 0)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].next_index %= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                            l_list_obj->sub_lists.sublist_info[l_index].next_index += l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                        }
                        else
                        {
                            GSA_DBG_INFO(("Next index: %d",l_list_obj->sub_lists.sublist_info[l_index].next_index));
                        }

                    }
                }

                GSA_DBG_INFO(("l_index[%d]:direction = %d, next_index = %d, prev_index = %d, total_result_count = %d,state = %d",
                                l_index,direction, l_list_obj->sub_lists.sublist_info[l_index].next_index,
                                l_list_obj->sub_lists.sublist_info[l_index].prev_index,
                                l_list_obj->sub_lists.sublist_info[l_index].total_result_count,
                                l_list_obj->sub_lists.sublist_info[l_index].state));

            }

            break;
        }
        case GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV:
        {
            for(l_index = 0; l_index < (int32_t)(l_list_obj->sub_lists.num_sublists); l_index++)
            {
                if ((l_list_obj->sub_lists.sublist_info[l_index].state !=
                    GSA_PLUGINMGR_SUBLIST_STATE_FAILED) &&
                    (GSA_ZERO_NUMBER_OF_RESULTS != l_list_obj->sub_lists.sublist_info[l_index].total_result_count)) /* total_result_count should be non-zero */
                {
                    l_list_obj->sub_lists.sublist_info[l_index].prev_index -= skip_count;
                    l_list_obj->sub_lists.sublist_info[l_index].next_index = l_list_obj->sub_lists.sublist_info[l_index].prev_index + 1;
                    l_list_obj->sub_lists.sublist_info[l_index].prev_index -= (l_list_obj->sub_lists.sublist_info[l_index].num_results
                        - l_retrieve_user_cntx->sublist_num_rejects[l_index]);

                    if(GSA_CAROUSEL_MODE_ON != l_list_obj->list_property.property.crousel_mode)
                    {
                        if(l_list_obj->sub_lists.sublist_info[l_index].next_index > (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].next_index = 0;
                        }
                        if(l_list_obj->sub_lists.sublist_info[l_index].prev_index < 0)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].prev_index = -1;  /* Min value it can take */
                        }
                    }
                    else
                    {
                        /* If index is more than or equal to max number of results available, keep the index with in the max result */
                        if(l_list_obj->sub_lists.sublist_info[l_index].next_index >= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].next_index %= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                        }
                        else if(l_list_obj->sub_lists.sublist_info[l_index].next_index < 0)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].next_index %= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                            l_list_obj->sub_lists.sublist_info[l_index].next_index += l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                        }
                        else
                        {
                            GSA_DBG_INFO(("Next index: %d",l_list_obj->sub_lists.sublist_info[l_index].next_index));
                        }

                        /* If index is more than or equal to max number of results available, keep the index with in the max result */
                        if(l_list_obj->sub_lists.sublist_info[l_index].prev_index >= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].prev_index %= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                        }
                        else if(l_list_obj->sub_lists.sublist_info[l_index].prev_index < 0)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].prev_index %= (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                            l_list_obj->sub_lists.sublist_info[l_index].prev_index += l_list_obj->sub_lists.sublist_info[l_index].total_result_count;
                        }
                        else
                        {
                            GSA_DBG_INFO(("Previous index: %d",l_list_obj->sub_lists.sublist_info[l_index].prev_index));
                        }

                    }
                }
                GSA_DBG_INFO(("l_index[%d]:direction = %d, next_index = %d, prev_index = %d, total_result_count = %d,state = %d",
                                l_index,direction, l_list_obj->sub_lists.sublist_info[l_index].next_index,
                                l_list_obj->sub_lists.sublist_info[l_index].prev_index,
                                l_list_obj->sub_lists.sublist_info[l_index].total_result_count,
                                l_list_obj->sub_lists.sublist_info[l_index].state));
            }
            break;
        }
        case GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_LAST_VALUE:
        {
            GSA_DBG_ERROR(("Invalid case"));
            break;
        }
        case GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_UNDEF:
        {
            GSA_DBG_ERROR(("Undefined Values"));
            break;
        }
        default:
        {
            GSA_DBG_ERROR(("Unknown result search retreive direction"));
            break;
        }
    }

    GSA_DBG_EXIT((status));
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_LISTMGR_INT_UpdateSublistIndicesAfterSkip
*
******************************************************************************/
/*!
*  \brief Updating indices of sublist after skip (plugin)
*
*  \param[in]  : GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction : direction of retrieval
*  \param[in/out] : GSA_LISTMGR_OBJ *l_list_obj  : list manager information
*  \param[in]  : GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *l_retrieve_user_cntx : retrieve user context
*  \param[in]  : GSA_PLUGINMGR_INSTANCE plugin_mgr_handle : plugin mgr handle
*  \param[in]  : int32_t skip_count  : skip count value
*  \return       : #GSA_STATUS_OK : success
*                    #GSA_STATUS_NOT_OK : failure
******************************************************************************/
static GSA_BASIC_STATUS GSA_LISTMGR_INT_UpdateSublistIndicesAfterSkip( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                       GSA_LISTMGR_OBJ *l_list_obj,
                                                       const GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *l_retrieve_user_cntx,
                                                       GSA_PLUGINMGR_INSTANCE plugin_mgr_handle)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    int l_index;
    uint32_t l_prev_index = 0U;
    uint32_t l_next_index = 0U;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_UpdateSublistIndicesAfterSkip"));

    switch(direction)
    {
        case GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT:
        {
            if(GSA_CAROUSEL_MODE_ON != l_list_obj->list_property.property.crousel_mode)
            {
                for(l_index = 0; l_index < (int32_t)(l_list_obj->sub_lists.num_sublists); l_index++)
                {
                    if ((l_list_obj->sub_lists.sublist_info[l_index].state !=
                        GSA_PLUGINMGR_SUBLIST_STATE_FAILED) &&
                        (GSA_ZERO_NUMBER_OF_RESULTS != l_list_obj->sub_lists.sublist_info[l_index].total_result_count))
                    {
                        l_next_index = (l_list_obj->sub_lists.sublist_info[l_index].next_index + l_list_obj->sublist_num_skipped[l_index])
                                              - (l_list_obj->sub_lists.sublist_info[l_index].result_available_skip);
                        l_list_obj->sub_lists.sublist_info[l_index].prev_index = l_next_index - 1;
                        l_list_obj->sub_lists.sublist_info[l_index].next_index += ((l_list_obj->sub_lists.sublist_info[l_index].num_results
                                                              - l_retrieve_user_cntx->sublist_num_rejects[l_index])
                                                              - l_list_obj->sub_lists.sublist_info[l_index].result_available_skip);
                    }
                    GSA_DBG_INFO(("l_index[%d]:direction = %d, next_index = %d, prev_index = %d, total_result_count = %d,state = %d, skip_count = %d",
                                                                 l_index,direction, l_list_obj->sub_lists.sublist_info[l_index].next_index,
                                                                 l_list_obj->sub_lists.sublist_info[l_index].prev_index,
                                                                 l_list_obj->sub_lists.sublist_info[l_index].total_result_count,
                                                                 l_list_obj->sub_lists.sublist_info[l_index].state,
                                                                 l_list_obj->sub_lists.sublist_info[l_index].result_available_skip));
                    GSA_DBG_INFO(("No of elems skipped from plugin %d = %d",l_index, l_list_obj->sublist_num_skipped[l_index]));
                }
            }
            else
            {
                /* Carousel mode is not supported in case of multi-plugin with skip */
                status = GSA_STATUS_NOT_OK;
            }
            break;
        }

        case GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV:
        {
            if(GSA_CAROUSEL_MODE_ON != l_list_obj->list_property.property.crousel_mode)
            {
                for(l_index = 0; l_index < (int32_t)(l_list_obj->sub_lists.num_sublists); l_index++)
                {
                        if ((l_list_obj->sub_lists.sublist_info[l_index].state !=
                            GSA_PLUGINMGR_SUBLIST_STATE_FAILED) &&
                            (GSA_ZERO_NUMBER_OF_RESULTS != l_list_obj->sub_lists.sublist_info[l_index].total_result_count)) /* total_result_count should be non-zero */
                        {
                            l_prev_index = ((l_list_obj->sub_lists.sublist_info[l_index].prev_index - l_list_obj->sublist_num_skipped[l_index])
                                             + l_list_obj->sub_lists.sublist_info[l_index].result_available_skip);
                            l_list_obj->sub_lists.sublist_info[l_index].next_index = l_prev_index + 1;
                            l_list_obj->sub_lists.sublist_info[l_index].prev_index -= ((l_list_obj->sub_lists.sublist_info[l_index].num_results
                                                                                    - l_retrieve_user_cntx->sublist_num_rejects[l_index]));
                            l_list_obj->sub_lists.sublist_info[l_index].prev_index += l_list_obj->sub_lists.sublist_info[l_index].result_available_skip;

                            if(l_list_obj->sub_lists.sublist_info[l_index].next_index > (int32_t)l_list_obj->sub_lists.sublist_info[l_index].total_result_count)
                            {
                                l_list_obj->sub_lists.sublist_info[l_index].next_index = 0;
                            }
                            if(l_list_obj->sub_lists.sublist_info[l_index].prev_index < 0)
                            {
                                l_list_obj->sub_lists.sublist_info[l_index].prev_index = -1;  /* Min value it can take */
                            }
                        }
                        GSA_DBG_INFO(("l_index[%d]:direction = %d, next_index = %d, prev_index = %d, total_result_count = %d,state = %d, skip_count = %d",
                                                                l_index,direction, l_list_obj->sub_lists.sublist_info[l_index].next_index,
                                                                l_list_obj->sub_lists.sublist_info[l_index].prev_index,
                                                                l_list_obj->sub_lists.sublist_info[l_index].total_result_count,
                                                                l_list_obj->sub_lists.sublist_info[l_index].state,
                                                                l_list_obj->sub_lists.sublist_info[l_index].result_available_skip));
                        GSA_DBG_INFO(("No of elems skipped from plugin %d = %d",l_index, l_list_obj->sublist_num_skipped[l_index]));
                        GSA_DBG_INFO(("No of elems asked = %d",l_list_obj->sub_lists.sublist_info[l_index].num_results));
                        GSA_DBG_INFO(("No of elems rejected = %d",l_retrieve_user_cntx->sublist_num_rejects[l_index]));
                }
            }
            else
            {
                /* Carousel mode is not supported in case of multi-plugin with skip */
                status = GSA_STATUS_NOT_OK;
            }
            break;
        }
        default:
        {
            GSA_DBG_ERROR(("Unknown result search retreive direction"));
            status = GSA_STATUS_NOT_OK;
            break;
        }
    }

    GSA_DBG_EXIT((status));
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_LISTMGR_RetrieveResults
*
******************************************************************************/
/*!
*  \brief   : Retrieve results
*
*  \param[in]   : GSA_LISTMGR_INSTANCE listmgr_handle            : list manager handle
*  \param[in]   : GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction : direction of retrieval
*  \param[in]   : int32_t skip_count                             : skip count
*  \param[in/out]: uint32_t *pNum_elems                          : number of elements
*  \param[out]  : uint32_t *pStart_index                         : start index
*  \param[in]   : GSA_PLUGINMGR_INSTANCE pluginmgr_hndl          : plugin manager handle
*  \param[out]  : GSA_RESULT_SYSTEM_DLIST *result_list           : result list
*  \param[out]  : GSA_SEARCH_RESULT_RETRIEVAL_STATUS *p_list_status : retrieval status
*  \return      : #GSA_STATUS_OK              : success
*                not equal to #GSA_STATUS_OK  : failure
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResults( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                         GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                         int32_t skip_count,
                                              uint32_t *pNum_elems,
                                              uint32_t *pStart_index,
                                              GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                              GSA_RESULT_SYSTEM_DLIST *result_list,
                                              GSA_SEARCH_RESULT_RETRIEVAL_STATUS *p_list_status)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    uint32_t num_sublists = 0U;

    GSA_DBG_ENTER(("GSA_LISTMGR_RetrieveResults"));

    (void)GSA_PLUGINMGR_GetNumResultLists(pluginmgr_hndl,&num_sublists);

    if((0 != skip_count) && (GSA_SINGLE_PLUGIN_VALUE < num_sublists))
    {
        status = GSA_LISTMGR_RetrieveResultsWithSkipMultiplePlugin ( listmgr_handle,
                                                       direction,
                                                       PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC,
                                                       skip_count,
                                                       pNum_elems,
                                                       pStart_index,
                                                       pluginmgr_hndl,
                                                       result_list,
                                                       p_list_status);
    }
    else
    {
        status = GSA_LISTMGR_RetrieveResultsFromPlugin ( listmgr_handle,
                                                          direction,
                                                          skip_count,
                                                          pNum_elems,
                                                          pStart_index,
                                                          pluginmgr_hndl,
                                                          result_list,
                                                          p_list_status);
    }

    GSA_DBG_EXIT((status));
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_RetrieveResultsAsync
*
******************************************************************************/
/*!
*  \brief    Async Retrieval request
*               1. Preparation for retrieval
*               2. Create Temp list for sorting
*               3. Make request to each plugin
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   direction       : direction of retrieval
*  \param[in]   skip_count      : skip count
*  \param[in]   num_elems       : number of elements requested
*  \param[in]   pluginmgr_hndl  : pluginmgr handle
*  \param[out]  retrieval_status: retrieval status
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/

GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResultsAsync( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                  GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                  int32_t skip_count,
                                                  uint32_t *pNum_elems,
                                                  GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                  GSA_SEARCH_RESULT_RETRIEVAL_STATUS *retrieval_status)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    uint32_t num_sublists = 0U;

    GSA_DBG_ENTER(("GSA_LISTMGR_RetrieveResultsAsync"));

    (void)GSA_PLUGINMGR_GetNumResultLists(pluginmgr_hndl,&num_sublists);

    if((0 != skip_count) && (GSA_SINGLE_PLUGIN_VALUE < num_sublists))
    {
        status = GSA_LISTMGR_RetrieveResultsFromPluginAsyncWithSkip (listmgr_handle,
                                                         direction,
                                                         skip_count,
                                                         pNum_elems,
                                                         pluginmgr_hndl,
                                                         retrieval_status);
    }
    else
    {
        status = GSA_LISTMGR_RetrieveResultsFromPluginAsync (listmgr_handle,
                                                         direction,
                                                         skip_count,
                                                         pNum_elems,
                                                         pluginmgr_hndl,
                                                         retrieval_status);
    }

    GSA_DBG_EXIT((status));
    return status;
}



/****************************************************************************
*
*  Function Name : GSA_LISTMGR_INT_PrepareRetrieveResults
*
******************************************************************************/
/*!
*  \brief    Prepares for retrieval
*               1. Get the sublists if you don't have already.
*               2. Validate the direction, skip count and other validation
*               3. Check whether all sub-lists (plug-ins) have sufficient results
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   pluginmgr_hndl  : pluginmgr handle
*  \param[in]   direction       : direction of retrieval
*  \param[in]   skip_count      : skip count
*  \param[in]   num_elems       : number of elements requested
*  \param[in]   multiple_plugin_wth_skip       : Flag indicating that the number of plugins involved in
*                                               retreival is more than one.
*  \param[out]  plist_status : retrieval status
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_LISTMGR_INT_PrepareRetrieveResults( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                         GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                         GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                         int32_t skip_count,
                                                         uint32_t num_elems,
                                                         bool multiple_plugin_wth_skip,
                                                         GSA_SEARCH_RESULT_RETRIEVAL_STATUS *plist_status)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    uint32_t l_index = 0U;
    uint32_t l_sublist_id[GSA_LISTMGR_MAX_SUBLIST];
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_PrepareRetrieveResults"));


    /* Since this an internal function. It is not expected get null inputs,
     * hence null check is not placed.
     */

    /* Get the sublists if you don't have already.
     * This will be done only on first retrieve
     */
    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);

    if( 0U == l_list_obj->sub_lists.num_sublists)
    {
        (void)GSA_PLUGINMGR_GetNumResultLists( pluginmgr_hndl,
                                         &(l_list_obj->sub_lists.num_sublists));

        (void)GSA_PLUGINMGR_GetResultListsIds( pluginmgr_hndl,
                                         l_sublist_id,
                                         (l_list_obj->sub_lists.num_sublists) );

        /* Initialize the current indices */
        for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
        {
            l_list_obj->sub_lists.sublist_info[l_index].sublist_id             = l_sublist_id[l_index];
            l_list_obj->sub_lists.sublist_info[l_index].sublist_property       = GSA_SUBLIST_PROPERTY_SORTED;
            l_list_obj->sub_lists.sublist_info[l_index].next_index             = 0;
            l_list_obj->sub_lists.sublist_info[l_index].prev_index             = -1;
            l_list_obj->sub_lists.sublist_info[l_index].num_results            = 0U;
            l_list_obj->sub_lists.sublist_info[l_index].state                  = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
            l_list_obj->sub_lists.sublist_info[l_index].update_indices         = GSA_FALSE;
            l_list_obj->sub_lists.sublist_info[l_index].result_available_skip  = 0U;
        }
    }

    GSA_DBG_INFO(("direction = %d, skip count = %d, max_skip_count = %d",direction, skip_count, g_gsa_max_skip_count));

    if(multiple_plugin_wth_skip == true)
    {
        /* Clear this variable for every retreival in case multiple plugin with skip count */
        for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
        {
            l_list_obj->sub_lists.sublist_info[l_index].result_available_skip  = 0U;
        }
        /* Validate the skip value with max positive/negative value allowed*/
        if (!(skip_count < g_gsa_max_skip_count) && (skip_count > -(g_gsa_max_skip_count)))
        {
            status = GSA_STATUS_ILLEGAL_OPERATION;
            *plist_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
            GSA_DBG_ERROR(("skip count specified does not all under the valid range"));
        }
    }

    /* Validate the direction*/
    if (((direction != GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT) &&
        (direction != GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV)) ||
        (status != GSA_STATUS_INVALID_PARAM))
    {
        status = GSA_STATUS_ILLEGAL_OPERATION;
        *plist_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
    }
    else
    {
        /* Check whether all sub-lists (plug-ins) have sufficient results so as to ensure
         * proper and consistent collation. Also, obtain the "state" of each sublist and
         * update the sublist info.
         */
        status = GSA_INT_LISTMGR_CheckRequiredNumResults(l_list_obj, num_elems,
                                                         direction, pluginmgr_hndl);
        if( GSA_STATUS_OK != status )
        {
            GSA_DBG_ERROR(("Not enough number of results available for collation. Status = %d", status ));
            *plist_status = GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS;
        }
    }

    GSA_DBG_INFO(("plist_status  = %d, status = %d",*plist_status, status));

    GSA_DBG_EXIT((status));
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_CreateTempListForSorting
*
******************************************************************************/
/*!
*  \brief    Creates gsa list for sorting
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   list_length  : Length of the result list
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_CreateTempListForSorting(GSA_LISTMGR_INSTANCE listmgr_handle, uint32_t list_length)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_OK; /* if aggregation_list_handle is not null, already created. hence make is as success */

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);

    if(GSA_INVALID_HANDLE == l_list_obj->aggregation_list_handle)
    {
        status = GSA_LISTMGR_INT_CreateTempListForSorting(listmgr_handle,
                                                          l_list_obj->retrieval_direction,
                                                          list_length,
                                                          &(l_list_obj->aggregation_list_handle),
                                                          &(l_list_obj->sort_info));
    }
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_INT_CreateTempListForSorting
*
******************************************************************************/
/*!
*  \brief    Creates gsa list for sorting
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   direction       : direction of retrieval
*  \param[in]   num_elems       : number of elements requested
*  \param[out]  list_handle     : list handle
*  \param[out]  sort_info       : sort info
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_LISTMGR_INT_CreateTempListForSorting(GSA_LISTMGR_INSTANCE listmgr_handle,
                                                          GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                          uint32_t num_elems,
                                                          GEN_LIST_HANDLE  *list_handle,
                                                          GSA_LISTMGR_SORT_INFO *sort_info)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    uint8_t    source_index = 0U;
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_CreateTempListForSorting"));

    /* Since this an internal function. It is not expected get null inputs,
     * hence null check is not placed.
     */

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);

    /*Fill the sort info*/

    /* Toggle the sort order when asking for previous results */
    sort_info->list_order_type = ( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT == direction )?
                                GSA_LISTMGR_GEN_LIST_ORDER_NORMAL:
                                GSA_LISTMGR_GEN_LIST_ORDER_REVERSE;

    sort_info->search_lang = l_list_obj->list_property.property.lang;
    sort_info->source_ordering_info.num_sources =
            l_list_obj->list_property.property.source_ordering_info.num_sources;

    for(source_index = 0U;
        source_index < l_list_obj->list_property.property.source_ordering_info.num_sources;
                                                        source_index ++)
    {
        sort_info->source_ordering_info.source[source_index] =
            l_list_obj->list_property.property.source_ordering_info.source[source_index];

    }

    /* Create a temporary GSA_List which takes care of sorting requirement */
    status = GSA_INT_ListMgr_CreateList( list_handle,
                                         num_elems,
                                         &(l_list_obj->list_property.property.list_sort_criteria),
                                         (uint32_t)listmgr_handle,
                                         l_list_obj->list_property.property.lang);
    if(GSA_STATUS_OK != status)
    {
        GSA_DBG_ERROR(("Creating temporary list failed. status = %d", status ));
    }

    GSA_DBG_EXIT((status));
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_AggregateSearchResult
*
******************************************************************************/
/*!
*  \brief    Aggregate the data from plugin
*               1. Get count from DLIST of plugin
*               2. Get result from DLIST insert into temp sort list.
*                  while inserting to temp sort list, it will get sorted
*               3. Destroy the temporary list created by the sublist (plugin)
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   l_index         : plugin index
*  \param[in]   result_dlist    : dlist from plugin
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_AggregateSearchResult(GSA_LISTMGR_INSTANCE listmgr_handle,
                                                   uint32_t l_index,
                                                   GSA_RESULT_SYSTEM_DLIST result_dlist)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    GSA_LISTMGR_OBJ *l_list_obj = NULL;

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);
    if(GSA_INVALID_HANDLE != l_list_obj->aggregation_list_handle)
    {
        status = GSA_LISTMGR_INT_AggregateSearchResult(listmgr_handle,
                                              l_index,
                                              result_dlist,
                                              l_list_obj->aggregation_list_handle,
                                              &(l_list_obj->retrieve_user_cntx));
        if((status == GSA_STATUS_OK) && (result_dlist == GSA_INVALID_HANDLE))
        {
            status = GSA_STATUS_NOT_OK;
        }
    }
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_INT_AggregateSearchResult
*
******************************************************************************/
/*!
*  \brief    Aggregate the data from plugin
*               1. Get count from DLIST of plugin
*               2. Get result from DLIST insert into temp sort list.
*                  while inserting to temp sort list, it will get sorted
*               3. Destroy the temporary list created by the sublist (plugin)
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   l_index         : plugin index
*  \param[in]   result_dlist    : dlist from plugin
*  \param[in]   list_handle     : sort list handle
*  \param[out]  list_user_ctx   : list user context
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_LISTMGR_INT_AggregateSearchResult(GSA_LISTMGR_INSTANCE listmgr_handle,
                                                       uint32_t l_index,
                                                       GSA_RESULT_SYSTEM_DLIST result_dlist,
                                                       GEN_LIST_HANDLE  list_handle,
                                                       GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *list_user_ctx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK; /* default value is OK */
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_OK;
    GSA_INT_LISTMGR_PRIVATE_DATA l_private_data;
    uint32_t result_index = 0U;
    SYSTEMUTIL_DLIST_ListNode_t temp_node = NULL;
    GSA_LISTMGR_OBJ *l_list_obj = NULL;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_AggregateSearchResult"));

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);

    if(NULL == l_list_obj)
    {
        GSA_DBG_ERROR(("Invalid l_list_obj"));
        status = GSA_STATUS_NOT_OK;
    }
    else
    {
        /* Get count from DLIST */
        sys_status = SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)result_dlist,
                                &(l_list_obj->sub_lists.sublist_info[l_index].num_results));
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Count failed for %d index",l_index));
            status = GSA_STATUS_NOT_OK;
        }
        else
        {
            GSA_DBG_INFO(("count from dlist = %d of plugin = %d", l_list_obj->sub_lists.sublist_info[l_index].num_results,l_index));

            l_private_data.type = GSA_INT_LISTMGR_PRIVATE_DATA_TYPE_RETRIEVE;
            l_private_data.data.retrieve_private_data.sublist_index = (int)l_index;

            for( result_index = 0U; result_index < (l_list_obj->sub_lists.sublist_info[l_index].num_results); result_index++ )
            {
                /* Push all the results returned by the pluginmgr for this sublist into sort_list */
                l_private_data.data.retrieve_private_data.result_index = (int)result_index;
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)result_dlist,
                                              &temp_node );
                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_RemoveFirst failed"));
                    status = GSA_STATUS_NOT_OK;
                    break;
                }

                (void)LIST_API_InsertData( list_handle,
                                     &temp_node,
                                     &l_private_data,
                                     list_user_ctx,
                                     LIST_INSERT_OPTIONS_COPY_DATA );
            }
        }

        /* Destroy the temporary list created by the sublist (plugin) */
        sys_status = SYSTEMUTIL_DLIST_Destroy((SYSTEMUTIL_DLIST_List_t)result_dlist );
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed for %d sublist_index sys_status %d ", l_index, sys_status));
            status = GSA_STATUS_NOT_OK;
        }
    }

    GSA_DBG_EXIT((status));
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_PrepareRetrieveResultsNotify
*
******************************************************************************/
/*!
*  \brief    Preparation for result notification to application
*               1. Create DLIST for application
*               2. Move results from temp sort list to DLIST based on direction
*                  and remove temp sort list after movement.
*               3. Update GSA index
*               4. Update plugin index
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   pluginmgr_handle: pluginmgr handle
*  \param[out]  pNum_elems      : number of elements
*  \param[out]  result_list     : DLIST for application
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_PrepareRetrieveResultsNotify(GSA_LISTMGR_INSTANCE listmgr_instance,
                                                   GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                   uint32_t *pStart_index,
                                                   uint32_t *pNum_elems,
                                                   GSA_RESULT_SYSTEM_DLIST *result_list,
                                                   uint32_t skip_index,
                                                   bool multi_plugin_skip)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_instance);

    if ((NULL != l_list_obj) && (GSA_INVALID_HANDLE != l_list_obj->aggregation_list_handle))
    {
        status = GSA_LISTMGR_INT_PrepareRetrieveResultsNotify(listmgr_instance,
                                                              pluginmgr_handle,
                                                              l_list_obj->aggregation_list_handle,
                                                              &l_list_obj->retrieve_user_cntx,
                                                              l_list_obj->retrieval_direction,
                                                              l_list_obj->skip_count,
                                                              pStart_index,
                                                              pNum_elems,
                                                              result_list,
                                                              skip_index,
                                                              multi_plugin_skip);
        if((*pNum_elems == 0) && (GSA_STATUS_OK == status))
        {
            l_list_obj->aggregation_list_handle = GSA_INVALID_HANDLE;
        }
    }
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_INT_PrepareRetrieveResultsNotify
*
******************************************************************************/
/*!
*  \brief    Preparation for result notification to application
*               1. Create DLIST for application
*               2. Move results from temp sort list to DLIST based on direction
*                  and remove temp sort list after movement.
*               3. Update GSA index
*               4. Update plugin index
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   pluginmgr_handle: pluginmgr handle
*  \param[in]   list_handle     : sort list handle
*  \param[in]   direction       : direction of retrieval
*  \param[in]   skip_count      : skip count
*  \param[out]  pStart_index    : start index
*  \param[out]  pNum_elems      : number of elements
*  \param[out]  result_list     : DLIST for application
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_LISTMGR_INT_PrepareRetrieveResultsNotify(GSA_LISTMGR_INSTANCE listmgr_instance,
                                                   GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                   GEN_LIST_HANDLE  list_handle,
                                                   const GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *list_user_ctx,
                                                   GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                   int32_t skip_count,
                                                   uint32_t *pStart_index,
                                                   uint32_t *pNum_elems,
                                                   GSA_RESULT_SYSTEM_DLIST *result_list,
                                                   uint32_t skip_index,
                                                   bool multiple_plugin_wth_skip)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t temp_node = NULL;
    uint32_t l_index = 0;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_OK;
    GSA_LISTMGR_OBJ *l_list_obj = NULL;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_PrepareRetrieveResultsNotify"));

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_instance);
    (*pNum_elems) = 0;

    /* Now got results from all the sub-lists. Aggregated results are in temp_list */
    (void)LIST_API_GetListCount( list_handle, pNum_elems );
    GSA_DBG_INFO(("After getting count Value of pNum_elems : %d",*pNum_elems));

    if(0 == *pNum_elems)
    {
        GSA_DBG_WARN(("pNum_elems is zero, no result available"));
    }
    /* Create DLIST for application */
    else if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_DLIST_Create((SYSTEMUTIL_DLIST_List_t *)result_list,
                                          g_gsa_context, *pNum_elems)) )
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Create failed for %d index",l_index));
        status = GSA_STATUS_NOT_OK;
    }
    else if( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT == direction )
    {
        for( l_index = skip_index; l_index < *pNum_elems; l_index++ )
        {
            temp_node  = NULL;

            /* Retrieving in reverse order to emphasize that its a order-toggled list */
            (void)LIST_API_GetFromIndex ( list_handle,
                                    &temp_node,
                                    (void*)NULL,
                                    (int)l_index );

            sys_status = SYSTEMUTIL_DLIST_Append( (SYSTEMUTIL_DLIST_List_t)*result_list,
                                      temp_node );
            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Append failed for %d index",l_index));
                status = GSA_STATUS_NOT_OK;
                l_index = *pNum_elems; /* break; */
            }
        }
    }
    else if( GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV == direction )
    {
        for( l_index = skip_index; l_index < *pNum_elems; l_index++ )
        {
            temp_node  = NULL;

            /* Retrieving in reverse order to emphasize that its a order-toggled list */
            (void)LIST_API_GetFromIndex ( list_handle,
                                    &temp_node,
                                    (void*)NULL,
                                    (int)l_index );

            sys_status = SYSTEMUTIL_DLIST_Prepend( (SYSTEMUTIL_DLIST_List_t)*result_list,
                                      temp_node );

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Prepend failed for %d index",l_index));
                status = GSA_STATUS_NOT_OK;
                l_index = *pNum_elems; /* break; */
            }
        }
    }
    else
    {
        status = GSA_STATUS_NOT_OK;
        /* Unreached code */
    }

    /* After moving results, this temp list handle is not required, destroy it */
    (void)LIST_API_DestroyList(list_handle);

    /* Update indices is required only if any retrieval happens */
    if((status == GSA_STATUS_OK) && (0 != *pNum_elems))
    {
        /* There few results rejected from sublists, using that data, calculate the
           new indices to use for the next retrieval */
        if(multiple_plugin_wth_skip == true)
        {
            /* Update the number of elements available after skip */
            *pNum_elems = (*pNum_elems - skip_index);
            (void)GSA_LISTMGR_INT_UpdateSublistIndicesAfterSkip( direction,
                                                  l_list_obj,
                                                  list_user_ctx,
                                                  pluginmgr_handle);
            GSA_DBG_INFO(("Number of result elements after skip: %d",*pNum_elems));
        }
        else
        {
            (void)GSA_LISTMGR_INT_UpdateSublistIndices( direction,
                                                  l_list_obj,
                                                  list_user_ctx,
                                                  pluginmgr_handle,
                                                  skip_count);
        }
        (void)GSA_LISTMGR_INT_UpdateIndices( direction,
                                  l_list_obj,
                                  pStart_index,
                                  *pNum_elems,
                                  pluginmgr_handle,
                                  skip_count);
    }
    else
    {
        /* Retrieval has failed. So, we need to destroy the DLIST that we created and all the results
           in it. */
        if(*result_list != GSA_INVALID_HANDLE)
        {
            GSA_INT_DestroyDListResultsAndDList(*result_list, GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
        }

        (*pNum_elems) = 0;
        (*result_list) = GSA_INVALID_HANDLE;

        GSA_DBG_INFO(("Due to failure, DLIST is removed"));
    }

    GSA_DBG_EXIT((status));
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_RetrieveResultsAsync
*
******************************************************************************/
/*!
*  \brief    Async Retrieval request
*               1. Preparation for retrieval
*               2. Create Temp list for sorting
*               3. Make request to each plugin
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   direction       : direction of retrieval
*  \param[in]   skip_count      : skip count
*  \param[in]   num_elems       : number of elements requested
*  \param[in]   pluginmgr_hndl  : pluginmgr handle
*  \param[out]  retrieval_status: retrieval status
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResultsFromPluginAsync( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                  GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                  int32_t skip_count,
                                                  uint32_t *num_elems,
                                                  GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                  GSA_SEARCH_RESULT_RETRIEVAL_STATUS *retrieval_status)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    int32_t l_start_index = 0;
    uint32_t l_index = 0U;
    uint32_t nb_successfull_plugins = 0U;
    GSA_PLUGINMGR_RETRIVAL_INFO retrieval_info;

    GSA_DBG_ENTER(("GSA_LISTMGR_RetrieveResultsFromPluginAsync"));

    *retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF;

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);
    if(NULL == l_list_obj)
    {
        GSA_DBG_ERROR(("Null input"));
    }
    else
    {
        GSA_DBG_INFO(("Number of results going to retreave =%d",*num_elems));
        GSA_DBG_INFO(("Direction of retrieval =%d, crousel_mode = %d",direction, l_list_obj->list_property.property.crousel_mode));
        /* Preparation for retrieval */
        status = GSA_LISTMGR_INT_PrepareRetrieveResults(listmgr_handle,
                                                         pluginmgr_hndl,
                                                         direction,
                                                         skip_count,
                                                         *num_elems,
                                                         false,
                                                         retrieval_status);
        if(GSA_STATUS_OK != status)
        {
            *num_elems = 0;
            GSA_DBG_ERROR(("Preparation for retrieval failed"));
        }
        else if(GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF != *retrieval_status)
        {
            /* While preparing for retrieval, failure occured, hence retrieval is not possible. */
            GSA_DBG_ERROR(("retrieval failed retrieval_status= %d",*retrieval_status));
            status = GSA_STATUS_NOT_OK;

        }
        else
        {
            GSA_DBG_INFO(("total nb of plugins in session = %d",l_list_obj->sub_lists.num_sublists));

            /* Direction and skip count is required while creating DLIST for application after retrieval from all plugins are completed */
            retrieval_info.retrieval_num_plugins = 0;

            GSA_PLUGINMGR_SetRetrievalInfo(pluginmgr_hndl,retrieval_info);

            l_list_obj->num_elems                  = *num_elems;
            l_list_obj->retrieval_direction         = direction;
            l_list_obj->skip_count                  = skip_count;
            l_list_obj->aggregation_list_handle     = GSA_INVALID_HANDLE;

            (void)GSA_PORT_memset(&(l_list_obj->retrieve_user_cntx), 0, sizeof(GSA_INT_LISTMGR_GEN_LIST_USER_CNTX));

            (void)GSA_PORT_memset(&(l_list_obj->sort_info), 0, sizeof(GSA_LISTMGR_SORT_INFO));

            /* Make request to each plugin */
            /* Loop running through each sublist (Plugin) */
            for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
            {
                status = GSA_STATUS_OK;

                /* We need to obtain results from this sub-list only if its state is not set to failed. */
                if (l_list_obj->sub_lists.sublist_info[l_index].state !=
                    GSA_PLUGINMGR_SUBLIST_STATE_FAILED)
                {
                    /* Calculate required number of results from this sublist (plugin) and the start-index */
                    (void)GSA_LISTMGR_INT_CalculateIndices( direction,
                                                            &(l_list_obj->sub_lists.sublist_info[l_index]),
                                                            &l_start_index,
                                                            *num_elems,
                                                            pluginmgr_hndl,
                                                            skip_count,
                                                            false);
                    GSA_DBG_INFO(("%d results are available from list with plugin index: %d from l_start_index: %d",l_list_obj->sub_lists.sublist_info[l_index].num_results,l_index,l_start_index));

                    /* Query Pluginmgr to get data from this sublist(plugin) */
                    if (l_list_obj->sub_lists.sublist_info[l_index].num_results != 0)
                    {
                        status = GSA_PLUGINMGR_RetrieveResultsFromList( pluginmgr_hndl,
                                                                    l_list_obj->sub_lists.sublist_info[l_index].sublist_id,
                                                                    PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC,
                                                                    (uint32_t)l_start_index,
                                                                    &(l_list_obj->sub_lists.sublist_info[l_index].num_results),
                                                                    NULL );

                        if(GSA_STATUS_OK != status)
                        {
                            GSA_DBG_ERROR(("Retrieval in Sublist with loop index: %d and id: %d failed with status: %d",
                                           l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id ,status));
                            /* This need not be considered as failure since some of other plugin may repond with results */

                            /* If any preceeding operation has failed, it implies that the plug-in has been un-able
                                                      to retrieve results or the results from its Dlist are not retrievable. Thus, we must mark the
                                                      corresponding plug-in state as failed  */
                            *retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE;
                            l_list_obj->sub_lists.sublist_info[l_index].state = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
                        }
                        else
                        {
                            /* If retrieval request to even one plugin, we need not consider as failure */
                            *retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
                        }
                    }
                    else
                    {
                        /* Make it finished, since no result to retrieve from plugin */
                        GSA_PLUGINMGR_SetRetrievalState(pluginmgr_hndl, l_index, PLUGIN_SEARCH_RETRIEVAL_STATE_FINISHED);
                    }
                    if (GSA_STATUS_OK == status)
                    {
                        nb_successfull_plugins++;
                    }
                }
                else
                {
                    GSA_DBG_INFO(("Search in Sublist with loop index: %d and ID: %d had failed. So, we are not retrieving results from this plugin",
                                  l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id));
                    /* Since retrieval is not done on this plugin, make it as finished */
                    GSA_PLUGINMGR_SetRetrievalState(pluginmgr_hndl, l_index, PLUGIN_SEARCH_RETRIEVAL_STATE_FINISHED);
                }

            } /* End of Plug-in For-Loop*/
        }
    }
    GSA_DBG_INFO(("Total plugins in the search session = %d",l_list_obj->sub_lists.num_sublists));
    GSA_DBG_INFO(("nb_successfull_plugins = %d",nb_successfull_plugins));

    /* Update the Retrieval Status based on number of successful plugins */
    if (0 < nb_successfull_plugins)
    {
        status = GSA_STATUS_OK;

        /* If the Retrieval status is unchanged, we need to update it to COMPLETED. */
        if ((*retrieval_status) == GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF)
        {
            (*retrieval_status) = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
        }
    }
    else
    {
        /* Since no plug-ins have successfully retrieved results, we need set the retrieval status as failed*/
        (*retrieval_status) = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
        status = GSA_STATUS_NOT_OK;
    }

    GSA_DBG_INFO(("retrieval_status = %d",*retrieval_status));

    if((GSA_STATUS_OK != status) &&
       (GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF == *retrieval_status))
    {
        /* If the retrieval status is not updated, make it failed for application */
        *retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
    }

    GSA_DBG_EXIT((status));
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_LISTMGR_RetrieveResultsFromPluginAsyncWithSkip
*
******************************************************************************/
/*!
*  \brief    Async Retrieval request
*               1. Preparation for retrieval
*               2. Create Temp list for sorting
*               3. Make request to each plugin
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   direction       : direction of retrieval
*  \param[in]   skip_count      : skip count
*  \param[in]   num_elems       : number of elements requested
*  \param[in]   pluginmgr_hndl  : pluginmgr handle
*  \param[out]  retrieval_status: retrieval status
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResultsFromPluginAsyncWithSkip( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                  GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                  int32_t skip_count,
                                                  uint32_t *num_elems,
                                                  GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                  GSA_SEARCH_RESULT_RETRIEVAL_STATUS *retrieval_status)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    int32_t l_start_index = 0;
    uint32_t l_index = 0U;
    uint32_t nb_successfull_plugins = 0U;
    GSA_PLUGINMGR_RETRIVAL_INFO retrieval_info;
    int32_t abs_value_skip_count = 0U;
    int32_t l_total_num_results = 0U;

    GSA_DBG_ENTER(("GSA_LISTMGR_RetrieveResultsFromPluginAsyncWithSkip"));

    *retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF;

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);
    if((NULL == l_list_obj) || (l_list_obj->list_property.property.crousel_mode == GSA_CAROUSEL_MODE_ON))
    {
        GSA_DBG_ERROR(("Invalid Input"));
    }
    else
    {
        GSA_DBG_INFO(("Number of results going to retreave =%d",*num_elems));
        GSA_DBG_INFO(("Direction of retrieval =%d, crousel_mode = %d, skip count = %d",direction, l_list_obj->list_property.property.crousel_mode, skip_count));

        (void)GSA_PORT_memset( l_list_obj->sublist_num_skipped, 0, (sizeof(uint32_t)*GSA_MAX_NUM_OF_PLUGINS));

        /*If the skip count is a negative value we need to get its absolute value. This is to calculate the
               total number of elements to be requested.*/
        if(skip_count < GSA_ZERO_SKIP_VALUE)
        {
            abs_value_skip_count = (skip_count * -1);
        }
        else
        {
            abs_value_skip_count = skip_count;
        }

        /* In case of skip, the num_results requested will be skip_count + pNum_elems */
        l_total_num_results = (*num_elems + abs_value_skip_count);
        GSA_DBG_INFO(("Actual number of results requested from plugin: %d",l_total_num_results));

        /* Preparation for retrieval */
        status = GSA_LISTMGR_INT_PrepareRetrieveResults(listmgr_handle,
                                                         pluginmgr_hndl,
                                                         direction,
                                                         skip_count,
                                                         l_total_num_results,
                                                         true,
                                                         retrieval_status);
        if(GSA_STATUS_OK != status)
        {
            *num_elems = 0;
            GSA_DBG_ERROR(("Preparation for retrieval failed"));
        }
        else if(GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF != *retrieval_status)
        {
            /* While preparing for retrieval, failure occured, hence retrieval is not possible. */
            GSA_DBG_ERROR(("retrieval failed retrieval_status= %d",*retrieval_status));
            status = GSA_STATUS_NOT_OK;
        }
        else
        {
            GSA_DBG_INFO(("total nb of plugins in session = %d",l_list_obj->sub_lists.num_sublists));

            /* Direction and skip count is required while creating DLIST for application after retrieval from all plugins are completed */
            retrieval_info.retrieval_num_plugins = 0;

            GSA_PLUGINMGR_SetRetrievalInfo(pluginmgr_hndl,retrieval_info);

            l_list_obj->num_elems                   = *num_elems;
            l_list_obj->retrieval_direction         = direction;
            l_list_obj->skip_count                  = skip_count;
            l_list_obj->aggregation_list_handle     = GSA_INVALID_HANDLE;

            (void)GSA_PORT_memset(&(l_list_obj->retrieve_user_cntx), 0, sizeof(GSA_INT_LISTMGR_GEN_LIST_USER_CNTX));

            (void)GSA_PORT_memset(&(l_list_obj->sort_info), 0, sizeof(GSA_LISTMGR_SORT_INFO));

            /* Make request to each plugin */
            /* Loop running through each sublist (Plugin) */
            for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
            {
                status = GSA_STATUS_OK;

                /* We need to obtain results from this sub-list only if its state is not set to failed. */
                if (l_list_obj->sub_lists.sublist_info[l_index].state !=
                    GSA_PLUGINMGR_SUBLIST_STATE_FAILED)
                {
                    /* Calculate required number of results from this sublist (plugin) and the start-index */
                    (void)GSA_LISTMGR_INT_CalculateIndices( direction,
                                                            &(l_list_obj->sub_lists.sublist_info[l_index]),
                                                            &l_start_index,
                                                            *num_elems,
                                                            pluginmgr_hndl,
                                                            skip_count,
                                                            true);
                    GSA_DBG_INFO(("%d results are available from list with plugin index: %d from l_start_index: %d",l_list_obj->sub_lists.sublist_info[l_index].num_results,l_index,l_start_index));

                    /* Query Pluginmgr to get data from this sublist(plugin) */
                    if (l_list_obj->sub_lists.sublist_info[l_index].num_results != 0)
                    {
                        status = GSA_PLUGINMGR_RetrieveResultsFromList( pluginmgr_hndl,
                                                                    l_list_obj->sub_lists.sublist_info[l_index].sublist_id,
                                                                    PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC,
                                                                    (uint32_t)l_start_index,
                                                                    &(l_list_obj->sub_lists.sublist_info[l_index].num_results),
                                                                    NULL );

                        if(GSA_STATUS_OK != status)
                        {
                            GSA_DBG_ERROR(("Retrieval in Sublist with loop index: %d and id: %d failed with status: %d",
                                           l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id ,status));
                            /* This need not be considered as failure since some of other plugin may repond with results */

                            /* If any preceeding operation has failed, it implies that the plug-in has been un-able
                                                      to retrieve results or the results from its Dlist are not retrievable. Thus, we must mark the
                                                      corresponding plug-in state as failed  */
                            *retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE;
                            l_list_obj->sub_lists.sublist_info[l_index].state = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
                        }
                        else
                        {
                            /* If retrieval request to even one plugin, we need not consider as failure */
                            *retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
                        }
                    }
                    else
                    {
                        /* Make it finished, since no result to retrieve from plugin */
                        GSA_PLUGINMGR_SetRetrievalState(pluginmgr_hndl, l_index, PLUGIN_SEARCH_RETRIEVAL_STATE_FINISHED);
                    }
                    if (GSA_STATUS_OK == status)
                    {
                        nb_successfull_plugins++;
                    }
                }
                else
                {
                    GSA_DBG_INFO(("Search in Sublist with loop index: %d and ID: %d had failed. So, we are not retrieving results from this plugin",
                                  l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id));
                    /* Since retrieval is not done on this plugin, make it as finished */
                    GSA_PLUGINMGR_SetRetrievalState(pluginmgr_hndl, l_index, PLUGIN_SEARCH_RETRIEVAL_STATE_FINISHED);
                }

            } /* End of Plug-in For-Loop*/
        }
    }
    GSA_DBG_INFO(("Total plugins in the search session = %d",l_list_obj->sub_lists.num_sublists));
    GSA_DBG_INFO(("nb_successfull_plugins = %d",nb_successfull_plugins));

    /* Update the Retrieval Status based on number of successful plugins */
    if (0 < nb_successfull_plugins)
    {
        status = GSA_STATUS_OK;

        /* If the Retrieval status is unchanged, we need to update it to COMPLETED. */
        if ((*retrieval_status) == GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF)
        {
            (*retrieval_status) = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
        }
    }
    else
    {
        /* Since no plug-ins have successfully retrieved results, we need set the retrieval status as failed*/
        (*retrieval_status) = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
        status = GSA_STATUS_NOT_OK;
    }

    GSA_DBG_INFO(("retrieval_status = %d",*retrieval_status));

    if((GSA_STATUS_OK != status) &&
       (GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF == *retrieval_status))
    {
        /* If the retrieval status is not updated, make it failed for application */
        *retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
    }

    GSA_DBG_EXIT((status));
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_LISTMGR_RetrieveResults
*
******************************************************************************/
/*!
*  \brief   : Retrieve results
*
*  \param[in]   : GSA_LISTMGR_INSTANCE listmgr_handle            : list manager handle
*  \param[in]   : GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction : direction of retrieval
*  \param[in]   : int32_t skip_count                             : skip count
*  \param[in/out]: uint32_t *pNum_elems                          : number of elements
*  \param[out]  : uint32_t *pStart_index                         : start index
*  \param[in]   : GSA_PLUGINMGR_INSTANCE pluginmgr_hndl          : plugin manager handle
*  \param[out]  : GSA_RESULT_SYSTEM_DLIST *result_list           : result list
*  \param[out]  : GSA_SEARCH_RESULT_RETRIEVAL_STATUS *p_list_status : retrieval status
*  \return      : #GSA_STATUS_OK              : success
*                not equal to #GSA_STATUS_OK  : failure
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResultsFromPlugin( GSA_LISTMGR_INSTANCE listmgr_handle,
                                              GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                              int32_t skip_count,
                                              uint32_t *pNum_elems,
                                              uint32_t *pStart_index,
                                              GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                              GSA_RESULT_SYSTEM_DLIST *result_list,
                                              GSA_SEARCH_RESULT_RETRIEVAL_STATUS *p_list_status)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    GSA_INT_LISTMGR_GEN_LIST_USER_CNTX l_retrieve_user_cntx;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GEN_LIST_HANDLE  temp_list_handle = GSA_INVALID_HANDLE;
    GSA_RESULT_SYSTEM_DLIST temp_result_list;
    uint32_t    nb_successfull_plugins = 0U;
    int32_t l_start_index = 0;
    uint32_t l_index = 0U;
    bool iterator_flag = false;

    GSA_DBG_ENTER(("GSA_LISTMGR_RetrieveResultsFromPlugin"));
    GSA_DBG_INFO(("Number of results going to retreave =%d",*pNum_elems));

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);

    GSA_DBG_INFO(("Direction of retrieval =%d, crousel_mode = %d",direction, l_list_obj->list_property.property.crousel_mode));

    (void)GSA_PORT_memset( &l_retrieve_user_cntx,
                     0,
                     sizeof(GSA_INT_LISTMGR_GEN_LIST_USER_CNTX) );

    *result_list     = GSA_INVALID_HANDLE;
    (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF;

    do
    {
        if(NULL == l_list_obj)
        {
            GSA_DBG_ERROR(("Null input"));
            break;
        }

        GSA_DBG_INFO(("Direction of retrieval =%d, crousel_mode = %d",direction, l_list_obj->list_property.property.crousel_mode));

        /* Preparation for retrieval */
        status = GSA_LISTMGR_INT_PrepareRetrieveResults(listmgr_handle,
                                                        pluginmgr_hndl,
                                                        direction,
                                                        skip_count,
                                                        *pNum_elems,
                                                        false,
                                                        p_list_status);
        if( GSA_STATUS_OK != status )
        {
            *pNum_elems = 0;
            GSA_DBG_ERROR(("Preparation for retrieval failed"));
            break;
        }

        if(GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF != *p_list_status)
        {
            /* While preparing for retrieval, failure occured, hence retrieval is not possible. */
            GSA_DBG_ERROR(("retrieval failed retrieval_status= %d",*p_list_status));
            status = GSA_STATUS_NOT_OK;
            break;
        }

        /* Temp list for sorting */
        status = GSA_LISTMGR_INT_CreateTempListForSorting(listmgr_handle,
                                                          direction,
                                                          *pNum_elems,
                                                          &(temp_list_handle),
                                                          &(l_list_obj->sort_info));
        if(GSA_STATUS_OK != status)
        {
            *pNum_elems = 0;
            *p_list_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
            status = GSA_STATUS_NOT_OK;
            GSA_DBG_ERROR(("temp list creation for sorting failed status = %d",status));
            break;
        }

        /* Initialize the Retrieval status and number of successful plug-ins. */
        nb_successfull_plugins = 0U;
        (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF;

        /* Now fetch results from each sublist and aggregate them */
        /* Loop running through each sublist (Plugin) */
        for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
        {
            status = GSA_STATUS_OK;

            /* We need to obtain results from this sub-list only if its state is not set to failed. */
            if (l_list_obj->sub_lists.sublist_info[l_index].state !=
                GSA_PLUGINMGR_SUBLIST_STATE_FAILED)
            {
                temp_result_list = GSA_INVALID_HANDLE;

                /* Calculate required number of results from this sublist (plugin) and the start-index */
                (void)GSA_LISTMGR_INT_CalculateIndices( direction,
                                                   &(l_list_obj->sub_lists.sublist_info[l_index]),
                                                   &l_start_index,
                                                   *pNum_elems,
                                                   pluginmgr_hndl,
                                                   skip_count,
                                                   false);
                GSA_DBG_INFO(("%d results are available from list with plugin index: %d from l_start_index: %d",l_list_obj->sub_lists.sublist_info[l_index].num_results,l_index,l_start_index));


                /* Query Pluginmgr to get data from this sublist(plugin) */
                if (l_list_obj->sub_lists.sublist_info[l_index].num_results != 0)
                {
                    status = GSA_PLUGINMGR_RetrieveResultsFromList( pluginmgr_hndl,
                                                                l_list_obj->sub_lists.sublist_info[l_index].sublist_id,
                                                                PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC,
                                                                (uint32_t)l_start_index,
                                                                &(l_list_obj->sub_lists.sublist_info[l_index].num_results),
                                                                &temp_result_list );

                    if(GSA_STATUS_OK == status)
                    {
                        if (GSA_INVALID_HANDLE != temp_result_list)
                        {
                            /* If plugin status in Unknown please Update
                            total_result_count for that plugin inside sublist_info for
                            listmgr to handle indices later*/

                            if(GSA_PLUGINMGR_SUBLIST_STATE_UNKNOWN == l_list_obj->sub_lists.sublist_info[l_index].state)
                            {
                                (void)GSA_INT_LISTMGR_GetSublistTotalCount(pluginmgr_hndl,
                                                                        l_index,
                                                                        &(l_list_obj->sub_lists.sublist_info[l_index].total_result_count));

                                GSA_DBG_INFO(("Plugin with Unknown status total result count updated = %d, l_index =%d",l_list_obj->sub_lists.sublist_info[l_index].total_result_count,l_index));
                            }
                            /* Getting result from plugin DLIST and Aggregation */
                            status = GSA_LISTMGR_INT_AggregateSearchResult(listmgr_handle,
                                                                           l_index,
                                                                           temp_result_list,
                                                                           temp_list_handle,
                                                                           &l_retrieve_user_cntx);
                            if(GSA_STATUS_OK != status)
                            {
                                /* Getting result from plugin DLIST and Aggregation failed */
                                GSA_DBG_ERROR(("Getting result from plugin DLIST and Aggregation failed %d",status));
                            }
                        }
                    }
                    else
                    {
                        GSA_DBG_ERROR(("Retrieval in Sublist with loop index: %d and id: %d failed with status: %d",
                                       l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id ,status));
                    }
                }
                if (status == GSA_STATUS_OK)
                {
                    nb_successfull_plugins++;

                    /* If a valid DLIST is not provided by the plugin, we must not update the next and prev indices
                       of that plugin. This is acheived by setting its state to failed. */
                    if (temp_result_list == GSA_INVALID_HANDLE)
                    {
                        /* If indices is updated once,then we dont need to update any indices for this Plugin,so changing the state */
                        if (l_list_obj->sub_lists.sublist_info[l_index].update_indices != GSA_TRUE)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].state = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
                        }
                        else
                        {
                            /* When Plugin has no results for this retrieval,Plugin should be allowed to update its indices  */
                            l_list_obj->sub_lists.sublist_info[l_index].update_indices = GSA_FALSE;
                        }
                        GSA_DBG_INFO(("Retrieval of Sublist with loop index: %d Sub List id: %d is successful but it does not have any results",
                                      l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id ,status));
                    }
                    /* If a valid DLIST is provided by the plugin ,then set the last retrieval status */
                    else
                    {
                        l_list_obj->sub_lists.sublist_info[l_index].update_indices = GSA_TRUE;
                    }
                }
                else
                {
                    /* If any preceeding operation has failed, it implies that the plug-in has been un-able
                       to retrieve results or the results from its Dlist are not retrievable. Thus, we must mark the
                       corresponding plug-in state as failed and Retrieval status as Incomplete. */

                    l_list_obj->sub_lists.sublist_info[l_index].state = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
                    (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE;

                    GSA_DBG_INFO(("Retrieval or DLIST operation of Sublist with loop index: %d and id: %d failed. So, ignoring all results from this plug-in",
                                  l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id ,status));

                }
            }
            else
            {
                GSA_DBG_INFO(("Search in Sublist with loop index: %d and ID: %d had failed. So, we are not retrieving results from this plugin",
                              l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id));
            }

        } /* End of Plug-in For-Loop*/


        GSA_DBG_INFO(("Total plugins in the search session = %d",l_list_obj->sub_lists.num_sublists));
        GSA_DBG_INFO(("nb_successfull_plugins = %d",nb_successfull_plugins));

        /* Update the Retrieval Status based on number of successful plugins */
        if (nb_successfull_plugins > 0)

        {
            status = GSA_STATUS_OK;

            /* If the Retrieval status is unchanged, we need to update it to COMPLETED. */
            if ((*p_list_status) == GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF)
            {
                (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
            }

            status = GSA_LISTMGR_INT_PrepareRetrieveResultsNotify(listmgr_handle,
                                                        pluginmgr_hndl,
                                                        temp_list_handle,
                                                        &l_retrieve_user_cntx,
                                                        direction,
                                                        skip_count,
                                                        pStart_index,
                                                        pNum_elems,
                                                        result_list,
                                                        0U,
                                                        false);

            if((*pNum_elems == 0) && (GSA_STATUS_OK == status))
            {
                /* There are no results to retreive. We had hit the boundary. so simply return the
                              retreival status as success and pass an Invalid list handle */
                (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
                temp_list_handle = GSA_INVALID_HANDLE;
            }
            else
            {
                 if(GSA_STATUS_OK != status)
                 {
                    /* Getting result from plugin DLIST and Aggregation failed */
                    *pNum_elems = 0;
                    (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
                    GSA_DBG_ERROR(("GSA_LISTMGR_PrepareRetrieveResultsNotify failed %d",status));
                 }
             }
        }
        else
        {
            /* Since no plug-ins have successfully retrieved results, we need set the retrieval status as failed*/
            *pNum_elems = 0;
            (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
            /* After moving results, this temp list handle is not required, destroy it */
            (void)LIST_API_DestroyList(temp_list_handle);

            status = GSA_STATUS_NOT_OK;
        }

        GSA_DBG_INFO(("p_list_status =%d",*p_list_status));

    }while(iterator_flag);

    GSA_DBG_INFO(("p_list_status =%d,start_index = %d, end_index = %d,pStart_index = %d",
        *p_list_status,l_list_obj->state.start_index,l_list_obj->state.end_index,*pStart_index));
    GSA_DBG_INFO(("While Exiting Value of pNum_elems : %d",*pNum_elems));

    GSA_DBG_EXIT((status));

    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_RetrieveResultsWithSkipMultiplePlugin
*
******************************************************************************/
/*!
*  \brief          : Retrieve results with skip count specified. If there are no enough results available to
*                      perform skip, this function will return Retreival failed.
*
*  \param[in]   : GSA_LISTMGR_INSTANCE listmgr_handle            : list manager handle
*  \param[in]   : GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction : direction of retrieval
*  \param[in]   : int32_t skip_count                             : skip count
*  \param[in/out]: uint32_t *pNum_elems                          : number of elements
*  \param[out]  : uint32_t *pStart_index                         : start index
*  \param[in]   : GSA_PLUGINMGR_INSTANCE pluginmgr_hndl          : plugin manager handle
*  \param[out]  : GSA_RESULT_SYSTEM_DLIST *result_list           : result list
*  \param[out]  : GSA_SEARCH_RESULT_RETRIEVAL_STATUS *p_list_status : retrieval status
*  \return      : #GSA_STATUS_OK              : success
*                not equal to #GSA_STATUS_OK  : failure
******************************************************************************/

GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResultsWithSkipMultiplePlugin( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                                    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                                    PLUGIN_RETRIEVAL_BEHAVIOUR retrieval_behaviour,
                                                                    int32_t skip_count,
                                                                    uint32_t *pNum_elems,
                                                                    uint32_t *pStart_index,
                                                                    GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                                    GSA_RESULT_SYSTEM_DLIST *result_list,
                                                                    GSA_SEARCH_RESULT_RETRIEVAL_STATUS *p_list_status)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    GSA_INT_LISTMGR_GEN_LIST_USER_CNTX l_retrieve_user_cntx;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GEN_LIST_HANDLE  temp_list_handle = GSA_INVALID_HANDLE;
    GSA_RESULT_SYSTEM_DLIST temp_result_list;
    uint32_t    nb_successfull_plugins = 0U;
    int32_t l_start_index = 0;
    uint32_t l_index = 0U;
    bool iterator_flag = false;
    int32_t abs_value_skip_count = 0U;
    uint32_t l_list_length = 0U;
    uint32_t l_skip_index = 0U;
    int32_t l_total_num_results = 0;

    GSA_DBG_ENTER(("GSA_LISTMGR_RetrieveResultsWithSkipMultiplePlugin"));

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);

    GSA_DBG_INFO(("Direction = %d, crousel_mode = %d, skip_count = %d, pNum_elems = %d",
                                                            direction,
                                                            l_list_obj->list_property.property.crousel_mode,
                                                            skip_count,
                                                            *pNum_elems));

    (void)GSA_PORT_memset( &l_retrieve_user_cntx, 0, sizeof(GSA_INT_LISTMGR_GEN_LIST_USER_CNTX) );
    (void)GSA_PORT_memset( l_list_obj->sublist_num_skipped, 0, (sizeof(uint32_t)*GSA_MAX_NUM_OF_PLUGINS));

    *result_list     = GSA_INVALID_HANDLE;
    (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF;

    do
    {
        if((NULL == l_list_obj) || (l_list_obj->list_property.property.crousel_mode == GSA_CAROUSEL_MODE_ON))
        {
            GSA_DBG_ERROR(("Invalid Input"));
            break;
        }

        /*If the skip count is a negative value we need to get its absolute value. This is to calculate the
               total number of elements to be requested.*/
        if(skip_count < GSA_ZERO_SKIP_VALUE)
        {
            abs_value_skip_count = (skip_count * -1);
        }
        else
        {
            abs_value_skip_count = skip_count;
        }

        /* There are some edges case issues with PREV and negative skip count. So we are inverting it to a NEXT direction
                   retreival with a new appropriate skip count */
        if((direction == GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV) && (skip_count < GSA_ZERO_SKIP_VALUE))
        {
            /* This function will calculate the new skip value that needs to be applied when the direction is reversed */
            GSA_LISTMGR_INT_CalculateForwardDirectionSkip(l_list_obj, &abs_value_skip_count, *pNum_elems, &skip_count);
            /* Make the PREVIOUS direction to the NEXT */
            direction = GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT;
        }

        /* In case of skip, the num_results requested will be skip_count + pNum_elems */
        l_total_num_results = (*pNum_elems + abs_value_skip_count);
        GSA_DBG_INFO(("Number of result elements to be requested: %d",l_total_num_results));

        /* Preparation for retrieval */
        status = GSA_LISTMGR_INT_PrepareRetrieveResults(listmgr_handle,
                                                        pluginmgr_hndl,
                                                        direction,
                                                        skip_count,
                                                        l_total_num_results,
                                                        true,
                                                        p_list_status);
        if( GSA_STATUS_OK != status )
        {
            *pNum_elems = 0;
            status = GSA_STATUS_NOT_OK;
            GSA_DBG_ERROR(("Preparation for retrieval failed"));
            break;
        }

        if(GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF != *p_list_status)
        {
            /* While preparing for retrieval, failure occured, hence retrieval is not possible. */
            GSA_DBG_ERROR(("retrieval failed retrieval_status= %d",*p_list_status));
            status = GSA_STATUS_NOT_OK;
            break;
        }

        status = GSA_LISTMGR_INT_CalculateListLengthAndSkipValue(l_list_obj,
                                                              direction,
                                                              l_total_num_results,
                                                              skip_count,
                                                              &l_list_length,
                                                              &l_skip_index);
        if( GSA_STATUS_OK != status )
        {
            GSA_DBG_ERROR(("Not enough number of results available for collation. Status = %d", status ));
            (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS;
            break;
        }

        GSA_DBG_INFO(("total nb of plugins in session = %d",l_list_obj->sub_lists.num_sublists));
        GSA_DBG_INFO(("Length of the result list = %d", l_list_length ));
        GSA_DBG_INFO(("Number of elements to be skipped = %d", l_skip_index ));

        /* Temp list for sorting */
        status = GSA_LISTMGR_INT_CreateTempListForSorting(listmgr_handle,
                                                          direction,
                                                         l_list_length,
                                                         &(temp_list_handle),
                                                         &(l_list_obj->sort_info));
        if(GSA_STATUS_OK != status)
        {
            *pNum_elems = 0;
            status = GSA_STATUS_NOT_OK;
            *p_list_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
            GSA_DBG_ERROR(("temp list creation for sorting failed status = %d",status));
            break;
        }

        /* Initialize the Retrieval status and number of successful plug-ins. */
        nb_successfull_plugins = 0U;
        (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF;

        /* Now fetch results from each sublist and aggregate them */
        for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
        {
            status = GSA_STATUS_OK;

            /* We need to obtain results from this sub-list only if its state is not set to failed. */
            if (l_list_obj->sub_lists.sublist_info[l_index].state != GSA_PLUGINMGR_SUBLIST_STATE_FAILED)
            {
                temp_result_list = GSA_INVALID_HANDLE;
                (void)GSA_LISTMGR_INT_CalculateIndices( direction,
                                                        &(l_list_obj->sub_lists.sublist_info[l_index]),
                                                        &l_start_index,
                                                        *pNum_elems,
                                                        pluginmgr_hndl,
                                                        skip_count,
                                                        true);

                GSA_DBG_INFO(("%d results are available from list with plugin index: %d from l_start_index: %d",
                                l_list_obj->sub_lists.sublist_info[l_index].num_results,l_index,l_start_index));

                /* Query Pluginmgr to get data from this sublist(plugin) */
                if (l_list_obj->sub_lists.sublist_info[l_index].num_results != 0)
                {
                    status = GSA_PLUGINMGR_RetrieveResultsFromList( pluginmgr_hndl,
                                                                l_list_obj->sub_lists.sublist_info[l_index].sublist_id,
                                                                retrieval_behaviour,
                                                                (uint32_t)l_start_index,
                                                                &(l_list_obj->sub_lists.sublist_info[l_index].num_results),
                                                                &temp_result_list );

                    if(GSA_STATUS_OK == status)
                    {
                        if (GSA_INVALID_HANDLE != temp_result_list)
                        {
                            /* If plugin status in Unknown please Update  total_result_count for that plugin inside sublist_info for
                                                 listmgr to handle indices later*/
                            if(GSA_PLUGINMGR_SUBLIST_STATE_UNKNOWN == l_list_obj->sub_lists.sublist_info[l_index].state)
                            {
                                (void)GSA_INT_LISTMGR_GetSublistTotalCount(pluginmgr_hndl,
                                                                        l_index,
                                                                        &(l_list_obj->sub_lists.sublist_info[l_index].total_result_count));
                                GSA_DBG_INFO(("Plugin with Unknown status total result count updated = %d, l_index =%d",l_list_obj->sub_lists.sublist_info[l_index].total_result_count,l_index));
                            }
                            /* Getting result from plugin DLIST and Aggregation */
                            status = GSA_LISTMGR_INT_AggregateSearchResult(listmgr_handle,
                                                                           l_index,
                                                                           temp_result_list,
                                                                           temp_list_handle,
                                                                           &l_retrieve_user_cntx);
                            if(GSA_STATUS_OK != status)
                            {
                                /* Getting result from plugin DLIST and Aggregation failed */
                                GSA_DBG_ERROR(("Getting result from plugin DLIST and Aggregation failed %d",status));
                            }
                        }
                    }
                    else
                    {
                        GSA_DBG_ERROR(("Retrieval in Sublist with loop index: %d and id: %d failed with status: %d",
                                       l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id ,status));
                    }
                }
                if (status == GSA_STATUS_OK)
                {
                    nb_successfull_plugins++;

                    if (temp_result_list == GSA_INVALID_HANDLE)
                    {
                        if (l_list_obj->sub_lists.sublist_info[l_index].update_indices != GSA_TRUE)
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].state = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
                        }
                        else
                        {
                            l_list_obj->sub_lists.sublist_info[l_index].update_indices = GSA_FALSE;
                        }
                        GSA_DBG_INFO(("Retrieval of Sublist with loop index: %d Sub List id: %d is successful but it does not have any results",
                                      l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id ,status));
                    }
                    else
                    {
                        l_list_obj->sub_lists.sublist_info[l_index].update_indices = GSA_TRUE;
                    }
                }
                else
                {
                    l_list_obj->sub_lists.sublist_info[l_index].state = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
                    (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE;

                    GSA_DBG_INFO(("Retrieval or DLIST operation of Sublist with loop index: %d and id: %d failed. So, ignoring all results from this plug-in",
                                  l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id ,status));
                }
            }
            else
            {
                GSA_DBG_INFO(("Search in Sublist with loop index: %d and ID: %d had failed. So, we are not retrieving results from this plugin",
                              l_index, l_list_obj->sub_lists.sublist_info[l_index].sublist_id));
            }
        } /* End of Plug-in For-Loop*/

        GSA_DBG_INFO(("Total plugins in the search session = %d",l_list_obj->sub_lists.num_sublists));
        GSA_DBG_INFO(("nb_successfull_plugins = %d",nb_successfull_plugins));

        if (nb_successfull_plugins > 0)
        {
            status = GSA_STATUS_OK;

            *pNum_elems = 0;

            (void)LIST_API_GetListCount( temp_list_handle, pNum_elems );

            /* Check if you have enough number of results to perform the skip operation */
            if(*pNum_elems > l_skip_index)
            {
                if ((*p_list_status) == GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF)
                {
                    (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
                }

                /* This function will calculate the number of elements skipped from each plugin */
                (void)GSA_LISTMGR_INT_CalculateSkipIndex(temp_list_handle, l_list_obj, l_skip_index);

                /* This function will destroy the result elements skipped from each plugin */
                (void)LIST_INT_DestroySkippedData(temp_list_handle, l_skip_index);

                status = GSA_LISTMGR_INT_PrepareRetrieveResultsNotify(listmgr_handle,
                                                                      pluginmgr_hndl,
                                                                      temp_list_handle,
                                                                      &l_retrieve_user_cntx,
                                                                      direction,
                                                                      skip_count,
                                                                      pStart_index,
                                                                      pNum_elems,
                                                                      result_list,
                                                                      l_skip_index,
                                                                      true);
                if((*pNum_elems == 0) && (GSA_STATUS_OK == status))
                {
                    (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
                    temp_list_handle = GSA_INVALID_HANDLE;
                }
                else
                {
                     if(GSA_STATUS_OK != status)
                     {
                        /* Getting result from plugin DLIST and Aggregation failed */
                        *pNum_elems = 0;
                        (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
                        GSA_DBG_ERROR(("GSA_LISTMGR_PrepareRetrieveResultsNotify failed %d",status));
                     }
                 }
            }
            else if(*pNum_elems == 0U)
            {
                /* There are no results to retreive. We had hit the boundary. so simply return the
                              retreival status as success and pass an Invalid list handle */
                (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
                /* No result in the list. So destroy the list */
                (void)LIST_API_DestroyList(temp_list_handle);
                temp_list_handle = GSA_INVALID_HANDLE;
            }
            else
            {
                /* No elements to skip, so destroy the list */
                (void)LIST_API_DestroyList(temp_list_handle);
                /* We dont have enough elements to skip. So make the retreival failed and set *pNum_elems to zero */
                *pNum_elems = 0;
                (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
                status = GSA_STATUS_NOT_OK;
                GSA_DBG_ERROR(("No enough results to perform skip, so failing retrieval"));
            }
        }
        else
        {
            *pNum_elems = 0;
            (*p_list_status) = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
            status = GSA_STATUS_NOT_OK;
            GSA_DBG_ERROR(("Retreival failed"));
        }
        GSA_DBG_INFO(("p_list_status =%d",*p_list_status));
    }while(iterator_flag);

    GSA_DBG_INFO(("p_list_status =%d,start_index = %d, end_index = %d,pStart_index = %d",
        *p_list_status,l_list_obj->state.start_index,l_list_obj->state.end_index,*pStart_index));
    GSA_DBG_INFO(("While Exiting Value of pNum_elems : %d",*pNum_elems));

    GSA_DBG_EXIT((status));

    return status;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_ResetResultIndex(GSA_LISTMGR_INSTANCE listmgr_instance)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    uint32_t l_index;

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_instance);

    if( NULL != l_list_obj )
    {
        status = GSA_STATUS_OK;

        /* Reset the indices */
        l_list_obj->state.start_index   = 0U;
        l_list_obj->state.end_index     = 0U;

        /* Reset the sublist info */
        for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
        {
            l_list_obj->sub_lists.sublist_info[l_index].next_index =  0;
            l_list_obj->sub_lists.sublist_info[l_index].prev_index = -1;
        }

        /* Reset cache accordingly once cache implementation is in place */
    }
    return status;
}




/*******************************************************************************

                AutoComplete related functions go here

*******************************************************************************/
/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_CreateAutoCompleteInstance( GSA_LISTMGR_INSTANCE *listmgr_instance,
                                                         const GSA_LISTMGR_AUTOCOMPLETE_CONFIG *config_info )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    uint32_t l_index;
    GEN_LIST_HANDLE  sort_list_handle = GSA_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_LISTMGR_CreateAutoCompleteInstance"));

    if( (NULL != listmgr_instance) &&
        (NULL != config_info) )
    {
        status = GSA_STATUS_OUT_OF_RESOURCE;
        for( l_index = 0U; l_index < GSA_MAX_LISTMGR_AUTOCOMPLETE_INSTANCE; l_index++ )
        {
            if( GSA_FREE == f_listmgr_autocomplete_instance[l_index].availability )
            {
                status = GSA_STATUS_OK;
                  f_listmgr_autocomplete_instance[l_index].availability = GSA_ALLOCATED;

                memcpy( &f_listmgr_autocomplete_instance[l_index].config_info,
                        config_info,
                        sizeof(GSA_LISTMGR_AUTOCOMPLETE_CONFIG) );
                /*Adding 1 in order to not have handle as INVALID_HANDLE as index can hae a value zero which is
                the default value given to an INVALID_HANDLE*/
                *listmgr_instance = l_index + 1U;
                break;
            }
        }

        /* Create the temp list for collating the results for both quick and complete modes as
           duplicate results has to be removed in quick mode also. */
        if(l_index < GSA_MAX_LISTMGR_AUTOCOMPLETE_INSTANCE)
        {
            status = GSA_INT_ListMgr_CreateListAutoComplete(&sort_list_handle,
                                                            config_info);
			
            f_listmgr_autocomplete_instance[l_index].config_info.sort_list_handle = sort_list_handle;

            GSA_DBG_INFO(("sort handle created = %u",sort_list_handle));
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_INT_LISTMGR_InsertACResultsToList
*
******************************************************************************/
/*!
*  \brief       : This function will insert AC results retrieved from All plugins
*                 (in both complete and quick modes) into List for collation and
*                 also sort plugins next char set results.
*
*  \param[in]   : pluginmgr_inst - Plugin Manager handle
*  \param[in]   : auto_config_info - Autocomplete config info with list sort handle
*  \param[in]   : sublist_ids - Reference to Array of sublist ids.
*  \param[in]   : num_sublists - number of sublists
*  \param[out]  : next_char_set - Reference to Next character set-system string handle
*  \param[out]  : max_results_avail - Reference to Maximum number of available results
*  \param[in]   : reqd_count - Required number of results
*
*  \return      : #GSA_STATUS_OK              : success
*                not equal to #GSA_STATUS_OK  : failure
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_LISTMGR_InsertACResultsToList( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                               GSA_LISTMGR_AUTOCOMPLETE_CONFIG auto_config_info,
                                                               const uint32_t *sublist_ids,
                                                               uint32_t num_sublists,
                                                               GSA_SYSTEM_STRING *next_char_set,
                                                               uint32_t *max_results_avail,
                                                               uint32_t reqd_count )
{
    GSA_BASIC_STATUS                    status = GSA_STATUS_OK;
    LIST_STATUS                         l_status = LIST_STATUS_OK;
    int                                 l_index = 0U;
    uint32_t                            result_index = 0U;
    GSA_RESULT_SYSTEM_DLIST             temp_result_list = GSA_INVALID_HANDLE;
    SYSTEMUTIL_DLIST_ListNode_t         temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    uint32_t                            main_list_count = 0U;
    SYSTEM_STATUS                       sys_status = SYSTEMUTIL_STATUS_FAILED;
    GSA_INT_LISTMGR_PRIVATE_DATA        l_private_data;
    GSA_INT_LISTMGR_GEN_LIST_USER_CNTX  l_retrieve_user_cntx;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT*    p_Auto_result_element;
    GSA_SYSTEM_STRING                   *p_next_char_strings = NULL;
    uint32_t                            nb_of_next_char_handles = 0U;
    uint32_t                            plugin_result_count = 0U;
    GSA_SYSTEM_STRING temp_next_char_set = SYSTEMSTRING_NULL_HANDLE;
    bool results_ready;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_InsertACResultsToList"));

    p_next_char_strings = (GSA_SYSTEM_STRING *)GSA_PORT_malloc(
                                                   GSA_LISTMGR_MAX_SUBLIST*(sizeof(GSA_SYSTEM_STRING)));

    /* Initialise Next char set handles to Invalid value */
    if(NULL != p_next_char_strings)
    {
        for(l_index = 0; l_index < (int)GSA_LISTMGR_MAX_SUBLIST; l_index++)
        {
            p_next_char_strings[l_index] = SYSTEMSTRING_NULL_HANDLE;
        }
    }

    for(l_index = 0; l_index < (int)num_sublists; l_index++)
    {
        status = GSA_STATUS_OK;
        plugin_result_count = 0U;
        temp_result_list = GSA_INVALID_HANDLE;
        temp_next_char_set = SYSTEMSTRING_NULL_HANDLE;

        status = GSA_PLUGINMGR_GetAutoCompleteResults( pluginmgr_inst,
                                                       sublist_ids[l_index],
                                                       &temp_next_char_set,
                                                       &plugin_result_count,
                                                       &temp_result_list );
        results_ready = false;

        if(GSA_STATUS_OK != status)
        {
            GSA_DBG_ERROR(("Failed to get Plugin[%lu] AC results - status 0x%x", l_index, status));
        }

        GSA_DBG_INFO(("total number of results = %d",plugin_result_count));
        GSA_DBG_INFO(("maximum results available = %d",*max_results_avail));
        l_private_data.type = GSA_INT_LISTMGR_PRIVATE_DATA_TYPE_RETRIEVE;
        l_private_data.data.retrieve_private_data.sublist_index = (int)l_index;

        /* If Autocomplete type is Quick and required results are obtained
           then destroy remaining plugin results. */
        if((GSA_INVALID_HANDLE == temp_result_list) ||
           ((GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK == auto_config_info.search_type) &&
            (main_list_count >= reqd_count)))
        {
            if(GSA_INVALID_HANDLE != temp_result_list)
            {
                (void)GSA_INT_DestroyDListResultsAndDList(temp_result_list,
                                                          GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
            }
            results_ready = true;
        }
        if(false == results_ready)
        {
            plugin_result_count = 0U;
            sys_status = SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)temp_result_list,
                                                &plugin_result_count );

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Count failed"));
            }

            *max_results_avail += plugin_result_count;

            if ((NULL != p_next_char_strings) &&
                (0U != plugin_result_count) &&
                (SYSTEMSTRING_NULL_HANDLE != temp_next_char_set))
            {
                p_next_char_strings[nb_of_next_char_handles] = temp_next_char_set;
                nb_of_next_char_handles++;
            }
            else if(SYSTEMSTRING_NULL_HANDLE != temp_next_char_set)
            {
                /* Destroy Plugin's Next Char set as either result count is zero
                   or NULL output string list */
                (void)SYSTEMSTRING_Destroy(temp_next_char_set);
            }
            else
            {
                GSA_DBG_ERROR(("plugin[%lu] Invalid Char Set Handle", l_index));
            }

            GSA_DBG_INFO(("The number of nodes in the temp list = %d",plugin_result_count));
            for( result_index = 0U;
                 result_index < plugin_result_count;
                 result_index++ )
            {
                p_Auto_result_element = NULL;
                temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

                l_private_data.data.retrieve_private_data.result_index = (int)result_index;

                sys_status = SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)temp_result_list,
                                                          &temp_node );

                if((SYSTEMUTIL_STATUS_OK != sys_status) ||
                   (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == temp_node))
                {
                    GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_RemoveFirst failed"));
                    break;
                }

                p_Auto_result_element = (GSA_AUTOCOMPLETE_RESULT_ELEMENT*)SYSTEMUTIL_DLIST_NodeGet(temp_node);

                if(NULL == p_Auto_result_element)
                {
                    GSA_DBG_ERROR(("NULL AC Result at indx %lu", result_index));
                    /* Destroy node as node data is invalid */
                    (void)SYSTEMUTIL_DLIST_NodeDestroy(temp_node);
                }
                else
                {
                    if(GSA_STRING_TYPE_SYSTEM_STRING == p_Auto_result_element->result_name.string_type)
                    {
                        GSA_DBG_INFO(("index = %d system string handle = 0x%x",result_index,
                             p_Auto_result_element->result_name.string.system_string));
                    }
                    else if(GSA_STRING_TYPE_PLAIN_STRING== p_Auto_result_element->result_name.string_type)
                    {
                        GSA_DBG_INFO(("index = %d result string going to sort with str len = %d ",result_index,
                             p_Auto_result_element->result_name.string.plain_string.string_len));
                    }
                    else
                    {
                        GSA_DBG_ERROR(("Un identified string type in the auto compelte result element.."));
                    }

                    /* Put the node in to temp sort list */
                    GSA_DBG_INFO(("sort_list_handle = %u",auto_config_info.sort_list_handle));
                    l_status = LIST_API_InsertData( auto_config_info.sort_list_handle,
                                                    &temp_node,
                                                    &l_private_data,
                                                    &l_retrieve_user_cntx,
                                                    LIST_INSERT_OPTIONS_COPY_DATA );

                    main_list_count = 0U;
                    (void)LIST_API_GetListCount(auto_config_info.sort_list_handle, &main_list_count);
                }

                if((main_list_count >= reqd_count) &&
                   (GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK == auto_config_info.search_type))
                {
                    status = GSA_STATUS_OK;
                    GSA_DBG_INFO(("quick mode -> total number ofreults = %d",main_list_count));
                    /* Got enough num of results. Break now by setting
                       result index to plugin result count. */
                    result_index = plugin_result_count;
                }
            }

            /* Destroy Dlist nodes and Dlist */
            (void)GSA_INT_DestroyDListResultsAndDList(temp_result_list, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
        }
    }

    if(NULL != p_next_char_strings)
    {
        /* Sort the next character handles */
        if(nb_of_next_char_handles > 1U)
        {
            GSA_DBG_INFO(("Details of params passsing to GSA_INT_SorT_Merge_Arr_GSASystem_String"));
            GSA_DBG_INFO(("Number of result eleents. = %d",main_list_count));
            GSA_DBG_INFO(("Number of next char handeles = %d",nb_of_next_char_handles));
            GSA_DBG_INFO(("The configured auto complete search language = %d",
                                                   auto_config_info.search_lang));
            GSA_DBG_INFO(("THe system string handles as next chars..."));
            for(l_index = 0; l_index < (int)nb_of_next_char_handles;l_index++)
            {
                GSA_DBG_INFO(("%dth handle = 0x%x",l_index,p_next_char_strings[l_index]));
            }

            status = GSA_INT_SorT_Merge_Arr_GSASystem_String(
                                                        main_list_count,
                                                        nb_of_next_char_handles,
                                                        p_next_char_strings,
                                                        auto_config_info.search_lang,
                                                        next_char_set );
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("Next char set sorting failed 0x%x", status));
            }

            /* Destroy the system string handles which we got from plugins.
               We have to destroy these handles only if we have more than one
               handle as, in this case the function GSA_INT_SorT_Merge_Arr_GSASystem_String
               will be creating a new systemstring handle after merging all the handles
               from plug-ins. If we have only one hanlde we will not call this function
               and passing the same handle which we got from the plug-in
               to the GSA clinet */
            for(l_index = 0;l_index < (int)GSA_LISTMGR_MAX_SUBLIST;l_index ++)
            {
                if(SYSTEMSTRING_NULL_HANDLE != p_next_char_strings[l_index])
                {
                    (void)SYSTEMSTRING_Destroy(p_next_char_strings[l_index]);
                }
            }
        }
        else
        {
            /* Update Next char set with p_next_char_strings First system string handle
               for both single and zero(invalid handle) char set handles */
            *next_char_set = p_next_char_strings[0];
        }
        GSA_PORT_free((void *)p_next_char_strings);
    }

    l_status = l_status;

    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_INT_CollateAutoCompleteResults
*
******************************************************************************/
/*!
*  \brief       : This function will provide collated AC results and next char
*                 set with maximum available results count in both complete
*                 and quick modes.
*
*  \param[in]   : pluginmgr_inst - Plugin Manager handle
*  \param[in]   : main_result_list - System Dlist handle which will be updated with
*                                    results.
*  \param[in]   : auto_config_info - Autocomplete config info with list sort handle
*  \param[in]   : sublist_ids - Reference to Array of sublist ids.
*  \param[in]   : num_sublists - number of sublists
*  \param[out]  : next_char_set - Reference to Next character set-system string handle
*  \param[out]  : max_results_avail - Reference to Maximum number of available results
*  \param[in]   : reqd_count - Required number of results
*
*  \return      : #GSA_STATUS_OK              : success
*                not equal to #GSA_STATUS_OK  : failure
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_INT_CollateAutoCompleteResults( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                             GSA_RESULT_SYSTEM_DLIST main_result_list,
                                                             GSA_LISTMGR_AUTOCOMPLETE_CONFIG auto_config_info,
                                                             const uint32_t *sublist_ids,
                                                             uint32_t num_sublists,
                                                             GSA_SYSTEM_STRING *next_char_set,
                                                             uint32_t *max_results_avail,
                                                             uint32_t reqd_count )
{
    GSA_BASIC_STATUS                    ret_status = GSA_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMUTIL_STATUS_FAILED;
    int                                 l_index = 0U;
    uint32_t                            sortListCount = 0U;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT*    p_Auto_result_element = NULL;
    SYSTEMUTIL_DLIST_ListNode_t         temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_CollateAutoCompleteResults"));

    GSA_DBG_INFO(("THe auto complete search type = %d",auto_config_info.search_type));

    if((GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK == auto_config_info.search_type) ||
       (GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE == auto_config_info.search_type))
    {
        ret_status = GSA_INT_LISTMGR_InsertACResultsToList(pluginmgr_inst,
                                                           auto_config_info,
                                                           sublist_ids,
                                                           num_sublists,
                                                           next_char_set,
                                                           max_results_avail,
                                                           reqd_count);

        /*Take the nodes from sort list and put in to main list*/
        (void)LIST_API_GetListCount( auto_config_info.sort_list_handle, &sortListCount );
        GSA_DBG_INFO(("Nodes in the sorted list = %d", sortListCount));

        for( l_index = 0; l_index < (int)sortListCount; l_index++ )
        {
            p_Auto_result_element = NULL;
            temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

            (void)LIST_API_GetFromIndex ( auto_config_info.sort_list_handle,
                                          &temp_node,
                                          (void*)NULL,
                                          l_index );

            if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != temp_node)
            {
                p_Auto_result_element = (GSA_AUTOCOMPLETE_RESULT_ELEMENT*)SYSTEMUTIL_DLIST_NodeGet(temp_node);
            }
            else
            {
                GSA_DBG_ERROR(("Invalid sorted Dlist node at index %lu", l_index));
            }

            if(NULL == p_Auto_result_element)
            {
                GSA_DBG_ERROR(("Results is NULL at indx %lu", l_index));
            }
            else
            {
                GSA_DBG_INFO(("string type = %d",p_Auto_result_element->result_name.string_type));

                if(GSA_STRING_TYPE_SYSTEM_STRING == p_Auto_result_element->result_name.string_type)
                {
                    GSA_DBG_INFO(("index = %d system string handle = 0x%x nb_results %d",l_index,
                         p_Auto_result_element->result_name.string.system_string,
                         p_Auto_result_element->nb_results));
                }
                else if(GSA_STRING_TYPE_PLAIN_STRING== p_Auto_result_element->result_name.string_type)
                {
                   GSA_DBG_INFO(("index = %d result string after sorting = %d nb_results %d",l_index,
                         p_Auto_result_element->result_name.string.plain_string.string_len,
                         p_Auto_result_element->nb_results));
                }
                else
                {
                    GSA_DBG_ERROR(("Un identified string type in the auto compelte result element.."));
                }
            }

            GSA_DBG_INFO(("Node = 0X%X",temp_node));
            sys_status = SYSTEMUTIL_DLIST_Append(main_result_list,
                                                 temp_node );

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Append failed for %d index",l_index));
                break;
            }
        }
        /* Delete the nodes and but sort list handle should not be destroyed
           as it will be used for subsequent collations. */
        (void)LIST_API_PurgeData(auto_config_info.sort_list_handle);
    }
    else
    {
        GSA_DBG_ERROR(("Unknown search type.."));
        ret_status = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(ret_status);
    return ret_status;
}



/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_RetriveAutoCompleteResults( GSA_LISTMGR_INSTANCE listmgr_inst,
                                                         GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                         GSA_RESULT_SYSTEM_DLIST *l_result_list,
                                                         uint32_t reqd_count,
                                                         GSA_SYSTEM_STRING *next_char_set,
                                                         uint32_t *max_reults_avail,
                                                         bool *isComplete)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    GSA_LISTMGR_AUTOCOMPLETE_INSTANCE *l_listmgr_ac_handle = NULL;
    uint32_t num_sublists = GSA_MAX_SEARCH_SOURCES;
    uint32_t sublist_ids[GSA_MAX_SEARCH_SOURCES];
    uint32_t total_count = 0U;

    GSA_DBG_ENTER(("GSA_LISTMGR_RetriveAutoCompleteResults"));

    l_listmgr_ac_handle = GSA_INT_LISTMGR_GetListmgrAutocompleteInstance(listmgr_inst);
    if((NULL != l_listmgr_ac_handle ) &&
       (NULL != l_result_list) &&
       (NULL != next_char_set))
    {
        /* Check if this is the final set of data */
        *isComplete = FALSE;
        (void)GSA_PLUGINMGR_isAutoCompleteFinished( pluginmgr_inst,
                                                    isComplete );
        /* Get sub list ids - Only completed plugins are returned, so call this on every call */
        status = GSA_PLUGINMGR_GetNumAutoCompleteLists( pluginmgr_inst,
                                                        sublist_ids,
                                                        &num_sublists );
        if(GSA_STATUS_OK == status)
        {
            (void)GSA_PLUGINMGR_GetTotalNumAutoCompleteResults( pluginmgr_inst,
                                                          sublist_ids,
                                                          num_sublists,
                                                          &total_count );

            status = GSA_STATUS_FAILED;

            if( (TRUE ==*isComplete) ||
                (total_count != 0U ) ) /* CQ1715704: AC to always pass on any number of results it has. */
            {/* Proceed to collation only if you have enough number of results or
                search is complete */
                /* Search requirement is satisfied, so make isComplete true */
                *isComplete = TRUE;

                sys_status = SYSTEMUTIL_DLIST_Create((SYSTEMUTIL_DLIST_List_t *)l_result_list,
                                                     g_gsa_context,
                                                     reqd_count );

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Create failed status = 0x %x", sys_status));
                }
                else
                {
                    GSA_DBG_INFO(("search type = %d",l_listmgr_ac_handle->config_info.search_type));

                    status = GSA_LISTMGR_INT_CollateAutoCompleteResults(pluginmgr_inst,
                                                                     *l_result_list,
                                                                     l_listmgr_ac_handle->config_info,
                                                                     sublist_ids,
                                                                     num_sublists,
                                                                     next_char_set,
                                                                     max_reults_avail,
                                                                     reqd_count );
                }
            }
        }
        else
        {
            GSA_DBG_ERROR(("Failed to fetch num of sub_lists from plugin_mgr" ));
        }

        if(GSA_STATUS_OK != status)
        {
            /* Destroy results and reset handles to invalid values. */
            if(GSA_INVALID_HANDLE != *l_result_list)
            {
                (void)GSA_INT_DestroyDListResultsAndDList(*l_result_list, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
                *l_result_list = GSA_INVALID_HANDLE;
            }

            if(SYSTEMSTRING_NULL_HANDLE != *next_char_set)
            {
                (void)SYSTEMSTRING_Destroy(*next_char_set);
                *next_char_set = SYSTEMSTRING_NULL_HANDLE;
            }
        }
    }

    GSA_DBG_EXIT((status));
    return status;
}

void GSA_LISTMGR_InserDataForParamValue(GEN_LIST_HANDLE     list_handle,
                                        SYSTEMUTIL_DLIST_ListNode_t     *pNode_to_insert,
                                        uint32_t            l_index)
{

    GSA_INT_LISTMGR_PRIVATE_DATA            l_private_data;
    GSA_INT_LISTMGR_GEN_LIST_USER_CNTX      l_retrieve_user_cntx;

    l_private_data.type = GSA_INT_LISTMGR_PRIVATE_DATA_TYPE_RETRIEVE;
    l_private_data.data.retrieve_private_data.result_index = (int)l_index;

    (void)LIST_API_InsertData(  list_handle,
                                pNode_to_insert,
                                &l_private_data,
                                &l_retrieve_user_cntx,
                                LIST_INSERT_OPTIONS_COPY_DATA );


}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static int GSA_INT_LISTMGR_GetResultTypeSortPriority(GSA_RESULT_ELEMENT_TYPE result_elem_type)
{
    /* Will take result elem type and will return the priority */
    int sort_priority;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_GetResultTypeSortPriority"));
    switch(result_elem_type)
    {
        case GSA_RESULT_ELEM_TYPE_SI_EVENT:
        {
            sort_priority = 1;
            break;
        }
        case GSA_RESULT_ELEM_TYPE_DVR_EVENT:
        {
            sort_priority = 2;
            break;
        }
        case GSA_RESULT_ELEM_TYPE_VOD_ASSET:
        case GSA_RESULT_ELEM_TYPE_PDL_ASSET:
        case GSA_RESULT_ELEM_TYPE_CATCHUP_TV_ASSET:
        case GSA_RESULT_ELEM_TYPE_RESTART_TV_ASSET:
        case GSA_RESULT_ELEM_TYPE_DLNA_ASSET:
        case GSA_RESULT_ELEM_TYPE_VOD_LIBRARY_ASSET:
        {
            sort_priority = 3;
            break;
        }
        default:
        {
            GSA_DBG_ERROR(("ERROR :: Unknown Result type. type = %d!!! Fix now!!!", result_elem_type));
            sort_priority = 0xFFFF;
            break;
        }

    }
    GSA_DBG_EXIT(sort_priority);
    return sort_priority;
}


/*******************************************************************************

                GEN_list related functions go here

*******************************************************************************/
/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_LISTMGR_ListStatusConvert (LIST_STATUS status)
{
    struct l_conv_tbl
    { /* Local struct */
        LIST_STATUS         list_status;
        GSA_BASIC_STATUS    gsa_status;
    };
    struct l_conv_tbl tbl[] = {
                                {LIST_STATUS_OK,                GSA_STATUS_OK},
                                {LIST_STATUS_NOT_OK,            GSA_STATUS_NOT_OK},
                                {LIST_STATUS_ELEM_OUT_OF_RANGE, GSA_STATUS_NOT_OK},
                                {LIST_STATUS_INVALID_PARAM,     GSA_STATUS_INVALID_PARAM},
                                {LIST_STATUS_OUT_OF_MEMORY,     GSA_STATUS_OUT_OF_MEMORY}
                              };
    register uint32_t l_index; /* register!!! Compiler will love me :) */
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_NOT_OK;

    for(l_index = 0U; l_index < ((sizeof(tbl))/(sizeof(struct l_conv_tbl ))); l_index++ )
    {
        if( tbl[l_index].list_status == status )
        {
            gsa_status = tbl[l_index].gsa_status;
            break;
        }
    }
    return gsa_status;
}
/****************************************************************************
*
*  Function Name :GSA_INT_LISTMGR_IsNowPlayingEvent
*
******************************************************************************/
/*!
*  \brief Given the start time the function returns if it is a now playing event.
*
*  \param[in] start_time :start time of the event to be checked
*  \param[out]  --
*  \return    bool : True if it is a now playing event
*                        False otherwise
*
******************************************************************************/
static GSA_BOOLEAN GSA_INT_LISTMGR_IsNowPlayingEvent(uint32_t start_time)
{
    GSA_BOOLEAN  now_playing = GSA_FALSE;
    SYSTEMTIME_TIMEDATE  systemtime;
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_IsNowPlayingEvent"));

    status = status; /* to remove PC Lint warning */
    /*find current time*/
    status = SYSTEMTIME_GetTime(&systemtime);

    if (start_time <= systemtime)
    {
        now_playing = GSA_TRUE;
    }

    GSA_DBG_EXIT(now_playing);

    return(now_playing);
}

/****************************************************************************
*
*  Function Name :GSA_INT_LISTMGR_GetSpecialChronologicalSortValue
*
******************************************************************************/
/*!
*  \brief The function decides the special chronological sort value based on the
*         source type and start time of the event.
*         The sort by special chronology is done the following way:
*         1) Now playing - broadcast events
*         2) VOD events
*         3) Recorded events
*         4) Future playing - broadcast event
*
*  \param[in]  start_time : event start time
*              type : type of event source, either SI,VOD or DVR
*  \param[out] --
*  \return     uint32_t : special chronological value which will be used for sorting.
*
******************************************************************************/
static uint32_t GSA_INT_LISTMGR_GetSpecialChronologicalSortValue (uint32_t start_time,
                                                      GSA_RESULT_ELEMENT_TYPE type)
{
    GSA_LISTMGR_SORT_SECIAL_CHRON_VALUE cronological_order = GSA_LISTMGR_SPECIAL_CHRONOLOGICAL_DEFAULT;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_GetSpecialChronologicalSortValue"));

    switch (type)
    {
        case GSA_RESULT_ELEM_TYPE_SI_EVENT:
        {
            if (GSA_INT_LISTMGR_IsNowPlayingEvent(start_time))
            {
                cronological_order = GSA_LISTMGR_SPECIAL_CHRONOLOGICAL_SI_NOW;
            }
            else
            {
                cronological_order = GSA_LISTMGR_SPECIAL_CHRONOLOGICAL_SI_LATER;
            }
        }
        break;

        case GSA_RESULT_ELEM_TYPE_VOD_ASSET:
        {
            cronological_order = GSA_LISTMGR_SPECIAL_CHRONOLOGICAL_VOD;
        }
        break;

        case GSA_RESULT_ELEM_TYPE_DVR_EVENT:
        {
            cronological_order= GSA_LISTMGR_SPECIAL_CHRONOLOGICAL_RECORDED;
        }
        break;

        default:
        break;
    }

    GSA_DBG_EXIT(cronological_order);

    return ((uint32_t)cronological_order);
}

/****************************************************************************
*
*  Function Name :GSA_INT_LISTMGR_GetVideoFormatSortValue
*
******************************************************************************/
/*!
*  \brief The function decides the video format sort value giving priority to
*          3D , HD and then SD
*
*
*  \param[in] video_format : video format mask
*  \param[out] --
*  \return    uint32_t : video format value which will be used for sorting
*
******************************************************************************/
static uint32_t GSA_INT_LISTMGR_GetVideoFormatSortValue (uint32_t video_format)
{
    GSA_LISTMGR_SORT_VIDEO_FORMAT video_format_sort_value = GSA_LISTMGR_SORT_VIDEO_FORMAT_DEFAULT;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_GetVideoFormatSortValue"));
    
    if (video_format & GSA_RESULT_ATTRIB_3D)
    {
        video_format_sort_value = GSA_LISTMGR_SORT_VIDEO_FORMAT_3D;
    }
    else if (video_format & GSA_RESULT_ATTRIB_HD)
    {
        video_format_sort_value = GSA_LISTMGR_SORT_VIDEO_FORMAT_HD;
    }
    else if (video_format & GSA_RESULT_ATTRIB_UHD_4K)
    {
        video_format_sort_value = GSA_LISTMGR_SORT_VIDEO_FORMAT_UHD_4K;
    }
    else if (video_format & GSA_RESULT_ATTRIB_UHD_HDR10)
    {
        video_format_sort_value = GSA_LISTMGR_SORT_VIDEO_FORMAT_UHD_HDR10;
    }
    else if (video_format & GSA_RESULT_ATTRIB_UHD_HDR10_PLUS)
    {
        video_format_sort_value = GSA_LISTMGR_SORT_VIDEO_FORMAT_UHD_HDR10_PLUS;
    }
    else if (video_format & GSA_RESULT_ATTRIB_UHD_HLG)
    {
        video_format_sort_value = GSA_LISTMGR_SORT_VIDEO_FORMAT_UHD_HLG;
    }
    else if (video_format & GSA_RESULT_ATTRIB_SD)
    {
        video_format_sort_value = GSA_LISTMGR_SORT_VIDEO_FORMAT_SD;
    }
    else
    {
        GSA_DBG_INFO(("video_format_sort_value: %d",video_format_sort_value));
    }

    GSA_DBG_EXIT(video_format_sort_value);

    return ((uint32_t)video_format_sort_value);
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief - This function compares the two result elements.
*
*
*  \param[in] - pDataHandle_1 : first result element to be compared.
*  \param[in] - pDataHandle_2 : second result element to be compared.
*  \param[in] - sort_field    : the sort field for comparison.
*  \param[in] - p_sort_info   : sort info for comparison.
*  \param[in] - search_lang   : search language for comparison.

*  \param[out]
*  \return
*
******************************************************************************/
static int GSA_INT_LISTMGR_ResultElemComp( DATA_HANDLE pDataHandle_1,
                                      DATA_HANDLE pDataHandle_2,
                                      int sort_field,
                                      const GSA_LISTMGR_SORT_INFO *p_sort_info,
                                      GSA_SEARCH_LANGUAGE search_lang)
{
    GSA_RESULT_ELEM *l_data[2] = {NULL, NULL};
    GSA_LISTMGR_SORT_FIELD l_sort_field = (GSA_LISTMGR_SORT_FIELD)sort_field;
/*   char *sample_str[2] = {NULL, NULL};*/
    GSA_RESULT_STRING *result_string[2] = { NULL, NULL };
    uint32_t sample_int[2]   = {0, 0};
    uint32_t l_index;
    int return_val = 0;
    int8_t  error_flag = 0;         /* 0->no_error, -1 -> Error */
    GSA_BOOLEAN sort_field_validity[2] ;
    uint8_t source_index = 0U;
    GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET *pAudio_asset = NULL;
    GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET *pImage_asset = NULL;
    GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET *pVideo_asset = NULL;
    GSA_RESULT_ELEMENT_DLNA_CONTAINER *pContainer = NULL;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_ResultElemComp"));


    GSA_DBG_INFO(("sort field=%d\n",sort_field));

    l_data[0] = (GSA_RESULT_ELEM *)pDataHandle_1;
    l_data[1] = (GSA_RESULT_ELEM *)pDataHandle_2;

    if( ( NULL != l_data[0] ) &&
        ( NULL != l_data[1] ) )
    {
        for(l_index = 0U; l_index < 2U; l_index++)
        {
           GSA_DBG_INFO(("Result type=%d",l_data[l_index]->type));
           sort_field_validity[l_index] = GSA_TRUE;
            switch( l_data[l_index]->type )
            {
                case GSA_RESULT_ELEM_TYPE_SI_EVENT:
                {
                    switch(l_sort_field)
                    {
                        case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.si_info.result_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.si_info.sort_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.si_info.start_time;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RELEVANCY:
                        {
                            sample_int[l_index] = l_data[l_index]->relevancy_score;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_GENRE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.si_info.genre;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SPECIAL_CHRONOLOGICAL:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetSpecialChronologicalSortValue(l_data[l_index]->elem.si_info.start_time,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_STAR_RATING:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.si_info.star_rating;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_YEAR_OF_RELEASE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.si_info.year_of_release;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_VIDEO_FORMAT:
                        {

                            sample_int[l_index] = GSA_INT_LISTMGR_GetVideoFormatSortValue(l_data[l_index]->elem.si_info.event_flag);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.si_info.date;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SOURCE_ORDER:
                        {
                            GSA_DBG_INFO(("Number of sources = %d",p_sort_info->source_ordering_info.num_sources));
                            for (source_index = 0U;
                                    source_index < (p_sort_info->source_ordering_info.num_sources);
                                               source_index++)
                            {
                               if (GSA_SEARCH_SOURCE_SI == p_sort_info->source_ordering_info.source[source_index])
                               {
                                    sample_int[l_index] = source_index;
                                    break;
                               }
                            }
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_SEASON_NUMBER:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.si_info.season_num;
                            break;
                        }
                         case GSA_LISTMGR_SORT_FIELD_RESULT_EPISODE_NUMBER:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.si_info.episode_num;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_LCHANNEL_NUMBER:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.si_info.extended_info,
                                                                                            GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                         case GSA_LISTMGR_SORT_FIELD_RESULT_POPULARITY_RATING:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.si_info.extended_info,
                                                                                    GSA_PARAM_TYPE_POPULARITY_RATING, l_data[l_index]->type);
                            break;
                        }
                         case GSA_LISTMGR_SORT_FIELD_RESULT_EXHIBITION_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.si_info.extended_info,
                                                                                    GSA_PARAM_TYPE_EXHIBITION_TIME, l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST:
                        {
                            sample_int[l_index] = GSA_CONTENT_SORT_INDEX_DEFAULT;
                            break;
                        }
                        default:
                        {
                            sort_field_validity[l_index] = GSA_FALSE;
                            break;
                        }
                    }
                    break;
                }
                case GSA_RESULT_ELEM_TYPE_DVR_EVENT:
                {
                    switch(l_sort_field)
                    {
                        case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.dvr_info.result_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.dvr_info.sort_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME:
                        {
                            /*CQ01494205*/
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.dvr_info.extended_info,
                                                                                            GSA_PARAM_TYPE_SCHEDULED_START_TIME,
                                                                                            l_data[l_index]->type);
                            if(0 == sample_int[l_index])
                            {/* This condition may hit for FUSION platform only, retaining logic for backward compatibility*/
                                /* For Evolution, START_TIME value shall be read from ScheduledStart time field from extended PBag only.*/
                                sample_int[l_index] = l_data[l_index]->elem.dvr_info.recorded_time;
                                GSA_DBG_INFO(("Reading GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME value from recorded_time field"));
                            }
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_EXPIRATION_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.dvr_info.extended_info,
                                                                                            GSA_PARAM_TYPE_EXPIRATION_TIME,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RELEVANCY:
                        {
                            sample_int[l_index] = l_data[l_index]->relevancy_score;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_GENRE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.dvr_info.genre;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SPECIAL_CHRONOLOGICAL:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetSpecialChronologicalSortValue(l_data[l_index]->elem.dvr_info.recorded_time,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_STAR_RATING:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.dvr_info.star_rating;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_YEAR_OF_RELEASE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.dvr_info.year_of_release;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_VIDEO_FORMAT:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetVideoFormatSortValue(l_data[l_index]->elem.dvr_info.dvr_flag);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.dvr_info.recorded_time;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SOURCE_ORDER:
                        {
                            for (source_index = 0U;
                                    source_index < p_sort_info->source_ordering_info.num_sources;
                                                source_index++)
                            {
                               if (GSA_SEARCH_SOURCE_DVR == p_sort_info->source_ordering_info.source[source_index])
                               {
                                    sample_int[l_index] = source_index;
                                    break;
                               }
                            }
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.dvr_info.date;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_SEASON_NUMBER:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.dvr_info.season_num;
                            break;
                        }
                         case GSA_LISTMGR_SORT_FIELD_RESULT_EPISODE_NUMBER:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.dvr_info.episode_num;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_LCHANNEL_NUMBER:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.dvr_info.extended_info,
                                                                                            GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                         case GSA_LISTMGR_SORT_FIELD_RESULT_POPULARITY_RATING:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.dvr_info.extended_info,
                                                                                    GSA_PARAM_TYPE_POPULARITY_RATING, l_data[l_index]->type);
                            break;
                        }
                         case GSA_LISTMGR_SORT_FIELD_RESULT_EXHIBITION_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.dvr_info.extended_info,
                                                                                    GSA_PARAM_TYPE_EXHIBITION_TIME, l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_DOWNLOAD_END_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.dvr_info.extended_info,
                                                                                    GSA_PARAM_TYPE_PDL_DOWNLOAD_END_TIME, l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_RECORDED_DURATION:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.dvr_info.duration;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST:
                        {
                            sample_int[l_index] = GSA_CONTENT_SORT_INDEX_DEFAULT;
                            break;
                        }
                        default:
                        {
                            sort_field_validity[l_index] = GSA_FALSE;
                            break;
                        }
                    }
                    break;
                }
                case GSA_RESULT_ELEM_TYPE_VOD_ASSET:
                {
                    switch(l_sort_field)
                    {
                        case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.vod_info.result_name);

                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.vod_info.sort_name);

                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_info.start_time;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RELEVANCY:
                        {
                            sample_int[l_index] = l_data[l_index]->relevancy_score;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_GENRE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_info.genre;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SPECIAL_CHRONOLOGICAL:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetSpecialChronologicalSortValue(l_data[l_index]->elem.vod_info.start_time,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_STAR_RATING:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_info.star_rating;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_YEAR_OF_RELEASE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_info.year_of_release;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_VIDEO_FORMAT:
                        {

                            sample_int[l_index] = GSA_INT_LISTMGR_GetVideoFormatSortValue(l_data[l_index]->elem.vod_info.asset_flags);
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_info.added_time;
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_SOURCE_ORDER:
                        {
                            for (source_index = 0U;
                                    source_index < p_sort_info->source_ordering_info.num_sources;
                                                source_index++)
                            {
                               if (GSA_SEARCH_SOURCE_VOD == p_sort_info->source_ordering_info.source[source_index])
                               {
                                   sample_int[l_index] = source_index;
                                   break;
                               }
                            }
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_info.date;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_SEASON_NUMBER:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_info.season_num;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_EPISODE_NUMBER:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_info.episode_num;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_LCHANNEL_NUMBER:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.vod_info.extended_info,
                                                                                            GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                         case GSA_LISTMGR_SORT_FIELD_RESULT_POPULARITY_RATING:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.vod_info.extended_info,
                                                                                            GSA_PARAM_TYPE_POPULARITY_RATING,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                         case GSA_LISTMGR_SORT_FIELD_RESULT_EXHIBITION_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.vod_info.extended_info,
                                                                                            GSA_PARAM_TYPE_EXHIBITION_TIME,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST:
                        {
                            sample_int[l_index] = GSA_CONTENT_SORT_INDEX_DEFAULT;
                            break;
                        }
                        default:
                        {
                            sort_field_validity[l_index] = GSA_FALSE;
                            break;
                        }
                    }
                    break;
                }
                case GSA_RESULT_ELEM_TYPE_PDL_ASSET:
                {
                    switch(l_sort_field)
                    {
                        case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.pdl_info.result_name);

                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.pdl_info.sort_name);

                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME:
                        {
                            sample_int[l_index] = 0;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RELEVANCY:
                        {
                            sample_int[l_index] = l_data[l_index]->relevancy_score;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.pdl_info.added_time;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SOURCE_ORDER:
                        {
                            for (source_index = 0U;
                                    source_index < p_sort_info->source_ordering_info.num_sources;
                                                source_index++)
                            {
                               if (GSA_SEARCH_SOURCE_PDL == p_sort_info->source_ordering_info.source[source_index] )
                               {
                                    sample_int[l_index] = source_index;
                                    break;
                               }
                            }
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.pdl_info.date;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_LCHANNEL_NUMBER:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.pdl_info.extended_info,
                                                                                            GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_POPULARITY_RATING:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.pdl_info.extended_info,
                                                                                            GSA_PARAM_TYPE_POPULARITY_RATING,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_EXHIBITION_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.pdl_info.extended_info,
                                                                                            GSA_PARAM_TYPE_EXHIBITION_TIME,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST:
                        {
                            sample_int[l_index] = GSA_CONTENT_SORT_INDEX_DEFAULT;
                            break;
                        }
                        default:
                        {
                            sort_field_validity[l_index] = GSA_FALSE;
                            break;
                        }
                    }
                    break;
                }
                case GSA_RESULT_ELEM_TYPE_CATCHUP_TV_ASSET:
                {
                    switch(l_sort_field)
                    {
                        case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.catchup_info.result_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.catchup_info.sort_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME:
                        {
                            sample_int[l_index] = 0;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RELEVANCY:
                        {
                            sample_int[l_index] = l_data[l_index]->relevancy_score;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.catchup_info.added_time;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SOURCE_ORDER:
                        {
                            for (source_index = 0U;
                                    source_index < p_sort_info->source_ordering_info.num_sources;
                                                source_index++)
                            {
                               if (GSA_SEARCH_SOURCE_CATCHUP_TV == p_sort_info->source_ordering_info.source[source_index])
                               {
                                    sample_int[l_index] = source_index;
                                    break;
                               }
                            }
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.catchup_info.date;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_LCHANNEL_NUMBER:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.catchup_info.extended_info,
                                                                                            GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_POPULARITY_RATING:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.catchup_info.extended_info,
                                                                                            GSA_PARAM_TYPE_POPULARITY_RATING,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_EXHIBITION_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.catchup_info.extended_info,
                                                                                            GSA_PARAM_TYPE_EXHIBITION_TIME,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST:
                        {
                            sample_int[l_index] = GSA_CONTENT_SORT_INDEX_DEFAULT;
                            break;
                        }
                        default:
                        {
                            sort_field_validity[l_index] = GSA_FALSE;
                            break;
                        }
                    }
                    break;
                }
                case GSA_RESULT_ELEM_TYPE_RESTART_TV_ASSET:
                {
                    switch(l_sort_field)
                    {
                        case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.restart_info.result_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.restart_info.sort_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME:
                        {
                            sample_int[l_index] = 0;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RELEVANCY:
                        {
                            sample_int[l_index] = l_data[l_index]->relevancy_score;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.restart_info.added_time;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SOURCE_ORDER:
                        {
                            for (source_index = 0U;
                                    source_index < p_sort_info->source_ordering_info.num_sources;
                                                source_index++)
                            {
                               if (GSA_SEARCH_SOURCE_RESTART_TV == p_sort_info->source_ordering_info.source[source_index])
                               {
                                    sample_int[l_index] = source_index;
                                    break;
                               }
                            }
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.restart_info.date;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_LCHANNEL_NUMBER:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.restart_info.extended_info,
                                                                                            GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_POPULARITY_RATING:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.restart_info.extended_info,
                                                                                            GSA_PARAM_TYPE_POPULARITY_RATING,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_EXHIBITION_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.restart_info.extended_info,
                                                                                            GSA_PARAM_TYPE_EXHIBITION_TIME,
                                                                                            l_data[l_index]->type);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST:
                        {
                            sample_int[l_index] = GSA_CONTENT_SORT_INDEX_DEFAULT;
                            break;
                        }
                        default:
                        {
                            sort_field_validity[l_index] = GSA_FALSE;
                            break;
                        }
                    }
                    break;
                }
                case GSA_RESULT_ELEM_TYPE_DLNA_ASSET:
                {
                    switch(l_data[l_index]->elem.dlna_info.asset_type)
                    {
                        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO:
                        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_EXT:
                        case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_TRACK:
                        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BROADCAST:
                        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BOOK:
                        {
                            if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BOOK)
                            {
                                pAudio_asset = &l_data[l_index]->elem.dlna_info.dlna.aud_book.audio_asset_prop.audio_asset_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BROADCAST)
                            {
                                pAudio_asset = &l_data[l_index]->elem.dlna_info.dlna.aud_broadcast.audio_asset_prop.audio_asset_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_TRACK)
                            {
                                pAudio_asset = &l_data[l_index]->elem.dlna_info.dlna.aud_music_track.audio_asset_prop.audio_asset_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_EXT)
                            {
                                pAudio_asset = &l_data[l_index]->elem.dlna_info.dlna.audio_asset_ext.audio_asset_prop;
                            }
                            else
                            {
                                pAudio_asset = &l_data[l_index]->elem.dlna_info.dlna.audio_asset;
                            }
                            switch(l_sort_field)
                            {
                                case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                {
                                    result_string[l_index] = &(pAudio_asset->title);
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                                {
                                    result_string[l_index] = &(pAudio_asset->sort_name);
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_RESULT_ALBUM_NAME:
                                {
                                    if(pAudio_asset->nb_albums)
                                    {
                                        result_string[l_index] = &(pAudio_asset->pAlbums[0]);
                                    }
                                    else
                                    {
                                        sort_field_validity[l_index] = GSA_FALSE;
                                    }
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_RESULT_ARTIST_NAME:
                                {
                                    if(pAudio_asset->nb_artists)
                                    {
                                        result_string[l_index] = &(pAudio_asset->pArtists[0]);
                                    }
                                    else
                                    {
                                        sort_field_validity[l_index] = GSA_FALSE;
                                    }
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_RESULT_SONG_TITLE:
                                {
                                    result_string[l_index] = &(pAudio_asset->title);
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                                {
                                    sample_int[l_index] = pAudio_asset->date;
                                    break;
                                }
                                default:
                                {
                                    sort_field_validity[l_index] = GSA_FALSE;
                                    break;
                                }
                            }
                            break;
                        }
                        case GSA_RESULT_DLNA_ASSET_TYPE_IMAGE:
                        case GSA_RESULT_DLNA_ASSET_TYPE_IMAGE_EXT:
                        case GSA_RESULT_DLNA_ASSET_TYPE_PHOTO:
                        {
                            if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_PHOTO)
                            {
                                pImage_asset = &l_data[l_index]->elem.dlna_info.dlna.photo.image_asset_prop.image_asset_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_IMAGE_EXT)
                            {
                                pImage_asset = &l_data[l_index]->elem.dlna_info.dlna.image_asset_ext.image_asset_prop;
                            }
                            else
                            {
                                pImage_asset = &l_data[l_index]->elem.dlna_info.dlna.image_asset;
                            }
                            switch(l_sort_field)
                            {
                                case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                {
                                    result_string[l_index] = &(pImage_asset->result_name);
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                                {
                                    result_string[l_index] = &(pImage_asset->sort_name);
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                                {
                                    sample_int[l_index] = (int)pImage_asset->date;
                                    break;
                                }
                                default:
                                {
                                    sort_field_validity[l_index] = GSA_FALSE;
                                    break;
                                }
                            }
                            break;
                        }
                        case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO:
                        case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_EXT:
                        case GSA_RESULT_DLNA_ASSET_TYPE_MOVIE:
                        case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_BROADCAST:
                        case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_VIDEO_CLIP:
                        {
                            if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_VIDEO_CLIP)
                            {
                                pVideo_asset = &l_data[l_index]->elem.dlna_info.dlna.vid_music_video_clip.video_asset_prop.video_asset_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_BROADCAST)
                            {
                                pVideo_asset = &l_data[l_index]->elem.dlna_info.dlna.vid_video_broadcast.video_asset_prop.video_asset_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MOVIE)
                            {
                                pVideo_asset = &l_data[l_index]->elem.dlna_info.dlna.vid_movie.video_asset_prop.video_asset_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_EXT)
                            {
                                pVideo_asset = &l_data[l_index]->elem.dlna_info.dlna.video_asset_ext.video_asset_prop;
                            }
                            else
                            {
                                pVideo_asset = &l_data[l_index]->elem.dlna_info.dlna.video_asset;
                            }
                            switch(l_sort_field)
                            {
                                case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                {
                                    result_string[l_index] = &(pVideo_asset->result_name);
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                                {
                                    result_string[l_index] = &(pVideo_asset->sort_name);
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                                {
                                    sample_int[l_index] = pVideo_asset->date;
                                    break;
                                }
                                default:
                                {
                                    sort_field_validity[l_index] = GSA_FALSE;
                                    break;
                                }
                            }
                            break;
                        }
                        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ALBUM:
                        {
                            switch(l_sort_field)
                            {
                                case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                {
                                    result_string[l_index] = &(l_data[l_index]->elem.dlna_info.dlna.audio_album_asset.album_name);
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_RESULT_ALBUM_NAME:
                                {
                                    result_string[l_index] = &(l_data[l_index]->elem.dlna_info.dlna.audio_album_asset.album_name);
                                    break;
                                }
                                default:
                                {
                                    sort_field_validity[l_index] = GSA_FALSE;
                                    break;
                                }
                            }
                            break;
                        }
                        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ARTIST:
                        {
                            switch(l_sort_field)
                            {
                                case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                {
                                    result_string[l_index] = &(l_data[l_index]->elem.dlna_info.dlna.audio_artist_asset.artist_name);
                                    break;
                                }
                                case GSA_LISTMGR_SORT_FIELD_RESULT_ARTIST_NAME:
                                {
                                    result_string[l_index] = &(l_data[l_index]->elem.dlna_info.dlna.audio_artist_asset.artist_name);
                                    break;
                                }
                                default:
                                {
                                    sort_field_validity[l_index] = GSA_FALSE;
                                    break;
                                }
                            }

                            break;
                        }
                        case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_GENRE:
                        {
                            switch(l_sort_field)
                            {
                                case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                {
                                    result_string[l_index] = &(l_data[l_index]->elem.dlna_info.dlna.audio_genre_asset.genre);
                                    break;
                                }
                                default:
                                {
                                    sort_field_validity[l_index] = GSA_FALSE;
                                    break;
                                }
                            }
                            break;
                        }

                        case GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_ITEM:
                        {
                            switch(l_sort_field)
                            {
                                case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                {
                                    result_string[l_index] = &(l_data[l_index]->elem.dlna_info.dlna.itm_playlist_item.result_name);
                                    break;
                                }
                                default:
                                {
                                    sort_field_validity[l_index] = GSA_FALSE;
                                    break;
                                }
                            }
                            break;
                        }
                        case GSA_RESULT_DLNA_ASSET_TYPE_TEXT_ITEM:
                        {
                            switch(l_sort_field)
                            {
                                case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                {
                                    result_string[l_index] = &(l_data[l_index]->elem.dlna_info.dlna.itm_text_item.result_name);
                                    break;
                                }
                                default:
                                {
                                    sort_field_validity[l_index] = GSA_FALSE;
                                    break;
                                }
                            }
                            break;
                        }

                        case GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_CONTAINER:
                        {
                            switch(l_sort_field)
                            {
                                case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                {
                                    result_string[l_index] = &(l_data[l_index]->elem.dlna_info.dlna.cont_playlist_container.container_prop.result_name);
                                    break;
                                }
                                default:
                                {
                                    sort_field_validity[l_index] = GSA_FALSE;
                                    break;
                                }
                            }
                            break;
                        }

                        case GSA_RESULT_DLNA_ASSET_TYPE_ALBUM:
                        case GSA_RESULT_DLNA_ASSET_TYPE_PHOTO_ALBUM:
                        case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ALBUM:
                        {
                            if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_ALBUM)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.cont_album.container_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_PHOTO_ALBUM)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.alb_photo_album.album_prop.container_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ALBUM)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.alb_music_album.album_prop.container_prop;
                            }
                            else
                            {
                                GSA_DBG_INFO(("asset type: %d",l_data[l_index]->elem.dlna_info.asset_type));
                            }

                            if(pContainer != NULL)
                            {
                                switch(l_sort_field)
                                {
                                    case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                    case GSA_LISTMGR_SORT_FIELD_RESULT_ALBUM_NAME:
                                    {
                                        result_string[l_index] = &(pContainer->result_name);
                                        break;
                                    }
                                    default:
                                    {
                                        sort_field_validity[l_index] = GSA_FALSE;
                                        break;
                                    }
                                }
                            }
                            else
                            {
                                sort_field_validity[l_index] = GSA_FALSE;
                            }
                            break;
                        }
                        case GSA_RESULT_DLNA_ASSET_TYPE_PERSON:
                        case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ARTIST:
                        {
                            if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_PERSON)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.person.container_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ARTIST)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.person_music_artist.container_prop;
                            }
                            else
                            {
                                GSA_DBG_INFO(("Asset type: %d",l_data[l_index]->elem.dlna_info.asset_type));
                            }

                            if(pContainer != NULL)
                            {
                                switch(l_sort_field)
                                {
                                    case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                    case GSA_LISTMGR_SORT_FIELD_RESULT_ARTIST_NAME:
                                    {
                                        result_string[l_index] = &(pContainer->result_name);
                                        break;
                                    }
                                    default:
                                    {
                                        sort_field_validity[l_index] = GSA_FALSE;
                                        break;
                                    }
                                }
                            }
                            else
                            {
                                sort_field_validity[l_index] = GSA_FALSE;
                            }
                            break;
                        }
                        case GSA_RESULT_DLNA_ASSET_TYPE_GENRE:
                        case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_GENRE:
                        case GSA_RESULT_DLNA_ASSET_TYPE_MOVIE_GENRE:
                        case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_SYSTEM:
                        case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_VOLUME:
                        case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_FOLDER:
                        {
                            if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_SYSTEM)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.cont_storage_system.container_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_VOLUME)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.cont_storage_vol.container_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_FOLDER)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.cont_storage_folder.container_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_GENRE)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.cont_genre.container_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_GENRE)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.cont_music_genre.genre_prop.container_prop;
                            }
                            else if(l_data[l_index]->elem.dlna_info.asset_type == GSA_RESULT_DLNA_ASSET_TYPE_MOVIE_GENRE)
                            {
                                pContainer = &l_data[l_index]->elem.dlna_info.dlna.cont_movie_genre.genre_prop.container_prop;
                            }
                            else
                            {
                                GSA_DBG_INFO(("Asset type: %d",l_data[l_index]->elem.dlna_info.asset_type));
                            }

                            if(pContainer != NULL)
                            {
                                switch(l_sort_field)
                                {
                                    case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                                    {
                                        result_string[l_index] = &(pContainer->result_name);
                                        break;
                                    }
                                    default:
                                    {
                                        sort_field_validity[l_index] = GSA_FALSE;
                                        break;
                                    }
                                }
                            }
                            else
                            {
                                sort_field_validity[l_index] = GSA_FALSE;
                            }
                            break;
                        }

                        default:
                        {
                            sort_field_validity[l_index] = GSA_FALSE;
                            break;
                        }
                    }
                    break;
                }

                case GSA_RESULT_ELEM_TYPE_VOD_LIBRARY_ASSET:
                {
                    switch(l_sort_field)
                    {
                        case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.vod_library_info.result_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.vod_library_info.sort_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_library_info.added_time;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_VIEW_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_library_info.last_played_time;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_EXPIRATION_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_library_info.expire_time;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.vod_library_info.date;
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST:
                        {
                            sample_int[l_index] = GSA_CONTENT_SORT_INDEX_DEFAULT;
                            break;
                        }
                        default:
                        {
                            sort_field_validity[l_index] = GSA_FALSE;
                            break;
                        }
                    }
                    break;
                }

                case GSA_RESULT_ELEM_TYPE_GROUP_CONTENT:
                {
                    switch(l_sort_field)
                    {
                        case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.group_info.result_name);
                            break;
                        }
                        case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                        {
                            result_string[l_index] = &(l_data[l_index]->elem.group_info.sort_name);
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME:
                        {
                            /*CQ01494205*/
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.group_info.extended_info,
                                                                                            GSA_PARAM_TYPE_SCHEDULED_START_TIME,
                                                                                            l_data[l_index]->type);
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RESULT_EXPIRATION_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.group_info.extended_info,
                                                                                            GSA_PARAM_TYPE_EXPIRATION_TIME,
                                                                                            l_data[l_index]->type);
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RELEVANCY:
                        {
                            sample_int[l_index] = l_data[l_index]->relevancy_score;
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_GENRE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.group_info.genre;
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_SPECIAL_CHRONOLOGICAL:
                        {
                            sample_int[l_index] = 0;
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_STAR_RATING:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.group_info.star_rating;
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_YEAR_OF_RELEASE:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.group_info.year_of_release;
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_VIDEO_FORMAT:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetVideoFormatSortValue(l_data[l_index]->elem.group_info.attrib_flags);
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_SOURCE_ORDER:
                        {
                            for (source_index = 0U;
                                    source_index < p_sort_info->source_ordering_info.num_sources;
                                                source_index++)
                            {
                               if (GSA_SEARCH_SOURCE_GROUP == p_sort_info->source_ordering_info.source[source_index])
                               {
                                   sample_int[l_index] = source_index;
                                   break;
                               }
                            }
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RESULT_LCHANNEL_NUMBER:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.group_info.extended_info,
                                                                                            GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
                                                                                            l_data[l_index]->type);
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RESULT_POPULARITY_RATING:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.group_info.extended_info,
                                                                                            GSA_PARAM_TYPE_POPULARITY_RATING,
                                                                                            l_data[l_index]->type);
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RESULT_EXHIBITION_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.group_info.extended_info,
                                                                                            GSA_PARAM_TYPE_EXHIBITION_TIME,
                                                                                            l_data[l_index]->type);
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RESULT_DOWNLOAD_END_TIME:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.group_info.extended_info,
                                                                                    GSA_PARAM_TYPE_PDL_DOWNLOAD_END_TIME, l_data[l_index]->type);
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RESULT_RECORDED_DURATION:
                        {
                            sample_int[l_index] = GSA_INT_LISTMGR_GetExtParamBagIntProperty(l_data[l_index]->elem.group_info.extended_info,
                                                                                            GSA_PARAM_TYPE_RECORDED_DURATION,
                                                                                            l_data[l_index]->type);
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST:
                        {
                            if((GSA_IS_ATTRIB_SET((l_data[l_index]->elem.group_info.attrib_flags), GSA_RESULT_ATTRIB_SERIES )) &&
                               (GSA_IS_ATTRIB_SET((l_data[l_index]->elem.group_info.attrib_flags), GSA_RESULT_ATTRIB_GROUP_ASSET )))
                            {
                                sample_int[l_index] = GSA_CONTENT_SORT_INDEX_GROUP_SERIES;
                            }
                            else
                            {
                                sample_int[l_index] = GSA_CONTENT_SORT_INDEX_DEFAULT;
                            }
                            break;
                        }

                        case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_TIME:
                        {
                            sample_int[l_index] = l_data[l_index]->elem.group_info.added_time;
                            break;
                        }

                        default:
                        {
                            sort_field_validity[l_index] = GSA_FALSE;
                            break;
                        }
                    }
                    break;
                }

                default:
                {
                    error_flag = -1;        /* Mark error and break away */
                    GSA_DBG_ERROR(("Invalid Source type" ));
                    break;
                }
            }
        }
        /* Now compare the required fields */
        if ((sort_field_validity[0] == GSA_TRUE) &&
            (sort_field_validity[1] == GSA_TRUE))
        {
            if( 0 == error_flag )
            {/* Error has not occured */
                switch(l_sort_field)
                {
                    case GSA_LISTMGR_SORT_FIELD_RESULT_NAME:
                    case GSA_LISTMGR_SORT_FIELD_SORT_NAME:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_SONG_TITLE:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_ALBUM_NAME:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_ARTIST_NAME:
                    {
                        return_val = GSA_INT_ResultStringCompare( result_string[0],
                                                                  result_string[1],
                                                                  search_lang);
                        if( return_val > 0 )
                        {
                            return_val = +1;
                        }
                        else if( return_val < 0 )
                        {
                            return_val = -1;
                        }
                        else
                        {
                            return_val = 0;
                        }
                        break;
                    }
                    case GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME:
                    case GSA_LISTMGR_SORT_FIELD_RELEVANCY:
                    case GSA_LISTMGR_SORT_FIELD_SOURCE_ORDER:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_TIME:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_VIEW_TIME:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_EXPIRATION_TIME:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE:
                    case GSA_LISTMGR_SORT_FIELD_GENRE:
                    case GSA_LISTMGR_SORT_FIELD_SPECIAL_CHRONOLOGICAL:
                    case GSA_LISTMGR_SORT_FIELD_STAR_RATING:
                    case GSA_LISTMGR_SORT_FIELD_YEAR_OF_RELEASE:
                    case GSA_LISTMGR_SORT_FIELD_VIDEO_FORMAT:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_SEASON_NUMBER:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_EPISODE_NUMBER:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_LCHANNEL_NUMBER:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_POPULARITY_RATING:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_EXHIBITION_TIME:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_DOWNLOAD_END_TIME:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_RECORDED_DURATION:
                    case GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST:
                    {
                        /* Its integer compare for sure :) */
                        if(sample_int[0] > sample_int[1])
                        {
                            return_val = +1;
                        }
                        else if(sample_int[0] < sample_int[1])
                        {
                            return_val = -1;
                        }
                        else
                        {
                            return_val = 0;
                        }
                        break;
                    }
                    default:
                    {
                        break;
                    }
                }
            }
        }
        else
        {
            if ((sort_field_validity[0] == GSA_FALSE) &&
            (sort_field_validity[1] == GSA_FALSE))
            {
                return_val =  0/*Both are false so check prio*/;
            }
            else if (sort_field_validity[0] == GSA_FALSE)
            {
                return_val = 1;/*Depending on previous usage........1 there is swap*/
            }
            else
            {
                return_val =-1;/*No swap req*/
            }
        }

    }
    GSA_DBG_EXIT(return_val);
    return return_val;
}



/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static int GSA_INT_LISTMGR_DataCmpCB( DATA_HANDLE pDataHandle_1,
                                      DATA_HANDLE pPrivateDataHandle_1,
                                      DATA_HANDLE pDataHandle_2,
                                      DATA_HANDLE pPrivateDataHandle_2,
                                      uint32_t sort_field,
                                      uint32_t compareFnCntx,
                                      GSA_SEARCH_LANGUAGE search_lang)
{
    uint32_t l_index;
    SYSTEMUTIL_DLIST_ListNode_t *data_node1 = NULL, *data_node2 = NULL;
    GSA_RESULT_ELEM *data1 = NULL;
    GSA_RESULT_ELEM *data2 = NULL;
    GSA_INT_LISTMGR_PRIVATE_DATA *privatedata1 = pPrivateDataHandle_1;
    GSA_INT_LISTMGR_PRIVATE_DATA *privatedata2 = pPrivateDataHandle_2;
    GSA_LISTMGR_SORT_CRITERIA_LIST *sort_criteria = NULL;
    GSA_LISTMGR_GEN_LIST_ORDER list_order_type; /*= compareFnCntx;*/
    int return_val = 0;
    GSA_LISTMGR_SORT_INFO *p_sort_info = NULL;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_DataCmpCB"));

    sort_criteria = GSA_INT_LISTMGR_GetListmgrSortCriteriaInstance(compareFnCntx);

    p_sort_info = GSA_INT_LISTMGR_GetListmgrSortInfoInstance(compareFnCntx);

    data_node1 = pDataHandle_1;
    data_node2 = pDataHandle_2;
    data1 = SYSTEMUTIL_DLIST_NodeGet(*data_node1);
    data2 = SYSTEMUTIL_DLIST_NodeGet(*data_node2);

    list_order_type = p_sort_info->list_order_type;

    GSA_DBG_INFO(("Total number of sort criteria requested are %d",
                                            sort_criteria->num_criteria));

    /*If the both the nodes are from same plug-in we dont need to sort it
        based up on the defined sort type.. Order the results in the
        same order how plug-in ordered it*/
    if (privatedata1->data.retrieve_private_data.sublist_index !=
        privatedata2->data.retrieve_private_data.sublist_index)
    {
        for(l_index = 0U; l_index < sort_criteria->num_criteria; l_index++)
        {
            GSA_DBG_INFO(("Going to sort based upon  field_type = %d  l_index =%d ",
                                        sort_criteria->sort_criteria[l_index].field,
                                                                           l_index));
            GSA_DBG_INFO(("The result type of data 1= %d",data1->type));
            GSA_DBG_INFO(("The result type of data 2 =%d",data2->type));

            return_val = GSA_INT_LISTMGR_ResultElemComp( data1,
                                                         data2,
                                                         (int)sort_criteria->sort_criteria[l_index].field,
                                                         p_sort_info,
                                                         search_lang);
            if(return_val != 0)
            {/* No need to continue, we found the required information */

            if (GSA_LISTMGR_SORT_ORDER_UNSORTED != sort_criteria->sort_criteria[l_index].order)
            {
                if( GSA_LISTMGR_SORT_ORDER_DESC ==
                    sort_criteria->sort_criteria[l_index].order )
                {/* The order required is descending, so toggle the return_val */
                   return_val = return_val*(-1);
                }
            }
            break;
            }
        }
        if( 0 == return_val )
        {/* Data elements are found to be equal on the given sort fields */

            /* Now compare with the Source_priority -- This should be Sublist_id based*/
            return_val = GSA_INT_LISTMGR_GetResultTypeSortPriority(data1->type) -
                         GSA_INT_LISTMGR_GetResultTypeSortPriority(data2->type);
            if(return_val > 0)
            {
                return_val = +1;
            }
            else if(return_val < 0)
            {
                return_val = -1;
            }
            else
            {/* MISRA */
                return_val = 0;
            }

        }
    }
    else
    {
        /* Results frm same plug-in. So, we need use sublist index to sort the
           results. */
        return_val = 0;
    }

    /* Now if the return_val == 0, then the data is found to be equal and from
       same source or same plugin. Use the index to break the tie */
    if( 0 == return_val)
    {
        GSA_DBG_INFO(("Going to take index for sorting as all others are same"));
        return_val = privatedata1->data.retrieve_private_data.result_index -
                     privatedata2->data.retrieve_private_data.result_index;

        if(return_val > 0)
        {
            GSA_DBG_INFO(("First one is greater"));
            return_val = +1;
        }
        else if(return_val < 0)
        {
            GSA_DBG_INFO(("second one is greater"));
            return_val = -1;
        }
        else
        {
            GSA_DBG_INFO(("Index also equll"));
            /* MISRA - This should never happen!!! */
            return_val = 0;
        }
    }

    if(GSA_LISTMGR_GEN_LIST_ORDER_REVERSE == list_order_type)
    {/* When order is reverse, you got to toggle the result */
        return_val = return_val*(-1);
    }
    else
    {
        GSA_DBG_INFO(("List order type: %d",list_order_type));
    }

    GSA_DBG_EXIT(return_val);
    return return_val;
}

/*-----------------------------------------------------------------------------*/


static int GSA_INT_LISTMGR_DataCmpCBAutoComplete(const DATA_HANDLE pDataHandle_1,

                                      DATA_HANDLE pPrivateDataHandle_1,
                                      const DATA_HANDLE pDataHandle_2,
                                      DATA_HANDLE pPrivateDataHandle_2,
                                      uint32_t sort_field,
                                      uint32_t compareFnCntx,
                                      GSA_SEARCH_LANGUAGE search_lang)

{
    SYSTEMUTIL_DLIST_ListNode_t *data_node1 = NULL, *data_node2 = NULL;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT *data1 = NULL;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT *data2 = NULL;
    int return_val = 0;
    uint32_t          total_nb_results = 0U;

    data_node1 = pDataHandle_1;
    data_node2 = pDataHandle_2;
    pPrivateDataHandle_1 = pPrivateDataHandle_1;
    pPrivateDataHandle_2 = pPrivateDataHandle_2;

    data1 = SYSTEMUTIL_DLIST_NodeGet(*data_node1);
    data2 = SYSTEMUTIL_DLIST_NodeGet(*data_node2);

     return_val = GSA_INT_ResultStringCompare(&data1->result_name,
                                                              &data2->result_name,
                                                              search_lang);
    if( return_val > 0 )
    {
        return_val = +1;
    }
    else if( return_val < 0 )
    {
        return_val = -1;
    }
    else
    {
        /* If the result elements are equal,calculate the total number of results */
        total_nb_results = data1->nb_results + data2->nb_results;
        /* Now need to update in both the nb_results field,as one of the duplicate data is going to be deleted */
        data1->nb_results = total_nb_results;
        data2->nb_results = total_nb_results;
        return_val = 0;
    }
    return return_val;
}
/*------------------------------------------------------------------------------*/
/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static int GSA_INT_LISTMGR_DataCmpCbRetreiveParamValue(const DATA_HANDLE pDataHandle_1,

                                      DATA_HANDLE pPrivateDataHandle_1,
                                      const DATA_HANDLE pDataHandle_2,
                                      DATA_HANDLE pPrivateDataHandle_2,
                                      uint32_t sort_field,
                                      uint32_t compareFnCntx,
                                      GSA_SEARCH_LANGUAGE search_lang)

{
    SYSTEMUTIL_DLIST_ListNode_t *data_node1 = NULL, *data_node2 = NULL;
    GSA_RESULT_PARAM_VALUE *data1 = NULL;
    GSA_RESULT_PARAM_VALUE *data2 = NULL;
    int return_val = 0;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_DataCmpCbRetreiveParamValue"));

    data_node1 = pDataHandle_1;
    data_node2 = pDataHandle_2;
    pPrivateDataHandle_1 = pPrivateDataHandle_1;
    pPrivateDataHandle_2 = pPrivateDataHandle_2;

    data1 = SYSTEMUTIL_DLIST_NodeGet(*data_node1);
    data2 = SYSTEMUTIL_DLIST_NodeGet(*data_node2);

    if( (data1->param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
        (data1->param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
    {
        return_val = GSA_INT_ResultStringCompare(&data1->data.string_data,
                                                                  &data2->data.string_data,
                                                                  search_lang);

    }
    else if( (data1->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
             (data1->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
    {
        return_val = (data1->data.int_value -
                         data2->data.int_value);
    }
    else if( (data1->param > GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_LOW) &&
             (data1->param < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH) )
    {
        return_val = (data1->data.sign_int_value - data2->data.sign_int_value);
    }
    else if( (data1->param > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
             (data1->param < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) )
    {
         /*Agregate datas are sorting based up on the key provided by plugin*/
         if((data1->sort_key != (uint32_t)INT_MAX) && (data1->sort_key!= (uint32_t)INT_MAX))
         {
            return_val = (data1->sort_key -
                         data2->sort_key);
         }
         else
         {
            return_val = +1;
         }
    }
    else
    {
         GSA_DBG_INFO(("data1->param : %d",data1->param));
    }
    if( return_val > 0 )
    {
        return_val = +1;
    }
    else if( return_val < 0 )
    {
        return_val = -1;
    }
    else
    {
        return_val = 0;
    }

    GSA_DBG_EXIT(return_val);
    return return_val;
}


/*------------------------------------------------------------------------------*/
/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static int GSA_INT_LISTMGR_DataCopyCB_func (DATA_HANDLE dest_node,
                                            DATA_HANDLE source_node,
                                            LIST_DATA_TYPE data_type,
                                            int data_type_token )
{
    SYSTEMUTIL_DLIST_ListNode_t *l_source = (SYSTEMUTIL_DLIST_ListNode_t *)source_node;
    SYSTEMUTIL_DLIST_ListNode_t *l_dest   = (SYSTEMUTIL_DLIST_ListNode_t *)dest_node;
    int return_val = -1;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_DataCopyCB_func"));
    if( (NULL != l_source) &&
        (NULL != l_dest) )
    {
        /* The data doesn't have any references, hence I can copy it directly, in
           future if it so happens that we have dynamic fields in the result, then copy appropriately */
        if(LIST_DATATYPE_DATA == data_type)
        {
            (void)GSA_PORT_memcpy(l_dest, l_source, sizeof(SYSTEMUTIL_DLIST_ListNode_t));
        }
        else if(LIST_DATATYPE_USER_PRIVATE_DATA == data_type)
        {
            (void)GSA_PORT_memcpy(dest_node, source_node, sizeof(GSA_INT_LISTMGR_PRIVATE_DATA));
        }
        else
        {
            GSA_DBG_ERROR(("Unknown data type!!!"));
        }

        if(data_type == LIST_DATATYPE_DATA)
        {
           /* DBG("Akshay: GSA_INT_LISTMGR_DataCopyCB_func. Result Name: %s, Dest Node: %ld. Result_type: %d \n", l_source->elem.vod_basic_info.result_name,dest_node,l_source->type);   */
        }
        return_val = 0;
    }
    GSA_DBG_EXIT(return_val);
    return return_val;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void data_delete_notifyCB_func( int data_index,
                                       DATA_HANDLE data_deleted,
                                       DATA_HANDLE userPrivateData,
                                       LIST_DELETION_SOURCE list_deletion_source,
                                       void *notify_user_cntx )
{
    GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *l_retrieve_info = (GSA_INT_LISTMGR_GEN_LIST_USER_CNTX *)notify_user_cntx;
    SYSTEMUTIL_DLIST_ListNode_t *l_user_data = (SYSTEMUTIL_DLIST_ListNode_t *)data_deleted;
    GSA_INT_LISTMGR_PRIVATE_DATA *l_user_private_data = (GSA_INT_LISTMGR_PRIVATE_DATA *)userPrivateData;
    int sublist_index;

    GSA_DBG_ENTER(("data_delete_notifyCB_func"));
    if((NULL != l_retrieve_info) &&
       (NULL != l_user_private_data))
    {
        switch(l_user_private_data->type)
        {
            case GSA_INT_LISTMGR_PRIVATE_DATA_TYPE_RETRIEVE:
            {
                sublist_index = l_user_private_data->data.retrieve_private_data.sublist_index;  /*should I also check private_data type?*/
                (l_retrieve_info->sublist_num_rejects[sublist_index])++;
                break;
            }
            default:
            {
                GSA_DBG_ERROR(("Unknown type!!! Type = %d", l_user_private_data->type));
                break;
            }
        }
    }


    /* Destroy data */
    if(LIST_DELETION_SOURCE_OVER_FLOW == list_deletion_source)
    {
        GSA_INT_DestroyResultElement( SYSTEMUTIL_DLIST_NodeGet(*l_user_data),
                                      GSA_RESULT_TYPE_SEARCH_RESULT_ELEM );
        /* Destroy node */
        (void)SYSTEMUTIL_DLIST_NodeDestroy(*l_user_data);
    }
    GSA_DBG_EXIT(0);
    return;
}

/*---------------------------------------------------------------------------------*/
static void data_delete_notifyCB_funcAutoComplete( int data_index,
                                        DATA_HANDLE data_deleted,
                                        DATA_HANDLE userPrivateData,
                                        LIST_DELETION_SOURCE list_deletion_source,
                                        const void *notify_user_cntx )
{
    SYSTEMUTIL_DLIST_ListNode_t *l_user_data = (SYSTEMUTIL_DLIST_ListNode_t *)data_deleted;

    GSA_DBG_ENTER(("data_delete_notifyCB_func"));
    userPrivateData = userPrivateData;

#if 0
    if((NULL != l_retrieve_info) &&
       (NULL != l_user_private_data))
    {
        switch(l_user_private_data->type)
        {
            case GSA_INT_LISTMGR_PRIVATE_DATA_TYPE_RETRIEVE:
            {
                sublist_index = l_user_private_data->data.retrieve_private_data.sublist_index;  /*should I also check private_data type?*/
                (l_retrieve_info->sublist_num_rejects[sublist_index])++;
                break;
            }
            default:
            {
                GSA_DBG_ERROR(("Unknown type!!! Type = %d", l_user_private_data->type));
                break;
            }
        }
    }
#endif

    /* Destroy data */
    if(LIST_DELETION_SOURCE_OVER_FLOW == list_deletion_source)
    {
        GSA_INT_DestroyResultElement( SYSTEMUTIL_DLIST_NodeGet(*l_user_data),
                                      GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
        /* Destroy node */
        (void)SYSTEMUTIL_DLIST_NodeDestroy(*l_user_data);
    }
    GSA_DBG_EXIT(0);
    return;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

static void data_delete_notifyCB_funcRetrieveParamValue( int data_index,
                                        DATA_HANDLE data_deleted,
                                        DATA_HANDLE userPrivateData,
                                        LIST_DELETION_SOURCE list_deletion_source,
                                        const void *notify_user_cntx )
{
    SYSTEMUTIL_DLIST_ListNode_t *l_user_data = (SYSTEMUTIL_DLIST_ListNode_t *)data_deleted;

    GSA_DBG_ENTER(("data_delete_notifyCB_func"));
    userPrivateData = userPrivateData;


    /* Destroy data */
    if(LIST_DELETION_SOURCE_OVER_FLOW == list_deletion_source)
    {
        GSA_INT_DestroyResultElement( SYSTEMUTIL_DLIST_NodeGet(*l_user_data),
                                      GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM);
        /* Destroy node */
        (void)SYSTEMUTIL_DLIST_NodeDestroy(*l_user_data);
    }
    GSA_DBG_EXIT(0);
    return;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static unsigned int get_data_size_CB (LIST_DATA_TYPE data_type)
{
    unsigned int return_val = 0U;

    GSA_DBG_ENTER(("get_data_size_CB"));

    switch(data_type)
    {
        case LIST_DATATYPE_DATA:
        {
            return_val = sizeof(SYSTEMUTIL_DLIST_ListNode_t*);
            break;
        }
        case LIST_DATATYPE_USER_PRIVATE_DATA:
        {
            return_val = sizeof(GSA_INT_LISTMGR_PRIVATE_DATA);
            break;
        }
        default:
        {
            GSA_DBG_INFO(("%d List data type unknown",data_type));
            break;
        }
    }
    GSA_DBG_EXIT(return_val);
    return return_val;
}


/****************************************************************************
*
*  Function Name : GSA_INT_ListMgr_CreateList
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_ListMgr_CreateList( GEN_LIST_HANDLE *list_handle,
                                                    uint32_t max_capacity,
                                                    const GSA_LISTMGR_SORT_CRITERIA_LIST *sort_criteria,
                                                    uint32_t compare_cntx,
                                                    GSA_SEARCH_LANGUAGE search_lang)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    LIST_STATUS      list_status;
    GEN_LIST_DATA_HANDLERS reg_data_handler;
    GEN_LIST_NOTIFY_CBS    notify_cbs;
    GEN_LIST_CONFIG_INFO   config_info;

    GSA_DBG_ENTER(("GSA_INT_ListMgr_CreateList"));

    if( NULL != list_handle )
    {
        reg_data_handler.get_data_size      = get_data_size_CB;
        reg_data_handler.compare_func       = GSA_INT_LISTMGR_DataCmpCB;
        reg_data_handler.client_data_copier = GSA_INT_LISTMGR_DataCopyCB_func;
        reg_data_handler.clientMalloc       = GSA_PORT_malloc;
        reg_data_handler.clientFree         = GSA_PORT_free;

        notify_cbs.client_DeleteNotifyCB    = data_delete_notifyCB_func;


        config_info.default_list_property   = LIST_PROPERTY_AUTO_SORTED;

        GSA_DBG_INFO(("search language going to configure list_mgr =%d",search_lang));

        config_info.sort_field              = compare_cntx;
        config_info.compare_cntx            = compare_cntx;
        config_info.max_capacity            = max_capacity;
        config_info.sort_order              = LIST_SORT_ORDER_ASC;
        config_info.search_lang             = search_lang;
        config_info.remove_duplicate        = FALSE;
        list_status = LIST_API_CreateList( &reg_data_handler,
                                           &notify_cbs,
                                           &config_info,
                                           list_handle );
        status = GSA_INT_LISTMGR_ListStatusConvert( list_status );
    }
    GSA_DBG_EXIT(status);
    return status;
}
/*-------------------------------------------------------------------------------------------*/
static GSA_BASIC_STATUS GSA_INT_ListMgr_CreateListAutoComplete(GEN_LIST_HANDLE *list_handle,
                                                               const GSA_LISTMGR_AUTOCOMPLETE_CONFIG *ac_config_info)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    LIST_STATUS      list_status;
    GEN_LIST_DATA_HANDLERS reg_data_handler;
    GEN_LIST_NOTIFY_CBS    notify_cbs;
    GEN_LIST_CONFIG_INFO   config_info;

    if( NULL != list_handle )
    {

        reg_data_handler.get_data_size      = get_data_size_CB;
        reg_data_handler.compare_func       = GSA_INT_LISTMGR_DataCmpCBAutoComplete;
        reg_data_handler.client_data_copier = GSA_INT_LISTMGR_DataCopyCB_func;
        reg_data_handler.clientMalloc       = GSA_PORT_malloc;
        reg_data_handler.clientFree         = GSA_PORT_free;

        notify_cbs.client_DeleteNotifyCB    = (data_delete_notify)data_delete_notifyCB_funcAutoComplete;

        if(GSA_AUTOCOMPLETE_TYPE_LABELED_SUGGESTION == ac_config_info->autocomplete_type)
        {
            /* CQ#ULive02394704: Default sort for Labelled multi word suggestion from server is
            by relevancy sort. No sorting is needed locally. */
            config_info.default_list_property   = LIST_PROPERTY_AUTO_UNSORTED;
        }
        else
        {
            config_info.default_list_property   = LIST_PROPERTY_AUTO_SORTED;
        }		

        config_info.sort_field              = 1U;/*dummy data*/
        config_info.compare_cntx            = 1U;
        if(0U == ac_config_info->max_results)
        {
            config_info.max_capacity        = GSA_DEFAULT_MAX_AUTOCOMPLETE_RESULTS_PER_SESSION;
        }
        else
        {
            config_info.max_capacity        = ac_config_info->max_results;
        }
        config_info.sort_order              = LIST_SORT_ORDER_ASC;
        config_info.search_lang             = ac_config_info->search_lang;
        /* This is to indicate in case of Autocomplete(COMPLETE mode),GSA should filter out duplicate results */
        config_info.remove_duplicate        = TRUE;
        list_status = LIST_API_CreateList( &reg_data_handler,
                                           &notify_cbs,
                                           &config_info,
                                           list_handle );
        status = GSA_INT_LISTMGR_ListStatusConvert( list_status );
    }

    return status;

}

/*-----------------------------------------------------------------------------------------------*/
/****************************************************************************
*
*  Function Name : GSA_INT_ListMgr_CreateList
*
******************************************************************************/
GSA_BASIC_STATUS GSA_INT_ListMgr_CreateListRetrieveParam(
                                                GEN_LIST_HANDLE  *list_handle,
                                                         uint32_t max_capacity,
                                                         GSA_SORT_ORDER sort_order)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    LIST_STATUS      list_status;
    GEN_LIST_DATA_HANDLERS reg_data_handler;
    GEN_LIST_NOTIFY_CBS    notify_cbs;
    GEN_LIST_CONFIG_INFO   config_info;
    GSA_SEARCH_LANGUAGE    search_lang = GSA_SEARCH_ISO639_ENGLISH;
    LIST_SORT_ORDER        list_sort_order = LIST_SORT_ORDER_DEFAULT;


    if(NULL != list_handle)
    {

        if(GSA_SORT_ORDER_ASCENDING == sort_order )
        {
            list_sort_order = LIST_SORT_ORDER_ASC;
        }
        else if(GSA_SORT_ORDER_DESCENDING == sort_order )
        {
            list_sort_order = LIST_SORT_ORDER_DESC;
        }
        else
        {
            status = GSA_STATUS_INVALID_PARAM;
        }
        reg_data_handler.get_data_size      = get_data_size_CB;
        reg_data_handler.compare_func       = GSA_INT_LISTMGR_DataCmpCbRetreiveParamValue;
        reg_data_handler.client_data_copier = GSA_INT_LISTMGR_DataCopyCB_func;
        reg_data_handler.clientMalloc       = GSA_PORT_malloc;
        reg_data_handler.clientFree         = GSA_PORT_free;

        notify_cbs.client_DeleteNotifyCB    = (data_delete_notify)data_delete_notifyCB_funcRetrieveParamValue;

        config_info.default_list_property   = LIST_PROPERTY_AUTO_SORTED;

        config_info.sort_field              = 1U;/*dummy data*/
        config_info.compare_cntx            = 1U;
        config_info.max_capacity            = max_capacity;
        config_info.sort_order              = list_sort_order;
        config_info.search_lang             = search_lang;
        config_info.remove_duplicate        = FALSE;
        list_status = LIST_API_CreateList( &reg_data_handler,
                                           &notify_cbs,
                                           &config_info,
                                           list_handle );
        status = GSA_INT_LISTMGR_ListStatusConvert( list_status );
    }

    return status;

}

/*-----------------------------------------------------------------------------*/
GSA_BASIC_STATUS GSA_INT_ListMgr_CheckForDuplicateInParamValues(
                                      GEN_LIST_HANDLE sorting_list,
                                      SYSTEMUTIL_DLIST_ListNode_t node_to_search,
                                      GSA_BOOLEAN *pData_exists)
{

    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    uint32_t                        nb_nodes = 0U;
    uint32_t                        node_index = 0U;
    int                             cmp_result = -1;
    GSA_RESULT_PARAM_VALUE          *pTmp_result  = NULL;

    GSA_DBG_ENTER(("GSA_INT_ListMgr_CheckForDuplicateInParamValues"));

    (void)LIST_API_GetListCount(sorting_list, &nb_nodes );
    GSA_DBG_INFO(("%d nodes are available in the sorting list",nb_nodes));
    for(node_index = 0U; node_index < nb_nodes; node_index++)
    {

        /*Get the nodes ony by one from the sorted list and
        compare it with the node*/
        (void)LIST_API_GetFromIndex (sorting_list,
                                &temp_node,
                                (void*)NULL,
                                (int)node_index );
        GSA_DBG_INFO(("The data in node which got from sorting list"));
        GSA_DBG_INFO(("printing node data before calling compare_nodes"));

        pTmp_result = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)temp_node);
        if( (pTmp_result->param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
            (pTmp_result->param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
        {

             if( GSA_STRING_TYPE_SYSTEM_STRING ==
                            pTmp_result->data.string_data.string_type)
             {
                GSA_DBG_INFO(("system string handle = 0x%x",
                    pTmp_result->data.string_data.string.system_string));
             }
        }
        else if( (pTmp_result->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
                 (pTmp_result->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
        {

            GSA_DBG_INFO(("the integer data in  node = %d",
                                    pTmp_result->data.int_value));
        }
        else if( (pTmp_result->param > GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_LOW) &&
                 (pTmp_result->param < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH) )
        {

            GSA_DBG_INFO(("the signed integer data in  node = %d",
                                    pTmp_result->data.sign_int_value));
        }
        else
        {
            GSA_DBG_INFO(("pTmp_result->param: %d ",pTmp_result->param));
        }
        cmp_result = GSA_INT_ComapreNodes (temp_node, node_to_search);
        if(0U == cmp_result)
        {
            GSA_DBG_INFO(("Found a same result at %d postion of list",node_index));
            break;
        }
    }

    if(0 == cmp_result)
    {
        *pData_exists = GSA_TRUE;
    }
    else
    {
        *pData_exists = GSA_FALSE;
    }

    GSA_DBG_EXIT(GSA_STATUS_OK);
    return GSA_STATUS_OK;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_ResetResultIndexToLast(GSA_LISTMGR_INSTANCE listmgr_instance,
                                                            GSA_PLUGINMGR_INSTANCE pluginmgr_hndl )
{
    GSA_BASIC_STATUS status                        = GSA_STATUS_INVALID_PARAM;
    GSA_LISTMGR_OBJ *l_list_obj                     = NULL;
    uint32_t l_index                                = 0U;
    uint32_t l_sublist_id[GSA_LISTMGR_MAX_SUBLIST]  = {0U};
    GSA_BASIC_STATUS gsa_status                     = GSA_STATUS_OK;
    GSA_SUBLIST_INFO *l_sublist_info                = NULL;
    uint32_t total_result_count                         = 0U;

    GSA_DBG_ENTER(("GSA_LISTMGR_ResetResultIndexToLast"));

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_instance);
    if( NULL != l_list_obj )
    {
       status = GSA_STATUS_NOT_OK;

        /* Reset the indices */
        l_list_obj->state.start_index   = 0U;
        l_list_obj->state.end_index     = 0U;
       (void)GSA_PLUGINMGR_GetNumResultLists( pluginmgr_hndl,
                                        &(l_list_obj->sub_lists.num_sublists));

      GSA_DBG_INFO(("Number of Plugins %d ",l_list_obj->sub_lists.num_sublists));

        (void)GSA_PLUGINMGR_GetResultListsIds( pluginmgr_hndl,
                                        l_sublist_id,
                                        (l_list_obj->sub_lists.num_sublists) );

        /* Initialize the current indices */
        for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
        {
            l_list_obj->sub_lists.sublist_info[l_index].sublist_id           = l_sublist_id[l_index];
            l_list_obj->sub_lists.sublist_info[l_index].sublist_property     = GSA_SUBLIST_PROPERTY_SORTED;
            l_list_obj->sub_lists.sublist_info[l_index].next_index           = 0;
            l_list_obj->sub_lists.sublist_info[l_index].prev_index           = -1;
            l_list_obj->sub_lists.sublist_info[l_index].num_results          = 0U;
            l_list_obj->sub_lists.sublist_info[l_index].total_result_count   = 0U;
            l_list_obj->sub_lists.sublist_info[l_index].state                = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
        }


        /* Reset the sublist info */
        for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
        {
            l_sublist_info = &(l_list_obj->sub_lists.sublist_info[l_index]);
            total_result_count= 0U;

            gsa_status = GSA_PLUGINMGR_GetSublistState( pluginmgr_hndl,
                                           l_sublist_info->sublist_id,
                                           &(l_sublist_info->state));

            GSA_DBG_INFO(("Plugin state %d Plugin Id %d",l_sublist_info->state,l_sublist_info->sublist_id));

            /*Only if all plugins are have state complete state you can proceed further*/
            if( (GSA_PLUGINMGR_SUBLIST_STATE_COMPLETE == l_list_obj->sub_lists.sublist_info[l_index].state ) )
            {
                /* Atleast one plugin is complete setting status okay BUT if even one plugin is partial status will change to fail*/
                status = GSA_STATUS_OK;

                /*total_result_count is count of result from each plugin*/
                gsa_status = GSA_PLUGINMG_GetSublistResultCount( pluginmgr_hndl,
                                                    l_sublist_info->sublist_id,
                                                    &total_result_count );

                l_list_obj->sub_lists.sublist_info[l_index].next_index         = 0;
                l_list_obj->sub_lists.sublist_info[l_index].prev_index         = total_result_count - 1U;
                l_list_obj->sub_lists.sublist_info[l_index].total_result_count = total_result_count;
                /*start_index will be pointing total_result_count from all plugins*/
                l_list_obj->state.start_index   += total_result_count;
                l_list_obj->state.end_index     += total_result_count;
            }
            else if( GSA_PLUGINMGR_SUBLIST_STATE_FAILED == l_list_obj->sub_lists.sublist_info[l_index].state )
            {
                /*Just dont consider the plugin Set the state has failed and consider next plugin
                BUT if all plugin fail this API will return status not okay*/

                GSA_DBG_WARN(("Plugin %d has failed ",l_index));

                l_list_obj->sub_lists.sublist_info[l_index].sublist_id              = l_sublist_id[l_index];
                l_list_obj->sub_lists.sublist_info[l_index].sublist_property    = GSA_SUBLIST_PROPERTY_SORTED;
                l_list_obj->sub_lists.sublist_info[l_index].next_index            = 0;
                l_list_obj->sub_lists.sublist_info[l_index].prev_index            = -1;
                l_list_obj->sub_lists.sublist_info[l_index].num_results           = 0U;
                l_list_obj->sub_lists.sublist_info[l_index].total_result_count   = 0U;
                l_list_obj->sub_lists.sublist_info[l_index].state                      = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;

            }
            else
            {
                /*One plugins has still not completed Please ABORT the fuction but make sure you initailize all indicies*/
                status = GSA_STATUS_NOT_OK;
                GSA_DBG_ERROR(("Plugin %d is not in complete state: Reporting failure",l_index));
                /* Initialize the current indices */
                for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
                {
                    l_list_obj->sub_lists.sublist_info[l_index].sublist_id           = l_sublist_id[l_index];
                    l_list_obj->sub_lists.sublist_info[l_index].sublist_property     = GSA_SUBLIST_PROPERTY_SORTED;
                    l_list_obj->sub_lists.sublist_info[l_index].next_index           = 0;
                    l_list_obj->sub_lists.sublist_info[l_index].prev_index           = -1;
                    l_list_obj->sub_lists.sublist_info[l_index].num_results          = 0U;
                    l_list_obj->sub_lists.sublist_info[l_index].total_result_count   = 0U;
                    l_list_obj->sub_lists.sublist_info[l_index].state                = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
                }
                l_list_obj->state.start_index = 0U;
                l_list_obj->state.end_index   = 0U;
                break;
            }
        }
        /* Reset cache accordingly once cache implementation is in place */
    }
    gsa_status = gsa_status;
    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_SetCarouselMode
*
******************************************************************************/
/*!
*  \brief Get the carousel mode configured by client.
*         Update the same into given pointer
*
*  \param[in]  : GSA_LISTMGR_INSTANCE list_obj    : List manager handle
*  \param[in]  : GSA_CAROUSEL_MODE crousel_mode   : Carousel mode
*  \param[out] : None
*  \return     : #GSA_STATUS_OK
*                other than #GSA_STATUS_OK incase of failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_LISTMGR_INT_SetCarouselMode(
                                      GSA_LISTMGR_INSTANCE listmgr_handle,
                                      GSA_CAROUSEL_MODE crousel_mode)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_LISTMGR_OBJ *l_list_obj = NULL;

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);

    if(NULL != l_list_obj)
    {
        l_list_obj->list_property.property.crousel_mode = crousel_mode;
        status = GSA_STATUS_OK;
    }

    return status;
}

/*---------------------------------------------------------------------------------*/

/****************************************************************************
*
*  Function Name :GSA_INT_LISTMGR_GetSublistTotalCount
*
******************************************************************************/
/*!
*  \brief This function will update the total result count list mgr
*    if the plugin is unknown.
*
*  \param[in] pluginmgr_hndl
*  \param[in] sublist_id
*  \param[out] count
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_LISTMGR_GetSublistTotalCount(GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                                uint32_t sublist_id,
                                                                uint32_t *count)
{
    GSA_BASIC_STATUS gsa_status                     = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_GetSublistTotalCount"));
    gsa_status = GSA_PLUGINMG_GetSublistResultCount( pluginmgr_hndl,
                                            sublist_id,
                                            count );
    if(gsa_status != GSA_STATUS_OK)
    {
        GSA_DBG_ERROR(("GSA_PLUGINMG_GetSublistResultCount failed = %d",gsa_status));
    }

    GSA_DBG_EXIT(gsa_status);
    return gsa_status;
}


/****************************************************************************
*
*  Function Name :GSA_INT_LISTMGR_GetState
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in] pluginmgr_hndl
*  \param[out] state
*  \return
*
******************************************************************************/

static GSA_BASIC_STATUS GSA_INT_LISTMGR_GetState(GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                    GSA_LISTMGR_SUBLIST_STATE *state)
{
    uint32_t                        l_index                        = 0U;
    GSA_BASIC_STATUS                gsa_status                     = GSA_STATUS_OK;
    GSA_PLUGINMGR_SUBLIST_STATE     pluginmgr_state                = GSA_PLUGINMGR_SUBLIST_STATE_INCOMPLETE;

    for( l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++)
    {

        gsa_status = GSA_PLUGINMGR_GetSublistState( pluginmgr_hndl,
                                       l_index,
                                       &(pluginmgr_state));

        if( GSA_PLUGINMGR_SUBLIST_STATE_UNKNOWN == pluginmgr_state )
        {
            *state = GSA_LISTMGR_SUBLIST_STATE_UNKNOWN;
            break;
        }
        else
        {
            *state = GSA_LISTMGR_SUBLIST_STATE_UNDEF;
        }
    }

    return gsa_status;
}
/****************************************************************************
*
*  Function Name : GSA_INT_LISTMGR_GetExtParamBagIntProperty
*
******************************************************************************/
/*!
*  \brief - This function extracts integer property of related param type out
*           of Extended ParamBag.
*
*  \param[in] : ext_pb_handle  - first result element to be compared.
*  \param[in] : int_param_type - second result element to be compared.
*  \param[in] : result_type    - the sort field for comparison.
*
*  \return    : uint32_t - Non Zero value if successful
*                        - Zero value incase of failure
*
******************************************************************************/
static uint32_t GSA_INT_LISTMGR_GetExtParamBagIntProperty(GSA_RESULT_EXT_FIELD_PARAMETER_BAG ext_pb_handle,
                                                          GSA_PARAM_TYPE int_param_type,
                                                          GSA_RESULT_ELEMENT_TYPE result_type)
{
    uint32_t int_prop_value = 0U;
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_NOT_OK;
    GSA_SEARCH_SOURCE pb_source = GSA_SEARCH_SOURCE_INVALID;
    GSA_PARAMETER_BAG_PARAMETER *p_int_param = NULL;

    GSA_DBG_ENTER(("GSA_INT_LISTMGR_GetExtParamBagIntProperty"));

    if((GSA_INVALID_HANDLE != ext_pb_handle) &&
       (GSA_PARAM_TYPE_INTEGER_INVALID_LOW < int_param_type) &&
       (GSA_PARAM_TYPE_INTEGER_INVALID_HIGH > int_param_type))
    {
        gsa_status = GSA_INT_MapResultTypeToPbSource(result_type,
                                                     &pb_source);

        if(GSA_STATUS_OK == gsa_status)
        {
            p_int_param = GSA_PORT_malloc(sizeof(GSA_PARAMETER_BAG_PARAMETER));
            if(NULL != p_int_param)
            {
                GSA_PORT_memset((void *)p_int_param, 0x0, sizeof(GSA_PARAMETER_BAG_PARAMETER));

                p_int_param->type = int_param_type;
                p_int_param->sources = pb_source;
                gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(ext_pb_handle, p_int_param, 1U);

                if((GSA_STATUS_OK == gsa_status) &&
                   (GSA_PARAMETER_VALID == p_int_param->validity))
                {
                    int_prop_value = p_int_param->data.int_value;
                }
                else
                {
                    GSA_DBG_ERROR(("Failed to get Parameter info status = %d",gsa_status));
                }
                GSA_PORT_free((void *)p_int_param);
            }
            else
            {
                GSA_DBG_ERROR(("Failed to get memory allocation"));
            }
        }
        else
        {
            GSA_DBG_ERROR(("Failed to get ext pb source status - %d",gsa_status));
        }
    }
    else
    {
        GSA_DBG_ERROR(("Invalid param pb_hdl 0x%x param_type 0x%x", ext_pb_handle, int_param_type));
    }

    GSA_DBG_EXIT(int_prop_value);
    return(int_prop_value);
}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_SetRetrievalTimeoutState
*
******************************************************************************/
/*!
*  \brief    set retrieval timeout state in list
*
*  \param[in]   listmgr_handle  : listmgr handle
*  \param[in]   pluginmgr_handle: pluginmgr handle
*
*  \return      None
*
******************************************************************************/
void GSA_LISTMGR_SetRetrievalTimeoutState(GSA_LISTMGR_INSTANCE listmgr_handle,
                                          GSA_PLUGINMGR_INSTANCE pluginmgr_handle)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    uint32_t l_index = 0U;
    PLUGIN_SEARCH_RETRIEVAL_STATE retrieval_state = PLUGIN_SEARCH_RETRIEVAL_STATE_INIT;

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);

    for(l_index = 0U; l_index < l_list_obj->sub_lists.num_sublists; l_index++)
    {
        GSA_PLUGINMGR_GetRetrievalState(pluginmgr_handle,l_index, &retrieval_state);

        if(PLUGIN_SEARCH_RETRIEVAL_STATE_PROGRESS == retrieval_state)
        {
            l_list_obj->sub_lists.sublist_info[l_index].state = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
        }
    }
}

/****************************************************************************
*
*  Function Name :GSA_INT_LISTMGR_GetListmgrObjInstance
*
******************************************************************************/
/*!
*  \brief      : This function is used to get the particular listmgr instance for the handle passed.
*
*  \param[in]  : handle
*  \param[out] :
*  \return     : the address of the particular listmgr instance for the handle passed (Success)
*                NULL (Failure)
*
******************************************************************************/

static GSA_LISTMGR_OBJ * GSA_INT_LISTMGR_GetListmgrObjInstance(GSA_LISTMGR_INSTANCE handle)
{
    GSA_LISTMGR_OBJ * listmgr_instance = NULL;
    handle = handle - 1U;

    if(handle < GSA_MAX_LISTMGR_INSTANCE)
    {
        listmgr_instance = &f_listmgr_obj[handle];
    }
    return (listmgr_instance);
}
/****************************************************************************
*
*  Function Name :GSA_INT_LISTMGR_GetListmgrAutocompleteInstance
*
******************************************************************************/
/*!
*  \brief      : This function is used to get the particular autocomplete instance for the handle passed.
*
*  \param[in]  : handle
*  \return     : the address of the particular autocomplete instance for the handle passed (Success)
*                NULL (Failure)
*
******************************************************************************/


static GSA_LISTMGR_AUTOCOMPLETE_INSTANCE * GSA_INT_LISTMGR_GetListmgrAutocompleteInstance(GSA_LISTMGR_INSTANCE handle)
{
    GSA_LISTMGR_AUTOCOMPLETE_INSTANCE * autocomplete_instance = NULL;
    handle = handle - 1U;

    if(handle < GSA_MAX_LISTMGR_AUTOCOMPLETE_INSTANCE)
    {
        autocomplete_instance = &f_listmgr_autocomplete_instance[handle];
    }
    return (autocomplete_instance);
}
/****************************************************************************
*
*  Function Name :GSA_INT_LISTMGR_GetListmgrSortInfoInstance
*
******************************************************************************/
/*!
*  \brief      : This function is used to get the particular sort info for the handle passed.
*
*  \param[in]  : handle
*  \return     : the address of the particular sort info for the handle passed (Success)
*                NULL (Failure)
*
******************************************************************************/


static GSA_LISTMGR_SORT_INFO * GSA_INT_LISTMGR_GetListmgrSortInfoInstance(GSA_LISTMGR_INSTANCE handle)
{
    GSA_LISTMGR_SORT_INFO * sort_info = NULL;
    handle = handle - 1U;

    if(handle < GSA_MAX_LISTMGR_INSTANCE)
    {
        sort_info = &f_listmgr_obj[handle].sort_info;
    }
    return (sort_info);
}
/****************************************************************************
*
*  Function Name :GSA_INT_LISTMGR_GetListmgrSortCriteriaInstance
*
******************************************************************************/
/*!
*  \brief      : This function is used to get the particular sort criteria for the handle passed.
*
*  \param[in]  : handle
*  \return     : the address of the particular sort criteria for the handle passed (Success)
*                NULL (Failure)
*
******************************************************************************/


static GSA_LISTMGR_SORT_CRITERIA_LIST * GSA_INT_LISTMGR_GetListmgrSortCriteriaInstance(GSA_LISTMGR_INSTANCE handle)
{
    GSA_LISTMGR_SORT_CRITERIA_LIST * sort_criteria_list = NULL;
    handle = handle - 1U;

    if(handle < GSA_MAX_LISTMGR_INSTANCE)
    {
        sort_criteria_list = &(f_listmgr_obj[handle].list_property.property.list_sort_criteria);
    }
    return (sort_criteria_list);
}

/****************************************************************************
*
*  Function Name :GSA_LISTMGR_INT_CalculateSkipIndex
*
******************************************************************************/
/*!
*  \brief      : This function is used to calculate the number of results skipped from each plugin.
*
*  \param[in]  : list_handle - Handle of the temporary list having the result elements.
*  \param[in]  : temp_skip_count - The number of elements to be skipped.
*
******************************************************************************/


static void GSA_LISTMGR_INT_CalculateSkipIndex(GEN_LIST_HANDLE list_handle, GSA_LISTMGR_OBJ *l_list_mgr_obj,
                                                            uint32_t temp_skip_count)
{
    GEN_LIST_OBJ *l_list_obj = NULL;
    GSA_INT_LISTMGR_PRIVATE_DATA *privatedata1;
    uint32_t l_index = 0U;
    int32_t l_sublist_index = 0U;

    if(list_handle != GSA_INVALID_HANDLE)
    {
        l_list_obj = LIST_API_GetListObjInstance(list_handle);
        if(l_list_obj != NULL)
        {
            for(l_index = 0; l_index < temp_skip_count; l_index++)
            {
                privatedata1 = (GSA_INT_LISTMGR_PRIVATE_DATA *)l_list_obj->hash_table[l_index].private_data;
                l_sublist_index = privatedata1->data.retrieve_private_data.sublist_index;
                l_list_mgr_obj->sublist_num_skipped[l_sublist_index]++;
            }
        }
    }
    return;
}


/****************************************************************************
*
*  Function Name :GSA_LISTMGR_INT_CalculateListLengthAndSkipValue
*
******************************************************************************/
/*!
*  \brief      : This function will calculate the length of the result list and the actual skip count to be applied
*                  based on the number of result elements available in each plugin for skip. This function is significant
*                  only when the skip count specifed is negative. In case of positive skip count, the list length and
*                  the skip count is constant.
*
*  \param[in]    : list_obj - List manager object.
*  \param[in]    : direction - Direction of retreival.
*  \param[in]    : num_results_reqd - This will be total number of results requested plus skip count.
*  \param[out]  : list_length - The length of the GSA result list.
*  \param[out]  : skip_value - Number of elements to be skipped from this list.
*  \return      GSA_STATUS_OK            : success
*                 GSA_STATUS_NOT_OK : If there is no enough elements in the list to perform skip operation.
*
******************************************************************************/


static GSA_BASIC_STATUS GSA_LISTMGR_INT_CalculateListLengthAndSkipValue( GSA_LISTMGR_OBJ *list_obj,
                                                              GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                              uint32_t num_results_reqd,
                                                              int32_t skip_count,
                                                              uint32_t *list_length,
                                                              uint32_t *skip_value)
{
    GSA_BASIC_STATUS            status = GSA_STATUS_OK;
    int32_t                     prev_index = 0;
    int32_t                     start_index = 0U;
    uint32_t                    l_index = 0U;
    GSA_SUBLIST_INFO            *sublist_info = NULL;
    uint32_t                     l_total_result_avail_skip = 0U;
    uint32_t                    abs_skip_count = 0U;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_CalculateListLengthAndSkipValue"));

    if(skip_count > GSA_ZERO_SKIP_VALUE)
    {
        *list_length = num_results_reqd;
        *skip_value = skip_count;
    }
    else
    {
        abs_skip_count = (skip_count * -1);

        for(l_index = 0U; l_index < list_obj->sub_lists.num_sublists; l_index++)
        {
            sublist_info = &(list_obj->sub_lists.sublist_info[l_index]);

            if(direction == GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT)
            {
                start_index = sublist_info->next_index + skip_count;

                /* Check if we have enough result elements to skip. If the total available element for skip in a particular plugin is
                              less than the skip count speicified, skip only the available. Calculate the skip_index and list length based on this available skip value */
                if((start_index < 0) && (sublist_info->next_index < (int32_t)abs_skip_count))
                {
                    sublist_info->result_available_skip = sublist_info->next_index;
                }
                else
                {
                    sublist_info->result_available_skip = abs_skip_count;
                }
            }
            else
            {
                prev_index = sublist_info->prev_index - skip_count;
                start_index = ((prev_index - (int32_t)num_results_reqd )+ 1);

                /* Check if we have enough result elements to skip. If the total available element for skip in a particular plugin is
                              less than the skip count speicified, skip only the available. Calculate the skip_index and list length based on this available skip value */
                if((start_index < 0) && ((int32_t)abs_skip_count >= (prev_index+1)))
                {
                    sublist_info->result_available_skip = prev_index+1;
                }
                else
                {
                    sublist_info->result_available_skip = abs_skip_count;
                }
            }
            l_total_result_avail_skip += sublist_info->result_available_skip;
        }
        /* This condition is to handle cases were all the results are from a single plugin */
        if(l_total_result_avail_skip == abs_skip_count)
        {
            *list_length = (num_results_reqd - abs_skip_count);
            *skip_value = 0U;
        }
        /* Ideal scenario */
        else if(l_total_result_avail_skip > abs_skip_count)
        {
            *list_length = ((l_total_result_avail_skip - abs_skip_count) + (num_results_reqd - abs_skip_count));
            *skip_value = (l_total_result_avail_skip - abs_skip_count);
        }
        /* If the total number of elements available to perform skip from all plugins is less than the actual skip value,
                 then consider this as a failure case and return NOT OK */
        else
        {
            *list_length = 0U;
            *skip_value = 0U;
            status = GSA_STATUS_NOT_OK;
        }
    }
    GSA_DBG_INFO(("List length = %d, total_result_avail_skip = %d, skip_value = %d",
                                                            *list_length,
                                                            l_total_result_avail_skip,
                                                            *skip_value));
    return status;
}

/****************************************************************************
*
*  Function Name :GSA_LISTMGR_GetNumResultsAndSkipCount
*
******************************************************************************/
/*!
*  \brief      : This function is used to calculate the number of results skipped from each plugin.
*
*  \param[in]  : listmgr_handle - Handle from which we need to get the list instance.
*  \param[out]  : skip_count - Skip count value set for this retreival.
*  \param[out]  : num_req_elems - Actual number of elements requested by the application.
*
******************************************************************************/

void GSA_LISTMGR_GetNumResultsAndSkipCount(GSA_LISTMGR_INSTANCE listmgr_instance,
                                                              int32_t *skip_count,
                                                              uint32_t *num_req_elems)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_instance);

    if (NULL != l_list_obj)
    {
        *skip_count = l_list_obj->skip_count;
        *num_req_elems = l_list_obj->num_elems;
    }

}

/****************************************************************************
*
*  Function Name :GSA_LISTMGR_CalculateListLengthAndSkipValue
*
******************************************************************************/
/*!
*  \brief      : This function will calculate the length of the result list and the actual skip count to be applied
*                  based on the number of result elements available in each plugin for skip. This function is significant
*                  only when the skip count specifed is negative. In case of positive skip count, the list length and
*                  the skip count is constant.
*
*  \param[in]    : listmgr_instance - List manager handle.
*  \param[in]    : num_results_reqd - This will be total number of results requested plus skip count.
*  \param[in]    : skip_count - Number of values to be skipped.
*  \param[out]  : list_length - The length of the GSA result list.
*  \param[out]  : skip_value - Number of elements to be skipped from this list.
*  \return      GSA_STATUS_OK         : Success
*                  GSA_STATUS_NOT_OK : If there is no enough elements in the list to perform skip operation.
*
******************************************************************************/

GSA_BASIC_STATUS GSA_LISTMGR_CalculateListLengthAndSkipValue( GSA_LISTMGR_INSTANCE listmgr_instance,
                                                              uint32_t num_results_reqd,
                                                              int32_t skip_count,
                                                              uint32_t *list_length,
                                                              uint32_t *skip_value)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_instance);

    if (NULL != l_list_obj)
    {
        status = GSA_LISTMGR_INT_CalculateListLengthAndSkipValue(l_list_obj,
                                                    l_list_obj->retrieval_direction,
                                                    num_results_reqd,
                                                    skip_count,
                                                    list_length,
                                                    skip_value);
    }
    return(status);
}

/****************************************************************************
*
*  Function Name :GSA_LISTMGR_CalculateSkipIndex
*
******************************************************************************/
/*!
*  \brief      : This function is used to calculate the number of results skipped from each plugin.
*
*  \param[in]  : listmgr_instance - Handle of the temporary list having the result elements.
*  \param[in]  : l_skip_index - The number of elements to be skipped.
*
******************************************************************************/

void GSA_LISTMGR_CalculateSkipIndex(GSA_LISTMGR_INSTANCE listmgr_instance, uint32_t l_skip_index)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_instance);

    if ((NULL != l_list_obj) && (GSA_INVALID_HANDLE != l_list_obj->aggregation_list_handle))
    {
        GSA_LISTMGR_INT_CalculateSkipIndex(l_list_obj->aggregation_list_handle, l_list_obj, l_skip_index);
    }
}

/*******************************************************************************
*
*    Function Name : GSA_LISTMGR_DestroySkippedData
*    Description      : This function will delete all the result nodes which were skipped from the aggregated result. Failing
*                           to do so will create memory leaks.
*    Parameters      : listmgr_instance - GSA temporary list handle with the required result elements.
                             skip_index - Number of elements skipped from this temp list.
*    Changes          :
*    Returns           : void
******************************************************************************/

void GSA_LISTMGR_DestroySkippedData ( GSA_LISTMGR_INSTANCE listmgr_instance, uint32_t skip_index )
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;
    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_instance);

    if ((NULL != l_list_obj) && (GSA_INVALID_HANDLE != l_list_obj->aggregation_list_handle))
    {
        LIST_INT_DestroySkippedData(l_list_obj->aggregation_list_handle, skip_index);
    }

}

/****************************************************************************
*
*  Function Name : GSA_LISTMGR_IsMultiplePluginWithSkip
*
******************************************************************************/
/*!
*  \brief    Check whether all plugins has the requested retrieval state.
*
*  \param[in]   pluginmgr_handle: pluginmgr handle
*  \param[in]   plugin_state    : plugin retrieval state
*
*  \return      true  : All plugins have the requested retrieval state
*               false : Atleast one of the plugins does not have the requested retrieval state
*
******************************************************************************/
bool GSA_LISTMGR_IsMultiplePluginWithSkip( GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                                       GSA_LISTMGR_INSTANCE listmgr_handle)
{
    bool return_flag = false;
    uint32_t num_sublists = 0U;
    GSA_LISTMGR_OBJ *l_list_obj = NULL;

    (void)GSA_PLUGINMGR_GetNumResultLists(plugin_mgr_instance,&num_sublists);
    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);
    
    if((NULL != l_list_obj) && (0 != l_list_obj->skip_count) && (GSA_SINGLE_PLUGIN_VALUE < num_sublists))
    {
        return_flag = true;
    }

    return return_flag;
}

/****************************************************************************
*
*  Function Name :GSA_LISTMGR_INT_CalculateForwardDirectionSkip
*
******************************************************************************/
/*!
*  \brief      : This function will calculate the new skip count after reversing the retreival direction.
*                  The new skip count can be +ve or -ve, so we need to calculate the absolute value
*                  for this skip count also.
*  \param[in]    : list_obj - List manager object.
*  \param[in/out]    : abs_skip_count - Positive value of the actual skip count supplied. Will have the
*........................................................absolute value of new skip count on return.
*  \param[in]    : num_results - The actual number of results requested.
*  \param[out]  : new_skip_value - The new skip value after reversing the retrieval direction.
*  \return          : absolute_skip_count - Positive value of the new skip count.
*
******************************************************************************/

static void GSA_LISTMGR_INT_CalculateForwardDirectionSkip( const GSA_LISTMGR_OBJ *list_obj,
                                                                       int32_t *abs_skip_count,
                                                                       int32_t num_results,
                                                                       int32_t *new_skip_value)
{
    int32_t expected_start_index = 0;
    int32_t expected_end_index = 0;

    GSA_DBG_ENTER(("GSA_LISTMGR_INT_CalculateForwardDirectionSkip"));

    /* expected_start_index & expected_end_index will be the start and end index of a particular retrieval in the total
           result list */
    expected_end_index = (list_obj->state.start_index + *abs_skip_count);
    expected_start_index = (expected_end_index - num_results);

    /* New skip_count value after changing the retreival direction */
    *new_skip_value = (expected_start_index - list_obj->state.end_index);
    
    GSA_DBG_INFO(("expected_end_index = %d, expected_start_index = %d, skip_count = %d", expected_end_index, 
                   expected_start_index, *new_skip_value));
    
    /* this new skip count can be both negative and positive based on the expected_start_index. */
    if(*new_skip_value < GSA_ZERO_SKIP_VALUE)
    {
        *abs_skip_count = (*new_skip_value * -1);
    }
    else
    {
        *abs_skip_count = *new_skip_value;
    }

    GSA_DBG_EXIT(0);
    return;
}

/****************************************************************************
*
*  Function Name :GSA_LISTMGR_CalculateForwardDirectionSkip
*
******************************************************************************/
/*!
*  \brief      : This function will calculate the new skip count after reversing the retreival direction.
*                  The new skip count can be +ve or -ve, so we need to calculate the absolute value
*                  for this skip count also.
*  \param[in]    : GSA_PLUGINMGR_INSTANCE - List manager handle.
*  \param[in/out]    : abs_skip_count - Positive value of the actual skip count supplied. Will have the
*........................................................absolute value of new skip count on return.
*  \param[in]    : num_results - The actual number of results requested.
*  \param[out]  : new_skip_value - The new skip value after reversing the retrieval direction.
*  \return          : absolute_skip_count - Positive value of the new skip count.
*
******************************************************************************/

void GSA_LISTMGR_CalculateForwardDirectionSkip( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                                  int32_t *abs_skip_count,
                                                                  int32_t num_results,
                                                                  int32_t *new_skip_value)
{
    GSA_LISTMGR_OBJ *l_list_obj = NULL;

    l_list_obj = GSA_INT_LISTMGR_GetListmgrObjInstance(listmgr_handle);
    if( NULL != l_list_obj && (l_list_obj->retrieval_direction == GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV) && 
       (l_list_obj->skip_count < GSA_ZERO_SKIP_VALUE))
      {
        (void)GSA_LISTMGR_INT_CalculateForwardDirectionSkip(l_list_obj, abs_skip_count, num_results, new_skip_value);
      }
}

