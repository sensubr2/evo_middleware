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
*  Task/Module Name    : Criteria Manager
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


/* General includes */
#include <string.h>

/* CMCF includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"

/* GSA includes */
#include "gsa_types.h"
#include "gsa_api.h"
#include "gsa_mem_port.h"
#include "gsa_os_port.h"
#include "gsa_int.h"
#include "gsa_parammgr.h"
#include "gsa_util.h"
#include "gsa.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

#define AND         &
#define OR          |
#define XOR         ^
#define BIT_INVERSE ~


#define GSA_PARAMMGR_MAX_PARAM_BAGS                     ( GSA_MAX_SEARCH_SESSIONS + GSA_MAX_AUTOCOMPLETE_SESSIONS + GSA_MAX_QUERY_SESSIONS)

#define GSA_PARAMMGR_MAX_UNIQUE_HANDLES             (GSA_PARAMMGR_MAX_PARAM_BAGS * 2) /* Increase this if you need to */
/* Parameters are grouped into blocks of this size to avoid too many mallocs of small sizes */
#define GSA_PARAMMGR_PARAM_BLOCK_SIZE               (10U)

/*
Bit pattern of Parambag :
                          31   30......28    27................................0
                     unused   pb_type                 pb_handle
*/
#define GSA_PARAMMGR_SET_PBTYPE_IN_PARAMBAG(pb_handle, pb_type)      ( ( ( (pb_type)<<28U) & 0x70000000U) | (pb_handle) )
#define GSA_PARAMMGR_GET_PBTYPE_FROM_PARAMBAG(param_bag)                     (GSA_PARAMBAG_TYPE)( ( (param_bag) & 0x70000000U) >> 28U)

#define GSA_PARAMMGR_GET_UNIQUE_HANDLE(unique_handle)  ( (unique_handle) & 0x0FFFFFFFU)

extern DIAG_LOG_uiSegmentId_t g_gsaDiagSegId;
typedef enum _gsa_int_parammgr_copy_param_option
{
    GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM,
    GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM
}GSA_INT_PARAMMGR_COPY_PARAM_OPTION;


/* Parameters are grouped into blocks of this size to avoid too
  many mallocs of small sizes */
typedef struct _gsa_parammgr_parameter_block
{
    GSA_PARAMETER_BAG_PARAMETER param[GSA_PARAMMGR_PARAM_BLOCK_SIZE];
    int count;
    struct _gsa_parammgr_parameter_block *next;
}GSA_PARAMMGR_PARAMETER_BLOCK;

/* Internal structure into which Parammgr stores all the set params */
typedef struct _gsa_internal_parameter_bag
{
    GSA_INT_AVAILABILITY             state;
    GSA_PARAMMGR_PARAMETER_BLOCK     *search_param;
    GSA_PARAMETER_BAG_PARAMETER      search_setting;
    GSA_PARAMETER_BAG_PARAMETER      autocomplete_setting;
    GSA_PARAMETER_BAG_PARAMETER      source_target_list;
    /* Reference count will tell how many are referring to this ParamBag, and will destroy
       this bag only when it reached 0 */
    uint32_t                         reference_count;
}GSA_INTERNAL_PARAMETER_BAG;



/* Structure used for Unique ID handling */
typedef struct _gsa_parammgr_unique_handle
{
    GSA_INT_AVAILABILITY state;
    uint32_t             unique_handle;     /* Unique handle associated - To help verify */
    void                 *real_handle;      /* Real handle - This will be returned after decoding */
}GSA_PARAMMGR_UNIQUE_HANDLE;


/* Parammgr Semaphore */
static SYSTEMUTIL_THR_Mutex_t f_gsa_parammgr_sem;

static uint32_t  f_gsa_num_request_parambag = 0u;

/* Mapping unique handle given to client with the real handle */
static SYSTEMUTIL_DLIST_List_t parammgr_handle_dlist=SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

/*******************************************************************************
*
* Function Prototypes
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_PARAMMGR_SemLock(void);
static GSA_BASIC_STATUS GSA_PARAMMGR_SemUnlock(void);


static GSA_BASIC_STATUS GSA_PARAMMGR_INT_CreateUniqueHandle ( void      *real_handle,
                                                              uint32_t *unique_handle );
static void* GSA_PARAMMGR_INT_DecodeUniqueHandle ( uint32_t unique_handle );

static GSA_BASIC_STATUS GSA_PARAMMGR_INT_DestroyUniqueHandle ( uint32_t unique_handle );
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyParam( GSA_PARAMETER_BAG_PARAMETER *dest_param,
                                                    GSA_PARAMETER_BAG_PARAMETER *src_param,
                                                    GSA_INT_PARAMMGR_COPY_PARAM_OPTION option );
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyAutoCompleteSettings( GSA_AUTOCOMPLETE_CONFIGURATIONS *dest,
                                                                   const GSA_AUTOCOMPLETE_CONFIGURATIONS *src,
                                                                   GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopySearchSettings( GSA_SEARCH_CONFIGURATIONS *dest,
                                                             const GSA_SEARCH_CONFIGURATIONS *src,
                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyLocator (GSA_LOCATOR *dest,
                                                             const GSA_LOCATOR *src,
                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CompareLocators (const GSA_LOCATOR *pLocator1,const GSA_LOCATOR*pLocator2,
                                                                 int *pCompare_result);
static GSA_BASIC_STATUS GSA_PARAMMGR_DeleteLocator(GSA_LOCATOR *locator);

static GSA_BOOLEAN GSA_INT_PARAMMGR_IsParamTypeLocator(GSA_PARAM_TYPE param_type);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DLIST_Create(void);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DLIST_Destroy(void);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyContentIdentifiers( GSA_CONTENT_IDENTIFIER_LIST *dest,
                                                                const GSA_CONTENT_IDENTIFIER_LIST *src,
                                                                GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteContentIdentifiers( GSA_CONTENT_IDENTIFIER_LIST *content_identifier_list );

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyClassificationKeyList (GSA_CLASSIFICATION_KEY_LIST *dest,
                                                                             const GSA_CLASSIFICATION_KEY_LIST *src,
                                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteClassificationKeyList( GSA_CLASSIFICATION_KEY_LIST *classification_keys );

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyServiceIDList (GSA_SERVICE_ID_LOCATOR_LIST *dest,
                                                                      const GSA_SERVICE_ID_LOCATOR_LIST *src,
                                                                      GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteServiceIDList(GSA_SERVICE_ID_LOCATOR_LIST *service_id_list );

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopySourceAndTargetList (
                                 GSA_SEARCH_SOURCE_TARGET_LIST *dest,
                                 const GSA_SEARCH_SOURCE_TARGET_LIST *src,
                                 GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteSourceTargetList(
                                 GSA_SEARCH_SOURCE_TARGET_LIST *source_target_list);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyAssetMediaURLSettings(GSA_ASSET_MEDIA_URL_INFO_LIST *dest,
                                                                                        const GSA_ASSET_MEDIA_URL_INFO_LIST *src,
                                                                                        GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteAssetMediaInfoList( GSA_ASSET_MEDIA_URL_INFO_LIST *asset_media_info );
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopySearchStringInfo (GSA_SEARCH_STRING_INFO *dest,
                                                                                const GSA_SEARCH_STRING_INFO *src,
                                                                                GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyContentClassificationList (GSA_CONTENT_CLASSIFICATION_TYPE_LIST *dest,
                                                                             const GSA_CONTENT_CLASSIFICATION_TYPE_LIST *src,
                                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyDvrBookingInfo (GSA_DVR_BOOKING_INFO_LIST *dest,
                                                                const GSA_DVR_BOOKING_INFO_LIST *src,
                                                                GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyARRParameterList (GSA_ARR_PARAMETER_LIST *dest,
                                                                             const GSA_ARR_PARAMETER_LIST *src,
                                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteARRParameterList( GSA_ARR_PARAMETER_LIST *arr_filter_list );

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyStringParameterList (GSA_STRING_LIST *dest,
                                                                  const GSA_STRING_LIST *src,
                                                                  GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteStringList( GSA_STRING_LIST *string_list );

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyDeviceAddressInfo (GSA_DEVICE_ADDR *dest,
                                                                  GSA_DEVICE_ADDR *src,
                                                                  GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteDeviceAddressInfo (GSA_DEVICE_ADDR *device_add);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyEPGInfo (GSA_CONTENT_EPG_INFO *dest,
                                                                const GSA_CONTENT_EPG_INFO *src);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyServiceFilterInfo (GSA_SERVICE_FILTER_INFO *dest,
                                                                    const GSA_SERVICE_FILTER_INFO *src);

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyExtendedDescriptor (GSA_EXTENDED_DESCRIPTION_LIST *dest,
                                                                 const GSA_EXTENDED_DESCRIPTION_LIST *src,
                                                                 GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteExtendedDescriptor(GSA_EXTENDED_DESCRIPTION_LIST *ext_desc_list);


/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_Init
*
******************************************************************************/
/*!
*  \brief       This function is called to destroy sync semaphore
*
*  \param[in]   None
*
*  \return      GSA_STATUS_OK on success
*               GSA_STATUS_NOT_OK on failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_Init(void)
{

    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    status = GSA_PARAMMGR_CreateSyncSem();

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_Term
*
******************************************************************************/
/*!
*  \brief          This function is called to destroy sync semaphore
*
*  \param[in]   None
*
*  \return          GSA_STATUS_OK on success
*                   GSA_STATUS_NOT_OK on failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_Term(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    status = GSA_PARAMMGR_DestroySyncSem();

    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DLIST_Create
*
******************************************************************************/
/*!
*  \brief           This function is called to create dlist for Parammgr handle
*
*  \param[in]   None
*
*  \return         status
*                     GSA_STATUS_OK: success.
*                     GSA_STATUS_OUT_OF_MEMORY : Unable to create Dlist
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DLIST_Create(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DLIST_Create"));

    if((SYSTEMUTIL_DLIST_Create((SYSTEMUTIL_DLIST_List_t*) &parammgr_handle_dlist,\
                                       GSA_INT_Get_Context(), SYSTEMUTIL_DLIST_COUNT_T_MAX)) !=  SYSTEMUTIL_STATUS_OK)
    {
        status = GSA_STATUS_OUT_OF_MEMORY;
        GSA_DBG_ERROR(("Dlist creation failed. Out of Memory. status: 0x%x",status));
    }

    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PARAMMGR_INT_Print_Dlist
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
#ifdef __DEBUG__

void    GSA_PARAMMGR_INT_Print_Dlist(void)
{
    int    count = 0;
    SYSTEMUTIL_DLIST_ListNode_t    lnode     =   SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_PARAMMGR_UNIQUE_HANDLE    *nodeData =   SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    GSA_DBG_ENTER(("GSA_PARAMMGR_INT_Print_Dlist"));

    SYSTEMUTIL_DLIST_Count( (SYSTEMUTIL_DLIST_List_t) parammgr_handle_dlist,(SYSTEMUTIL_DLIST_Count_t *)&count);

    if(count > 0)
    {
        GSA_DBG_INFO(("Print List:"));
        lnode = SYSTEMUTIL_DLIST_First((SYSTEMUTIL_DLIST_List_t)parammgr_handle_dlist);

        while(lnode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            nodeData = (GSA_PARAMMGR_UNIQUE_HANDLE  *)  SYSTEMUTIL_DLIST_NodeGet( (SYSTEMUTIL_DLIST_ListNode_t ) lnode);

            GSA_DBG_INFO(("nodeData->state: %d, nodeData->real_handle: 0x%x, nodeData->unique_handle = 0x%x",\
                                nodeData->state, nodeData->real_handle, nodeData->unique_handle));

            lnode = SYSTEMUTIL_DLIST_Next((SYSTEMUTIL_DLIST_List_t)parammgr_handle_dlist, lnode);
        }
    }

        GSA_DBG_EXIT(0);
}

#endif

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DLIST_Destroy
*
******************************************************************************/
/*!
*  \brief       Destroy Parammgr handle dlist
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DLIST_Destroy(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_OK;
    int count=0;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DLIST_Destroy"));

    SYSTEMUTIL_DLIST_Count( (SYSTEMUTIL_DLIST_List_t) parammgr_handle_dlist,(SYSTEMUTIL_DLIST_Count_t *)&count);
    GSA_DBG_INFO(("nodecount: %d",count));

    if( count   ==  0)
    {
        sys_status = SYSTEMUTIL_DLIST_Destroy((SYSTEMUTIL_DLIST_List_t)parammgr_handle_dlist );
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GSA_DBG_ERROR(("Dlist destroy failed. sys_status: 0x%x",sys_status));
            status  =   GSA_STATUS_FAILED;
        }
        else
        {
            parammgr_handle_dlist  = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        }
    }
    else
    {
        GSA_DBG_INFO(("Non empty dlist not to be destroyed. nodecount: %d",count));

#ifdef __DEBUG__
        GSA_PARAMMGR_INT_Print_Dlist();
#endif
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagCreate
*
******************************************************************************/
/*!
*  \brief               Function is called to create parambag of parambag type.
*
*  \param[in]       parambag handle,
*                         parambag type (request or response parambag type)
*
*  \return             Any of the following status
*                          GSA_STATUS_OK                            : Success
*                          GSA_STATUS_OUT_OF_RESOURCE   : Number of request parambags are greater than GSA_PARAMMGR_MAX_PARAM_BAGS.
*                          GSA_STATUS_OUT_OF_MEMORY       : Out of memory.
*                          GSA_STATUS_FAILED                      : Dlist creation failed.
*                          GSA_STATUS_NOT_OK                    : Unable to create unique handle.
*                          GSA_STATUS_INVALID_PARAM        : parambag handle is NULL.
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_ParameterBagCreate( __OUT__ GSA_PARAMETER_BAG *param_bag, __IN__  GSA_PARAMBAG_TYPE parambag_type )
{

    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_INTERNAL_PARAMETER_BAG  *p_internal_parambag = NULL;

    GSA_DBG_ENTER(("GSA_PARAMMGR_ParameterBagCreate"));

    GSA_DBG_INFO(("[Input] param_bag_reference = 0x%X, parambag_type: %d",param_bag,parambag_type));

    if( param_bag != NULL )
    {
        *param_bag = GSA_INVALID_HANDLE;

        (void)GSA_PARAMMGR_SemLock();

        if( ( parambag_type == GSA_PARAMBAG_TYPE_REQUEST ) && ( f_gsa_num_request_parambag >= GSA_PARAMMGR_MAX_PARAM_BAGS ) )
        {
                status = GSA_STATUS_OUT_OF_RESOURCE;
                GSA_DBG_ERROR(("Unable to create parambag. Number of request parambag exceeds Max Parambag: 0x%X", status));
        }
        else
        {
            p_internal_parambag = GSA_PORT_malloc(sizeof(GSA_INTERNAL_PARAMETER_BAG));

            if(NULL == p_internal_parambag)
            {
                    status = GSA_STATUS_OUT_OF_MEMORY;
                    GSA_DBG_ERROR(("Unable to create parambag. Memory allocation failed. status: 0x%X", status));
            }
            else
            {
                (void)GSA_PORT_memset( (void*)p_internal_parambag, 0, (uint32_t)sizeof(GSA_INTERNAL_PARAMETER_BAG));
                p_internal_parambag->state            =   GSA_FREE;
                p_internal_parambag->search_param     =   NULL;
                p_internal_parambag->reference_count  =   0;
                status = GSA_STATUS_OK;

                if(parammgr_handle_dlist == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                {
                       if(GSA_STATUS_OK != GSA_INT_PARAMMGR_DLIST_Create())
                       {
                             status = GSA_STATUS_FAILED;
                             GSA_DBG_ERROR(("Dlist Creation failed. status= 0x%X", status));
                       }
                }
                if(GSA_STATUS_OK == status)
                {
                    if(GSA_STATUS_OK != GSA_PARAMMGR_INT_CreateUniqueHandle( (void*)(p_internal_parambag), (uint32_t*)param_bag))
                    {
                        status =   GSA_STATUS_NOT_OK;
                        GSA_DBG_ERROR(("Creation of Unique Handle failed. status= 0x%X", status));
                    }
                    else
                    {
                        p_internal_parambag->state    = GSA_ALLOCATED;
                        p_internal_parambag->reference_count+=1;

                        *param_bag = GSA_PARAMMGR_SET_PBTYPE_IN_PARAMBAG (*param_bag, (uint32_t) parambag_type);

                        if(  parambag_type == GSA_PARAMBAG_TYPE_REQUEST )
                        {
                            f_gsa_num_request_parambag++;
                        }
                        status = GSA_STATUS_OK;
                    }
                }
            }
        }

        if(( GSA_STATUS_OK != status ) && (NULL != p_internal_parambag))
        {
                GSA_PORT_free( p_internal_parambag);
        }

        (void)GSA_PARAMMGR_SemUnlock();

    }
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CreateParamBlock
*
******************************************************************************/
/*!
*  \brief         Utility function to create a ParamBlock and initalizing it
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_PARAMMGR_PARAMETER_BLOCK* GSA_INT_PARAMMGR_CreateParamBlock(void)
{
    GSA_PARAMMGR_PARAMETER_BLOCK *l_param_block = NULL;
    int l_index;

    l_param_block = (GSA_PARAMMGR_PARAMETER_BLOCK *)GSA_PORT_malloc(sizeof(GSA_PARAMMGR_PARAMETER_BLOCK));
    if( NULL != l_param_block )
    {
        l_param_block->count = 0;
        l_param_block->next  = 0;

        for(l_index = 0; l_index < (int)GSA_PARAMMGR_PARAM_BLOCK_SIZE; l_index++)
        {
            l_param_block->param[l_index].type    = GSA_PARAM_TYPE_UNDEF;
            l_param_block->param[l_index].sources = GSA_SEARCH_SOURCE_INVALID;
        }
    }
    return l_param_block;
}


/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_SearchParamNextLocation
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_SearchParamNextLocation( const GSA_INTERNAL_PARAMETER_BAG *param_int_bag,
                                                                  GSA_PARAM_TYPE param_type,
                                                                  GSA_PARAMETER_BAG_PARAMETER *param,
                                                                  int *param_block_num,
                                                                  int *param_index )
{
    uint32_t l_index = 0U;
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    GSA_PARAMMGR_PARAMETER_BLOCK *l_param_block = param_int_bag->search_param;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_SearchParamNextLocation"));

    if(*param_block_num == -1)
    {
        *param_block_num = 0;
    }
    (*param_index)++;

    /* Correct if (*param_index) crosses its limit, GSA_PARAMMGR_PARAM_BLOCK_SIZE */
    *param_block_num = (*param_block_num) + ((*param_index)/((int)GSA_PARAMMGR_PARAM_BLOCK_SIZE));
    (*param_index)   = (*param_index) % (int)GSA_PARAMMGR_PARAM_BLOCK_SIZE;

    if(NULL != l_param_block)
    { /* Try to jump to required block */
        for(l_index = 0U; l_index <(uint32_t) *param_block_num; l_index++)
        { /* First travel to the block required */
            l_param_block = l_param_block->next;
            if( NULL == l_param_block)
            {
                break;
            }
        }
        if(NULL != l_param_block)
        { /* Now start checking for the required type */

            while( NULL != l_param_block)
            {
                for(l_index = (uint32_t)(*param_index); l_index < (uint32_t)l_param_block->count; l_index++)
                {

                    /* If type matches,then first allocate then copy the content at the destination */
                    if(l_param_block->param[l_index].type == param_type)
                    {
                        status = GSA_INT_PARAMMGR_CopyParam( param,
                                                         &(l_param_block->param[l_index]),
                                                         GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM );
                        break;
                    }
                }
                if(l_index >= (uint32_t)l_param_block->count)
                {
                    l_param_block = l_param_block->next;
                    (*param_block_num)++;
                    (*param_index) = 0;
                }
                else
                {
                    (*param_index) = l_index;
                    break; /* Found what I need, break the while() */
                }
            }
        }
        else
        { /* Required block not available. Return error */

        }
    }
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyAutoCompleteSettings
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyAutoCompleteSettings( GSA_AUTOCOMPLETE_CONFIGURATIONS *dest,
                                                                   const GSA_AUTOCOMPLETE_CONFIGURATIONS *src,
                                                                   GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint8_t l_index;
    dest->sort_criteria.num_sort_criterion = (src->sort_criteria.num_sort_criterion < GSA_MAX_SORT_CRITERIA)?
                                            (src->sort_criteria.num_sort_criterion):
                                            GSA_MAX_SORT_CRITERIA;
    for(l_index = 0U; l_index < (uint8_t) dest->sort_criteria.num_sort_criterion; l_index++)
    {
        dest->sort_criteria.criteria[l_index] = src->sort_criteria.criteria[l_index];
    }
    dest->next_char_support = src->next_char_support;
    dest->available_keywords_display = src->available_keywords_display;
    dest->char_encoding = src->char_encoding;
    dest->time_out_limit    = src->time_out_limit;
    dest->max_results   = src->max_results;
    dest->search_lang   = src->search_lang;
    dest->string_type   = src->string_type;
    dest->search_type   = src->search_type;
    dest->lang_handle   = src->lang_handle;

    dest->string_fields = src->string_fields;
    dest->autocomplete_type = src->autocomplete_type;

    return status;
}
/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyLocator
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyLocator (GSA_LOCATOR *dest,
                                                             const GSA_LOCATOR *src,
                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyLocator"));

    dest->type  =   src->type;
    switch(src->type)
    {

        case GSA_LOCATOR_TYPE_PROGRAM_ID:
        case GSA_LOCATOR_TYPE_ASSET_ID:
        {
            dest->locator.int_id = src->locator.int_id;
            break;
        }
        case GSA_LOCATOR_TYPE_SYSTEM_LOCATOR:
        {
            if (option == GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM)
            {
                /*Clone the source locator and store the clone in destination locator */
                sys_status = SYSTEMLOCATOR_Clone(src->locator.locator_handle,
                                                 &dest->locator.locator_handle);

                if (sys_status != SYSTEMLOCATOR_STATUS_OK)
                {
                    GSA_DBG_ERROR(("Function: GSA_INT_PARAMMGR_CopyLocator. SYSTEMLOCATOR_Clone failed with status:%d",
                                    sys_status));
                    status = GSA_STATUS_FAILED;
                }
            }
            else
            {
                /* Directly set the locator handle */
                dest->locator.locator_handle = src->locator.locator_handle;
            }
            break;
        }

        case GSA_LOCATOR_TYPE_DLNA_OBJECT:
        {
            if(src->locator.aggr_id.data_len)
            {
                if (option == GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM)
                {
                    /* Allocate memmory and copy the locator. */
                    dest->locator.aggr_id.pData = GSA_PORT_malloc(src->locator.aggr_id.data_len);
                    if(dest->locator.aggr_id.pData)
                    {
                        GSA_DLNA_OBJECT_LOCATOR* pDestLocator = dest->locator.aggr_id.pData;
                        GSA_DLNA_OBJECT_LOCATOR* pSrcLocator = src->locator.aggr_id.pData;

                        (void)GSA_INT_StringCopy(&(pDestLocator->object_id),
                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR,
                                        (void*)&(pSrcLocator->object_id),
                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);

                        (void)GSA_INT_StringCopy(&(pDestLocator->server_udn),
                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR,
                                        (void*)&(pSrcLocator->server_udn),
                                        GSA_UTIL_STRING_TYPE_API_RESULT_STR);


                        dest->locator.aggr_id.data_len = src->locator.aggr_id.data_len;
                    }
                    else
                    {
                        GSA_DBG_ERROR(("Failed to allocate memmory .."));
                        status = GSA_STATUS_OUT_OF_MEMORY;
                    }
                }
                else
                {
                    /* Since the option is 'Dont allocate memory', the src pointer is
                       directly set as the destination pointer. Care must be taken by the
                       caller not free this pointer after usage. */
                    dest->locator.aggr_id.pData = src->locator.aggr_id.pData;
                    dest->locator.aggr_id.data_len = src->locator.aggr_id.data_len;
                }
            }
            else
            {
                GSA_DBG_ERROR(("agregate data length is zero"));
                status = GSA_STATUS_FAILED;
            }
            break;
        }

        case GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR:
        case GSA_LOCATOR_TYPE_DVB_REF:
        case GSA_LOCATOR_TYPE_SERVICE_REF:
        {
            if(src->locator.aggr_id.data_len)
            {
                if (option == GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM)
                {
                    /* Allocate memmory and copy the locator. */
                    dest->locator.aggr_id.pData = GSA_PORT_malloc(src->locator.aggr_id.data_len);

                    if(dest->locator.aggr_id.pData)
                    {
                        /*Copy the serialized data*/
                        (void)memcpy(dest->locator.aggr_id.pData,
                                     src->locator.aggr_id.pData,
                                     src->locator.aggr_id.data_len);
                        dest->locator.aggr_id.data_len = src->locator.aggr_id.data_len;
                    }
                    else
                    {
                        GSA_DBG_ERROR(("Failed to allocate memmory .."));
                        status = GSA_STATUS_OUT_OF_MEMORY;
                    }
                }
                else
                {
                    /* Since the option is 'Dont allocate memory', the src pointer is
                       directly set as the destination pointer. Care must be taken by the
                       caller not free this pointer after usage. */
                    dest->locator.aggr_id.pData = src->locator.aggr_id.pData;
                    dest->locator.aggr_id.data_len = src->locator.aggr_id.data_len;
                }
            }
            else
            {
                GSA_DBG_ERROR(("agregate data length is zero"));
                status = GSA_STATUS_FAILED;
            }
            break;

        }
        default:
        {
            GSA_DBG_ERROR(("No type matching"));
            status = GSA_STATUS_FAILED;
            break;
        }

    }
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopySourceAndTargetList
*
******************************************************************************/
/*!
*  \brief       This function copies the source and target list to GSA param
*
*  \param[in]   dest - param to be copied to
*               src  - param to be copied
*               option -
*               GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM - allocate memory
*               GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM - dont
*                       allocate memory
*
*  \return      status -
*                   GSA_STATUS_OK- success
*                   GSA_STATUS_INVALID_PARAM - invalid param
*                   GSA_STATUS_OUT_OF_MEMORY - memory insufficient
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopySourceAndTargetList (
                                     GSA_SEARCH_SOURCE_TARGET_LIST *dest,
                                     const GSA_SEARCH_SOURCE_TARGET_LIST *src,
                                     GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopySourceAndTargetList"));

    if((NULL != src) && (NULL != dest) &&
       (0U != src->nb_values) && (NULL != src->search_source_target_list))
    {
        dest->nb_values = 0U;

        if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option)
        {
        /* Memory is not provied for the aggregate, so GSA needs to allocate
                    memory for the destination list and then copy. */
            dest->search_source_target_list =
                GSA_PORT_malloc(src->nb_values * sizeof(GSA_SEARCH_SOURCE_TARGET));

            if(NULL != dest->search_source_target_list)
            {
                memset(dest->search_source_target_list, 0, src->nb_values * sizeof(GSA_SEARCH_SOURCE_TARGET));
                dest->nb_values = src->nb_values;

                for(l_index = 0; l_index < src->nb_values; l_index++)
                {
                    dest->search_source_target_list[l_index].source =
                                    src->search_source_target_list[l_index].source;
                    dest->search_source_target_list[l_index].targets =
                                    src->search_source_target_list[l_index].targets;
                }
            }
            else
            {
                GSA_DBG_ERROR(("Failed to allocate memmory .."));
                status = GSA_STATUS_OUT_OF_MEMORY;
            }
        }
        else
        {
            dest->nb_values = src->nb_values;
            dest->search_source_target_list = src->search_source_target_list;
        }
    }
    else
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopySearchSettings
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopySearchSettings (GSA_SEARCH_CONFIGURATIONS *dest,
                                                             const GSA_SEARCH_CONFIGURATIONS *src,
                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    int l_index;
    GSA_BOOLEAN is_valid_string = GSA_FALSE;
    GSA_STRING_DATA   prev_search_string;


    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopySearchSettings"));

    if( (NULL != src) && (NULL != dest))
    {
        dest->sort_criteria.num_sort_criterion = (src->sort_criteria.num_sort_criterion < GSA_MAX_SORT_CRITERIA)?
                                                (src->sort_criteria.num_sort_criterion):
                                                GSA_MAX_SORT_CRITERIA;

        memset(dest->source_list.source,0U,sizeof(GSA_SEARCH_SOURCE) * GSA_MAX_SEARCH_SOURCES);
        dest->source_list.num_sources = 0U;

        for(l_index = 0; l_index < (int) dest->sort_criteria.num_sort_criterion; l_index++)
        {
            dest->sort_criteria.criteria[l_index] = src->sort_criteria.criteria[l_index];
            if(GSA_RESULT_SORT_FIELD_RESULT_SOURCE == src->sort_criteria.criteria[l_index].field_type)
            {
                dest->source_list.num_sources = (src->source_list.num_sources < GSA_MAX_SEARCH_SOURCES)?
                                                 src->source_list.num_sources:
                                                 GSA_MAX_SEARCH_SOURCES;
            }
        }

        for(l_index = 0; l_index < (int) dest->source_list.num_sources; l_index++)
        {
            dest->source_list.source[l_index] = src->source_list.source[l_index];
        }

        dest->max_results_req                    = src->max_results_req;
        dest->char_encoding                      = src->char_encoding;
        dest->partial_threshold                  = src->partial_threshold;
        dest->search_lang                        = src->search_lang;
        dest->string_type                        = src->string_type;
        dest->time_out_limit                     = src->time_out_limit;
        dest->is_collapse_disabled               = src->is_collapse_disabled;
        dest->lang_handle                        = src->lang_handle;
        dest->search_string_info.string_fields   = src->search_string_info.string_fields;
        dest->search_type                        = src->search_type; /*(CQ01143779)*/
        dest->results_window_size                        = src->results_window_size;

        /* Check the validity of the strings_fields */
        if (0U != src->search_string_info.string_fields)
        {
            if ((src->search_string_info.search_string.string_type == GSA_STRING_TYPE_SYSTEM_STRING) &&
                (src->search_string_info.search_string.string.system_string != SYSTEMSTRING_NULL_HANDLE))
            {
                is_valid_string = GSA_TRUE;
            }
            else if ((src->search_string_info.search_string.string_type == GSA_STRING_TYPE_PLAIN_STRING) &&
                     (src->search_string_info.search_string.string.plain_string.pString != NULL))
            {
                is_valid_string = GSA_TRUE;
            }
            else
            {
                is_valid_string = GSA_FALSE;
                GSA_DBG_INFO(("string info not valid"));
            }
        }

        /* If string_fields is not zero then check the validity of the string being passed */
        if (GSA_TRUE == is_valid_string)
        {
            if ( GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option )
            {
                /* Memory is not provied for the string, so GSA needs to allocate */
                /* memory for the destination string and then copy. */

                /* ULive01502162-[FATF][UPC~AutoComp]SEARCH memory corruption on initiating keyword search*/

                /* Basically it's a workaround here to avoid a crash in the following scenario */
                /* - Client is setting a valid string in the string_info_fields  & doing a search*/
                /* - Client is getting the old configuration through Get API,& then modifying a differnt configuration parameter */
                /* - Client unknowinly passing a string handle owned by GSA through Set API - as string needn't be changed in its request  */
                /* - GSA while setting the new parameter,deletes it's own copy & in turn it deletes the reference which client is also passing */

                /* Hence the workaround is - */
                /* GSA no longer deletes the destination string while setting the search configuration */
                /* GSA makes a copy of the destination string handle */
                /* Clones the incoming handle */
                /* Deletes the copied handle */

                /* If the destination already has a valid string ,keep a copy of that */
                if ((dest->search_string_info.search_string.string_type == GSA_STRING_TYPE_SYSTEM_STRING) &&
                    (dest->search_string_info.search_string.string.system_string != SYSTEMSTRING_NULL_HANDLE))
                {
                    prev_search_string.string_type = dest->search_string_info.search_string.string_type;
                    prev_search_string.string.system_string = dest->search_string_info.search_string.string.system_string;
                    GSA_DBG_INFO(("copied handle 0x%x",prev_search_string.string.system_string));
                }
                else if ((dest->search_string_info.search_string.string_type == GSA_STRING_TYPE_PLAIN_STRING) &&
                     (dest->search_string_info.search_string.string.plain_string.pString != NULL))
                {
                    prev_search_string.string_type = dest->search_string_info.search_string.string_type;
                    prev_search_string.string.plain_string.pString = dest->search_string_info.search_string.string.plain_string.pString;
                    prev_search_string.string.plain_string.string_len = dest->search_string_info.search_string.string.plain_string.string_len;
                }
                else
                {
                    memset(&prev_search_string, 0, sizeof(GSA_STRING_DATA));
                }

                /* Where actually cloning will take place */
                GSA_INT_StringCopy(&(dest->search_string_info.search_string),
                                GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                (void*)&(src->search_string_info.search_string),
                                GSA_UTIL_STRING_TYPE_API_CRI_STR);

                GSA_DBG_INFO(("Cloned destination handle 0x%x",dest->search_string_info.search_string.string.system_string));

                /* Once cloning is done,saved string can be deleted */
                if ((prev_search_string.string_type > GSA_STRING_TYPE_UNDEF) &&
                    (prev_search_string.string_type < GSA_STRING_TYPE_LAST_VALUE))
                {
                    GSA_INT_StringFree((void *)&(prev_search_string),
                                GSA_UTIL_STRING_TYPE_API_CRI_STR);
                    GSA_DBG_INFO(("Freeing the previous string"));
                }
            }
            else
            {
                dest->search_string_info.search_string.string_type = src->search_string_info.search_string.string_type;
                if (src->search_string_info.search_string.string_type == GSA_STRING_TYPE_PLAIN_STRING)
                {
                    if (src->search_string_info.search_string.string.plain_string.pString != NULL)
                    {
                        /* Since the option is 'Dont allocate memory', the src pointer is
                                           directly set as the destination pointer. Care must be taken by the
                                           caller not free this pointer after usage. */
                        dest->search_string_info.search_string.string.plain_string.pString = src->search_string_info.search_string.string.plain_string.pString;
                        dest->search_string_info.search_string.string.plain_string.string_len = src->search_string_info.search_string.string.plain_string.string_len;
                    }
                    else
                    {
                        dest->search_string_info.search_string.string.plain_string.pString = NULL;
                        dest->search_string_info.search_string.string.plain_string.string_len = 0;
                    }
                }
                else if (src->search_string_info.search_string.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                {
                    /* Directly, set the system string handle in the destination */
                    dest->search_string_info.search_string.string.system_string = src->search_string_info.search_string.string.system_string;
                    GSA_DBG_INFO(("destination handle 0x%x",dest->search_string_info.search_string.string.system_string));
                }
                else
                {
                    GSA_DBG_INFO(("Invalid string type being passed: %d",
                                    src->search_string_info.search_string.string_type));
                }
            }
        }
        else
        {
            /* Free the destination string if anything already set before */
            if ( GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option)
            {
                if ((dest->search_string_info.search_string.string_type > GSA_STRING_TYPE_UNDEF) &&
                    (dest->search_string_info.search_string.string_type < GSA_STRING_TYPE_LAST_VALUE))
                {
                    GSA_INT_StringFree((void *)&(dest->search_string_info.search_string),
                                GSA_UTIL_STRING_TYPE_API_CRI_STR);
                }
            }
            memset(&(dest->search_string_info.search_string), 0, sizeof(GSA_STRING_DATA));
            GSA_DBG_INFO(("Reset the destination"));
        }
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(status);

    return status;
}

/****************************************************************************
*
*  Function Name :GSA_INT_PARAMMGR_IsParamTypeLocator
*
******************************************************************************/
/*!
*  \brief This function will indicate if provided param type is locator.
*
*  \param[in] param_type : Type of GSA parameter.
*  \return    bool : True if it is a locator type param
*                    False otherwise
*
******************************************************************************/
static GSA_BOOLEAN GSA_INT_PARAMMGR_IsParamTypeLocator(GSA_PARAM_TYPE param_type)
{
    GSA_BOOLEAN is_locator = GSA_FALSE;

    switch(param_type)
    {
        case GSA_PARAM_TYPE_SI_SERVICE:
        case GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR:
        case GSA_RESULT_PARAM_TYPE_ALBUMART_URL:
        case GSA_RESULT_PARAM_TYPE_ICON_URL:
        case GSA_PARAM_TYPE_VOD_ASSET:
        case GSA_PARAM_TYPE_PDL_VOD_ASSET:
            is_locator = GSA_TRUE;
        break;
        default:
        break;
    }

    return(is_locator);
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyServerURISettings
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyServerURISettings (GSA_SERVER_INFO_LIST *dest,
                                                                             const GSA_SERVER_INFO_LIST *src,
                                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    int l_index;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyServerURISettings"));

    if( (NULL != src) && (NULL != dest))
    {
        dest->num_of_servers = src->num_of_servers;

        for(l_index = 0; l_index < (int) dest->num_of_servers; l_index++)
        {
            dest->server_info_list[l_index].search_source = src->server_info_list[l_index].search_source;

            if ( GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option )
            {

                /* Memory is not provied for the string, so GSA needs to allocate
                            memory for the destination string and then copy. */
                (void)GSA_INT_StringCopy(&(dest->server_info_list[l_index].server_udnurl),
                                    GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                    (void*)&(src->server_info_list[l_index].server_udnurl),
                                    GSA_UTIL_STRING_TYPE_API_CRI_STR);

                (void)GSA_PORT_memset( (void*)&(dest->server_info_list[l_index].object_id),
                                       0,
                                       (uint32_t)sizeof(GSA_STRING_DATA));

                /* Memory is not provied for the string, so GSA needs to allocate
                            memory for the destination string and then copy. */
                (void)GSA_INT_StringCopy(&(dest->server_info_list[l_index].object_id),
                                    GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                    (void*)&(src->server_info_list[l_index].object_id),
                                    GSA_UTIL_STRING_TYPE_API_CRI_STR);
            }
            else
            {
                dest->server_info_list[l_index].server_udnurl.string_type = src->server_info_list[l_index].server_udnurl.string_type;
                dest->server_info_list[l_index].object_id.string_type     = src->server_info_list[l_index].object_id.string_type;

                /*Copy server URI first */
                if (src->server_info_list[l_index].server_udnurl.string_type == GSA_STRING_TYPE_PLAIN_STRING)
                {

                    if (src->server_info_list[l_index].server_udnurl.string.plain_string.pString != NULL)
                    {
                        /* Since the option is 'Dont allocate memory', the src pointer is
                                           directly set as the destination pointer. Care must be taken by the
                                           caller not free this pointer after usage. */
                        dest->server_info_list[l_index].server_udnurl.string.plain_string.pString = src->server_info_list[l_index].server_udnurl.string.plain_string.pString;
                        dest->server_info_list[l_index].server_udnurl.string.plain_string.string_len = dest->server_info_list[l_index].server_udnurl.string.plain_string.string_len;
                    }
                    else
                    {
                        dest->server_info_list[l_index].server_udnurl.string.plain_string.pString = NULL;
                        dest->server_info_list[l_index].server_udnurl.string.plain_string.string_len = 0;
                    }
                }
                else if (src->server_info_list[l_index].server_udnurl.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                {
                    /* Directly, set the system string handle in the destination */
                    dest->server_info_list[l_index].server_udnurl.string.system_string = src->server_info_list[l_index].server_udnurl.string.system_string;
                }
                else
                {
                    GSA_DBG_ERROR(("Function: GSA_INT_PARAMMGR_CopyServerURLSettings; Invalid String Type being copied: %d",
                                    src->server_info_list[l_index].server_udnurl.string_type));
                }


                /*Copy object ID next*/
                if (src->server_info_list[l_index].object_id.string_type == GSA_STRING_TYPE_PLAIN_STRING)
                {
                    if (src->server_info_list[l_index].object_id.string.plain_string.pString != NULL)
                    {
                        /* Since the option is 'Dont allocate memory', the src pointer is
                                           directly set as the destination pointer. Care must be taken by the
                                           caller not free this pointer after usage. */
                        dest->server_info_list[l_index].object_id.string.plain_string.pString = src->server_info_list[l_index].object_id.string.plain_string.pString;
                        dest->server_info_list[l_index].object_id.string.plain_string.string_len = dest->server_info_list[l_index].object_id.string.plain_string.string_len;
                    }
                    else
                    {
                        dest->server_info_list[l_index].object_id.string.plain_string.pString = NULL;
                        dest->server_info_list[l_index].object_id.string.plain_string.string_len = 0;
                    }
                }
                else if (src->server_info_list[l_index].object_id.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                {
                    /* Directly, set the system string handle in the destination */
                    dest->server_info_list[l_index].object_id.string.system_string = src->server_info_list[l_index].object_id.string.system_string;
                }
                else
                {
                    GSA_DBG_ERROR(("Function: GSA_INT_PARAMMGR_CopyServerURLSettings; Invalid String Type being copied: %d",
                                    src->server_info_list[l_index].object_id.string_type));
                }
            }
        }
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(status);

    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyDvrBookingInfo
*
******************************************************************************/
/*!
*  \brief              Copy list of DVR booking infos.
*
*  \param[in]          DVR booking info list.
*
*  \return             status "ok"
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyDvrBookingInfo (GSA_DVR_BOOKING_INFO_LIST *dest,
                                                                const GSA_DVR_BOOKING_INFO_LIST *src,
                                                                GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyDvrBookingInfo"));

    if( (NULL != src) && (NULL != dest))
    {
        dest->nb_values = 0U;

        if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option)
        {
            dest->booking_info_list =  GSA_PORT_malloc( src->nb_values * ( sizeof(GSA_DVR_BOOKING_INFO) ) );

            if(NULL != dest->booking_info_list)
            {
                (void)GSA_PORT_memset( (void*)dest->booking_info_list, 0, (uint32_t)(( src->nb_values * ( sizeof(GSA_DVR_BOOKING_INFO) ) ) ));
            }
            else
            {
                status = GSA_STATUS_OUT_OF_MEMORY;
                GSA_DBG_ERROR(("Memory allocation failed. status: 0x%X", status));
            }

            if( GSA_STATUS_OK == status )
            {
                (void)memcpy(dest->booking_info_list,
                            src->booking_info_list,
                            (uint32_t)( src->nb_values * ( sizeof(GSA_DVR_BOOKING_INFO) ) ));
                dest->nb_values = src->nb_values;
            }
        }
        else
        {
            dest->booking_info_list = src->booking_info_list;
            dest->nb_values = src->nb_values;
        }
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyEPGInfo
*
******************************************************************************/
/*!
*  \brief              Copy EPG information.
*
*  \param[in]          EPG info.
*
*  \return             status "ok"
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyEPGInfo (GSA_CONTENT_EPG_INFO *dest,
                                                                const GSA_CONTENT_EPG_INFO *src)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyEPGInfo"));

    if( (NULL != src) && (NULL != dest))
    {
        dest->epg_info_mask = src->epg_info_mask;
        dest->negate = src->negate;
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(status);

    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyServiceFilterInfo
*
******************************************************************************/
/*!
*  \brief              Copy service filter information.
*
*  \param[in]          Service Filter info.
*
*  \return             status "ok"
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyServiceFilterInfo (GSA_SERVICE_FILTER_INFO *dest,
                                                                        const GSA_SERVICE_FILTER_INFO *src)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyServiceFilterInfo"));

    if( (NULL != src) && (NULL != dest))
    {
        dest->service_type_mask = src->service_type_mask;
        dest->negate = src->negate;
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyContentClassificationList
*
******************************************************************************/
/*!
*  \brief               Copy list of content classification types.
*
*  \param[in]       DVR booking info list.
*
*  \return             status "ok"
*
******************************************************************************/

static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyContentClassificationList (GSA_CONTENT_CLASSIFICATION_TYPE_LIST *dest,
                                                                             const GSA_CONTENT_CLASSIFICATION_TYPE_LIST *src,
                                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyContentClassificationList"));

    if( (NULL != src) && (NULL != dest))
    {
        dest->nb_values = 0U;

        if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option)
        {
            dest->content_classfication_list =  GSA_PORT_malloc( src->nb_values * ( sizeof(GSA_CONTENT_CLASSIFICATION_TYPE) ) );

            if(NULL != dest->content_classfication_list)
            {
                (void)GSA_PORT_memset( (void*)dest->content_classfication_list, 0, (uint32_t)(( src->nb_values * ( sizeof(GSA_CONTENT_CLASSIFICATION_TYPE) ) ) ));
            }
            else
            {
                status = GSA_STATUS_OUT_OF_MEMORY;
                GSA_DBG_ERROR(("Memory allocation failed. status: 0x%X", status));
            }

            if( GSA_STATUS_OK == status )
            {
                 (void)memcpy(dest->content_classfication_list,
                                src->content_classfication_list,
                                (uint32_t)( src->nb_values * ( sizeof(GSA_CONTENT_CLASSIFICATION_TYPE) ) ));
                 dest->nb_values = src->nb_values;
            }
        }
        else
        {
            dest->content_classfication_list = src->content_classfication_list;
            dest->nb_values = src->nb_values;
        }
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyParam
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyParam( GSA_PARAMETER_BAG_PARAMETER *dest_param,
                                                    GSA_PARAMETER_BAG_PARAMETER *src_param,
                                                    GSA_INT_PARAMMGR_COPY_PARAM_OPTION option )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    bool memory_allocated = false;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyParam"));

    if(GSA_PARAMETER_VALID == src_param->validity)
    {
        if( (src_param->type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
            (src_param->type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
        {
                dest_param->sources = src_param->sources;
                dest_param->type    = src_param->type;

            if ( GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option )
            {
                /* Memory is not provied for the string, so GSA needs to allocate
                   memory for the destination string and then copy. */
                (void)GSA_INT_StringCopy(&(dest_param->data.string_data),
                                         GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                         &(src_param->data.string_data),
                                         GSA_UTIL_STRING_TYPE_API_CRI_STR );
            }
            else
            {
                dest_param->data.string_data.string_type = src_param->data.string_data.string_type;

                if (src_param->data.string_data.string_type == GSA_STRING_TYPE_PLAIN_STRING)
                {
                    if (src_param->data.string_data.string.plain_string.pString != NULL)
                    {
                        /* Since the option is 'Dont allocate memory', the src pointer is
                                           directly set as the destination pointer. Care must be taken by the
                                           caller not free this pointer after usage. */
                        dest_param->data.string_data.string.plain_string.pString = src_param->data.string_data.string.plain_string.pString;
                        dest_param->data.string_data.string.plain_string.string_len = src_param->data.string_data.string.plain_string.string_len;
                    }
                    else
                    {
                        dest_param->data.string_data.string.plain_string.pString = NULL;
                        dest_param->data.string_data.string.plain_string.string_len = 0;
                    }
                }
                else if (src_param->data.string_data.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                {
                    /* Directly, set the system string handle in the destination */
                    dest_param->data.string_data.string.system_string = src_param->data.string_data.string.system_string;
                }
                else
                {
                    GSA_DBG_ERROR(("Function: GSA_INT_PARAMMGR_CopyParam; Invalid String Type being copied: %d",
                                    src_param->data.string_data.string_type));
                }
            }
            dest_param->validity = GSA_PARAMETER_VALID;
        }
        else if( (src_param->type > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
                 (src_param->type < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
        {
            dest_param->sources  = src_param->sources;
            dest_param->type     = src_param->type;
            dest_param->validity = GSA_PARAMETER_VALID;

            dest_param->data.int_value = src_param->data.int_value;
        }
        else if( (src_param->type > GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_LOW) &&
                 (src_param->type < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH) )
        {
            dest_param->sources  = src_param->sources;
            dest_param->type     = src_param->type;
            dest_param->validity = GSA_PARAMETER_VALID;

            dest_param->data.sign_int_value = src_param->data.sign_int_value;
        }
        else if( (src_param->type > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                 (src_param->type < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) )
        {
            dest_param->sources = src_param->sources;
            dest_param->type    = src_param->type;
            dest_param->data.aggr_data.data_len = src_param->data.aggr_data.data_len;

            if( GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option )
            {
                 /* ULive01502162-[FATF][UPC~AutoComp]SEARCH memory corruption on initiating keyword search*/
                /* This condition  is a workaround - need to be removed later */
                if ((GSA_PARAM_TYPE_SEARCH_CONFIGURATION != src_param->type) ||
                    (GSA_PARAMETER_VALID != dest_param->validity))
                {
                    dest_param->data.aggr_data.pData =
                                    GSA_PORT_malloc(src_param->data.aggr_data.data_len);

                    if(dest_param->data.aggr_data.pData != NULL)
                    {
                        dest_param->data.aggr_data.data_len = src_param->data.aggr_data.data_len;
                        /* Initialize the destination  parameter */
                        (void)GSA_PORT_memset(dest_param->data.aggr_data.pData, 0,
                                              dest_param->data.aggr_data.data_len);
                        memory_allocated = true;
                    }
                }
            }
            if(NULL != dest_param->data.aggr_data.pData)
            {
                if(GSA_PARAM_TYPE_SEARCH_CONFIGURATION == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopySearchSettings((GSA_SEARCH_CONFIGURATIONS*)dest_param->data.aggr_data.pData,
                                                                 (GSA_SEARCH_CONFIGURATIONS*)src_param->data.aggr_data.pData,
                                                                  option);
                }
                else if(GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopyAutoCompleteSettings((GSA_AUTOCOMPLETE_CONFIGURATIONS*) dest_param->data.aggr_data.pData,
                                                                       (GSA_AUTOCOMPLETE_CONFIGURATIONS*) src_param->data.aggr_data.pData,
                                                                        option);
                }
                else if(GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopySourceAndTargetList((GSA_SEARCH_SOURCE_TARGET_LIST*) dest_param->data.aggr_data.pData,
                                                                      (GSA_SEARCH_SOURCE_TARGET_LIST*) src_param->data.aggr_data.pData,
                                                                       option);
                   dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if(GSA_TRUE == GSA_INT_PARAMMGR_IsParamTypeLocator(src_param->type))
                {
                    status = GSA_INT_PARAMMGR_CopyLocator((GSA_LOCATOR*) dest_param->data.aggr_data.pData,
                                                             (GSA_LOCATOR*) src_param->data.aggr_data.pData,
                                                             option);
                }
                else if((GSA_PARAM_TYPE_AUDIO_LANG == src_param->type) ||
                        (GSA_PARAM_TYPE_SUBTITLE_LANG == src_param->type) ||
                        (GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG == src_param->type))
                {
                    memcpy(dest_param->data.aggr_data.pData, src_param->data.aggr_data.pData,
                                                           src_param->data.aggr_data.data_len);
                }
                else if(GSA_PARAM_TYPE_SERVER_URI_LIST == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopyServerURISettings((GSA_SERVER_INFO_LIST*)dest_param->data.aggr_data.pData,
                                                                    (GSA_SERVER_INFO_LIST*)src_param->data.aggr_data.pData,
                                                                     option);
                }
                else if(GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopyDvrBookingInfo((GSA_DVR_BOOKING_INFO_LIST*)dest_param->data.aggr_data.pData,
                                                                    (GSA_DVR_BOOKING_INFO_LIST*)src_param->data.aggr_data.pData,
                                                                    option);
                }
                else if(GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopyContentClassificationList((GSA_CONTENT_CLASSIFICATION_TYPE_LIST*)dest_param->data.aggr_data.pData,
                                                                    (GSA_CONTENT_CLASSIFICATION_TYPE_LIST*)src_param->data.aggr_data.pData,
                                                                    option);
                }
                else if(GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopyContentIdentifiers((GSA_CONTENT_IDENTIFIER_LIST*)dest_param->data.aggr_data.pData,
                                                             (GSA_CONTENT_IDENTIFIER_LIST*)src_param->data.aggr_data.pData,
                                                             option);
                }
                else if(GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopyClassificationKeyList((GSA_CLASSIFICATION_KEY_LIST*)dest_param->data.aggr_data.pData,
                                                                    (GSA_CLASSIFICATION_KEY_LIST*)src_param->data.aggr_data.pData,
                                                                     option);
                }
                else if(GSA_PARAM_TYPE_SERVICE_ID_LIST == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopyServiceIDList((GSA_SERVICE_ID_LOCATOR_LIST*)dest_param->data.aggr_data.pData,
                                                                (GSA_SERVICE_ID_LOCATOR_LIST*)src_param->data.aggr_data.pData,
                                                                 option);
                }
                else if(GSA_PARAM_TYPE_ASSET_MEDIA_URL_INFO_LIST == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopyAssetMediaURLSettings((GSA_ASSET_MEDIA_URL_INFO_LIST*)dest_param->data.aggr_data.pData,
                                                                        (GSA_ASSET_MEDIA_URL_INFO_LIST*)src_param->data.aggr_data.pData,
                                                                         option);
                }
                else if(GSA_PARAM_TYPE_SEARCH_STRING_INFO == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopySearchStringInfo((GSA_SEARCH_STRING_INFO*)dest_param->data.aggr_data.pData,
                                                                   (GSA_SEARCH_STRING_INFO*)src_param->data.aggr_data.pData,
                                                                    option);
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if(GSA_PARAM_TYPE_ARR_BOOKING_LIST == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopyARRParameterList((GSA_ARR_PARAMETER_LIST*)dest_param->data.aggr_data.pData,
                                                                   (GSA_ARR_PARAMETER_LIST*)src_param->data.aggr_data.pData,
                                                                    option);
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if((GSA_PARAM_TYPE_ACTOR_LIST == src_param->type) || (GSA_PARAM_TYPE_DIRECTOR_LIST == src_param->type))
                {
                    status = GSA_INT_PARAMMGR_CopyStringParameterList((GSA_STRING_LIST*)dest_param->data.aggr_data.pData,
                                                                   (GSA_STRING_LIST*)src_param->data.aggr_data.pData,
                                                                    option);
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if(GSA_PARAM_TYPE_PURCHASE_HISTORY_DEVICE_ADDRESS == src_param->type)
                {
                    GSA_INT_PARAMMGR_CopyDeviceAddressInfo(dest_param->data.aggr_data.pData,
                                                           src_param->data.aggr_data.pData,
                                                           option);
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if(GSA_PARAM_TYPE_EPG_INFO_MASK == src_param->type)
                {
                    GSA_INT_PARAMMGR_CopyEPGInfo(dest_param->data.aggr_data.pData,
                                                           src_param->data.aggr_data.pData);
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if(GSA_PARAM_TYPE_SERVICE_TYPE_MASK == src_param->type)
                {
                    GSA_INT_PARAMMGR_CopyServiceFilterInfo(dest_param->data.aggr_data.pData,
                                                           src_param->data.aggr_data.pData);
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if(GSA_PARAM_TYPE_EXTENDED_DESCRIPTION == src_param->type)
                {
                    status = GSA_INT_PARAMMGR_CopyExtendedDescriptor((GSA_EXTENDED_DESCRIPTION_LIST*)dest_param->data.aggr_data.pData,
                                                                    (GSA_EXTENDED_DESCRIPTION_LIST*)src_param->data.aggr_data.pData,
                                                                     option);
                }
                else
                {
                    status = GSA_STATUS_INVALID_PARAM;
                    GSA_DBG_ERROR(("Unknown Aggregate data type!!! Type = %d", src_param->type));
                }

                if(status != GSA_STATUS_OK)
                {
                    if(memory_allocated == true)
                    {
                        /* Delete the memory if the copy fails */
                        GSA_PORT_free(dest_param->data.aggr_data.pData);
                        dest_param->data.aggr_data.pData = NULL;
                        dest_param->data.aggr_data.data_len = 0U;
                    }
                    dest_param->validity = GSA_PARAMETER_INVALID;
                }
                else
                {
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
            }
            else
            {
                status = (GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option)?
                          GSA_STATUS_ILLEGAL_OPERATION:
                          GSA_STATUS_OUT_OF_MEMORY;
                dest_param->validity = GSA_PARAMETER_INVALID;
                dest_param->data.aggr_data.data_len = 0U;
            }
        }
        else
        {
            dest_param->sources = GSA_SEARCH_SOURCE_INVALID;
            dest_param->validity = GSA_PARAMETER_INVALID;

            status = GSA_STATUS_NOT_OK;
            GSA_DBG_ERROR(("Unknow data type = %d", src_param->type ));
        }
    }
    else
    {
        dest_param->sources = GSA_SEARCH_SOURCE_INVALID;
        dest_param->validity = GSA_PARAMETER_INVALID;

        status = GSA_STATUS_NOT_OK;
        GSA_DBG_INFO(("Invalid type chosen = %d", src_param->type ));
    }
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_API_ParameterBagSetParameter
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteParam( GSA_PARAMETER_BAG_PARAMETER *parameter)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_SEARCH_CONFIGURATIONS *psrch_config = NULL;
    GSA_SERVER_INFO_LIST *pServer_url_list = NULL;
    GSA_DVR_BOOKING_INFO_LIST *pBooking_info_list = NULL;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST    *pContent_classfication_list = NULL;
    GSA_CONTENT_IDENTIFIER_LIST *content_identifier_list = NULL;
    GSA_CLASSIFICATION_KEY_LIST *pClassification_key_list = NULL;
    GSA_SERVICE_ID_LOCATOR_LIST *server_id_list = NULL;
    GSA_SEARCH_SOURCE_TARGET_LIST *psource_target_list = NULL;
    GSA_ASSET_MEDIA_URL_INFO_LIST *asset_media_url_info = NULL;
    GSA_EXTENDED_DESCRIPTION_LIST *ext_desc_list = NULL;
    GSA_SEARCH_STRING_INFO *string_info = NULL;
    int l_index = 0U;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DeleteParam"));
    /* If validity is not set then there is no point to do go further  -
            It's not necessarily an error condition so returning status as OK */
    if (GSA_PARAMETER_VALID != parameter->validity)
    {
        GSA_DBG_WARN(("Parmeter is not valid"));
    }
    else if( (parameter->type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
        (parameter->type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
    {
        status = GSA_INT_StringFree((void *)&(parameter->data.string_data),
                                            GSA_UTIL_STRING_TYPE_API_CRI_STR);
    }
    else if ( (parameter->type > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
             (parameter->type < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) &&
             (NULL != parameter->data.aggr_data.pData))
    {
        if(GSA_TRUE == GSA_INT_PARAMMGR_IsParamTypeLocator(parameter->type))
        {
            status = GSA_PARAMMGR_DeleteLocator((GSA_LOCATOR *)parameter->data.aggr_data.pData);
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_PARAMMGR_DeleteLocator failed"));
                status = GSA_STATUS_FAILED;
            }
        }
        else if (GSA_PARAM_TYPE_SEARCH_CONFIGURATION == parameter->type)
        {
            psrch_config = (GSA_SEARCH_CONFIGURATIONS*)parameter->data.aggr_data.pData;
            status = GSA_INT_StringFree((void *)&(psrch_config->search_string_info.search_string),
                                            GSA_UTIL_STRING_TYPE_API_CRI_STR);
        }
        else if (GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST == parameter->type)
        {
            psource_target_list = (GSA_SEARCH_SOURCE_TARGET_LIST*)parameter->data.aggr_data.pData;
            status = GSA_INT_PARAMMGR_DeleteSourceTargetList(psource_target_list);
        }
        else if (GSA_PARAM_TYPE_SERVER_URI_LIST == parameter->type)
        {
            pServer_url_list = (GSA_SERVER_INFO_LIST*)parameter->data.aggr_data.pData;
            for(l_index = 0; l_index < (int)pServer_url_list->num_of_servers; l_index++)
            {
                status = GSA_INT_StringFree(&(pServer_url_list->server_info_list[l_index].server_udnurl),
                                        GSA_UTIL_STRING_TYPE_API_CRI_STR);
                status = GSA_INT_StringFree(&(pServer_url_list->server_info_list[l_index].object_id),
                                        GSA_UTIL_STRING_TYPE_API_CRI_STR);
            }
        }
        else if (GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST == parameter->type)
        {
            pBooking_info_list = (GSA_DVR_BOOKING_INFO_LIST*)parameter->data.aggr_data.pData;
            pBooking_info_list->nb_values=0;
            GSA_PORT_free( pBooking_info_list->booking_info_list);
        }
        else if (GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST == parameter->type)
        {
            pContent_classfication_list = (GSA_CONTENT_CLASSIFICATION_TYPE_LIST*)parameter->data.aggr_data.pData;
            pContent_classfication_list->nb_values=0;
            GSA_PORT_free( pContent_classfication_list->content_classfication_list);
        }
        else if (GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST == parameter->type)
        {
            content_identifier_list = (GSA_CONTENT_IDENTIFIER_LIST*)parameter->data.aggr_data.pData;
            status = GSA_INT_PARAMMGR_DeleteContentIdentifiers(content_identifier_list);
        }
        else if (GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST == parameter->type)
        {
            pClassification_key_list = (GSA_CLASSIFICATION_KEY_LIST*)parameter->data.aggr_data.pData;
            status = GSA_INT_PARAMMGR_DeleteClassificationKeyList(pClassification_key_list);
        }
        else if (GSA_PARAM_TYPE_SERVICE_ID_LIST == parameter->type)
        {
            server_id_list = (GSA_SERVICE_ID_LOCATOR_LIST*)parameter->data.aggr_data.pData;
            status = GSA_INT_PARAMMGR_DeleteServiceIDList(server_id_list);
        }
        else if (GSA_PARAM_TYPE_ASSET_MEDIA_URL_INFO_LIST == parameter->type)
        {
            asset_media_url_info = (GSA_ASSET_MEDIA_URL_INFO_LIST*)parameter->data.aggr_data.pData;
            status = GSA_INT_PARAMMGR_DeleteAssetMediaInfoList(asset_media_url_info);
        }
        else if (GSA_PARAM_TYPE_SEARCH_STRING_INFO == parameter->type)
        {
            string_info = (GSA_SEARCH_STRING_INFO*)parameter->data.aggr_data.pData;
            status = GSA_INT_StringFree((void *)&(string_info->search_string),
                                                GSA_UTIL_STRING_TYPE_API_CRI_STR);
        }
        else if (GSA_PARAM_TYPE_ARR_BOOKING_LIST == parameter->type)
        {
            status = GSA_INT_PARAMMGR_DeleteARRParameterList((GSA_ARR_PARAMETER_LIST*)
                                                              parameter->data.aggr_data.pData);
        }
        else if ((GSA_PARAM_TYPE_ACTOR_LIST == parameter->type) || (GSA_PARAM_TYPE_DIRECTOR_LIST == parameter->type))
        {
            status = GSA_INT_PARAMMGR_DeleteStringList((GSA_STRING_LIST*)
                                                        parameter->data.aggr_data.pData);
        }
        else if (GSA_PARAM_TYPE_PURCHASE_HISTORY_DEVICE_ADDRESS == parameter->type)
        {
            status = GSA_INT_PARAMMGR_DeleteDeviceAddressInfo((GSA_DEVICE_ADDR*)parameter->data.aggr_data.pData);
        }
        else if (GSA_PARAM_TYPE_EXTENDED_DESCRIPTION == parameter->type)
        {
            ext_desc_list = (GSA_EXTENDED_DESCRIPTION_LIST*)parameter->data.aggr_data.pData;
            status = GSA_INT_PARAMMGR_DeleteExtendedDescriptor(ext_desc_list);
        }
        else
        {
            GSA_DBG_INFO(("parameter->type: %d",parameter->type));
        }
        GSA_PORT_free(parameter->data.aggr_data.pData);
        parameter->data.aggr_data.pData = NULL;
        parameter->data.aggr_data.data_len = 0U;
    }
    else
    {
        GSA_DBG_INFO(("parameter->type: %d",parameter->type));
    }
    GSA_DBG_EXIT(status);
    return status;
}



/*******************************************************************************
*
*  Function Name : GSA_API_ParameterBagSetParameter
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CompareParam( const GSA_PARAMETER_BAG_PARAMETER *param1,
                                                       const GSA_PARAMETER_BAG_PARAMETER *param2,
                                                       int *compare_result)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    *compare_result = 1;

    if( param1->type == param2->type )
    {
        status = GSA_STATUS_OK;

        if( ( param1->type > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
            ( param1->type < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
        { /* Integer type */

            *compare_result = (param1->data.int_value == param2->data.int_value) ?
                              0 : 1;
        }
        else if( ( param1->type > GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_LOW) &&
                 ( param1->type < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH) )
        { /* Signed Integer type */

            *compare_result = (param1->data.sign_int_value == param2->data.sign_int_value) ?
                              0 : 1;
        }
        else if( ( param1->type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                 ( param1->type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
        { /* String data */
            *compare_result = GSA_INT_APICriStringCompare( &(param1->data.string_data),
                                                           &(param2->data.string_data) );

            if(*compare_result != 0)
            {
                *compare_result = 1;
            }
        }
        else if (GSA_TRUE == GSA_INT_PARAMMGR_IsParamTypeLocator(param1->type))
        {
            status = GSA_INT_PARAMMGR_CompareLocators((GSA_LOCATOR *)param1->data.aggr_data.pData,
                                                      (GSA_LOCATOR *)param2->data.aggr_data.pData,
                                                       compare_result);
        }
        else
        { /* No idea on how to compare aggregate data!!! */
            *compare_result = 1;
        }
    }
    return status;
}


static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CompareLocators (const GSA_LOCATOR *pLocator1,const GSA_LOCATOR *pLocator2,
                                                                 int *pCompare_result)
{

    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    bool bool_value = false;
    SYSTEMLANG_ISO639                    language;
    SYSTEMSTRING_CompareResult compare_result;
    GSA_DLNA_OBJECT_LOCATOR* pDlnaLocator1 = pLocator1->locator.aggr_id.pData;
    GSA_DLNA_OBJECT_LOCATOR* pDlnaLocator2 = pLocator2->locator.aggr_id.pData;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CompareLocators"));

    if ((pLocator1 != NULL) && (pLocator2 != NULL) && (pCompare_result != NULL))
    {
        status = GSA_STATUS_OK;
        (*pCompare_result) = 1;

    if (pLocator1->type == pLocator2->type)
    {
            if ((pLocator1->type == GSA_LOCATOR_TYPE_ASSET_ID) ||
                (pLocator1->type == GSA_LOCATOR_TYPE_PROGRAM_ID))
            {
                /* Interger Comparison */
                if (pLocator1->locator.int_id == pLocator2->locator.int_id)
                {
                    (*pCompare_result) = 0;
                }
            }
            else if (pLocator1->type == GSA_LOCATOR_TYPE_SYSTEM_LOCATOR)
            {
                /* System Locator Comparison*/
                sys_status = SYSTEMLOCATOR_Compare(pLocator1->locator.locator_handle,
                                            pLocator2->locator.locator_handle,
                                            &bool_value);

                if((SYSTEMLOCATOR_STATUS_OK == sys_status) && (true == bool_value))
                {
                    *pCompare_result = 0;
                }

            }
            else if ((pLocator1->type == GSA_LOCATOR_TYPE_DVB_REF) ||
                 (pLocator1->type == GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR))
            {
                if ((pLocator1->locator.aggr_id.pData != NULL) &&
                    (pLocator2->locator.aggr_id.pData != NULL) &&
                    (pLocator1->locator.aggr_id.data_len == pLocator2->locator.aggr_id.data_len))
                {
                    /* Memory Compare */
                    (*pCompare_result) = memcmp(pLocator1->locator.aggr_id.pData,
                                                pLocator2->locator.aggr_id.pData,
                                                pLocator1->locator.aggr_id.data_len);

                    if ((*pCompare_result) != 0)
                    {
                        (*pCompare_result) = 1;
                    }
                }
            }
            else if(pLocator1->type == GSA_LOCATOR_TYPE_DLNA_OBJECT)
            {
                if ((pLocator1->locator.aggr_id.pData != NULL) &&
                    (pLocator2->locator.aggr_id.pData != NULL) &&
                    (pLocator1->locator.aggr_id.data_len == pLocator2->locator.aggr_id.data_len))
                {
                    /*Call the systemstring function to get the language*/
                    sys_status = SYSTEMSTRING_GetLanguage(
                                (SYSTEMSTRING_Handle)pDlnaLocator1->object_id.string.system_string,
                                                                        &language);
                    if(SYSTEMSTRING_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMSTRING_GetLanguage failed"));

                        /*Return unequal in case of error*/
                        *pCompare_result = 1;
                    }
                    else
                    {
                        *pCompare_result = 0;
                    }

                    if(*pCompare_result == 0)
                    {
                        /* System String Comparison*/
                        sys_status = SYSTEMSTRING_Compare(pDlnaLocator1->object_id.string.system_string,
                                                    pDlnaLocator2->object_id.string.system_string,
                                                    language,
                                                    &compare_result);

                        if((SYSTEMSTRING_STATUS_OK == sys_status)
                            && (SYSTEMSTRING_COMPARE_RESULT_EQUAL == compare_result))
                        {
                            *pCompare_result = 0;
                        }
                        else
                        {
                            *pCompare_result = 1;
                        }
                    }

                    if(*pCompare_result == 0)
                    {
                        /* System String Comparison*/
                        sys_status = SYSTEMSTRING_Compare(pDlnaLocator1->server_udn.string.system_string,
                                                    pDlnaLocator2->server_udn.string.system_string,
                                                    language,
                                                    &compare_result);
                        if((SYSTEMSTRING_STATUS_OK == sys_status)
                            && (SYSTEMSTRING_COMPARE_RESULT_EQUAL == compare_result))
                        {
                            *pCompare_result = 0;
                        }
                        else
                        {
                            *pCompare_result = 1;
                        }
                    }

                }
            }
            else
            {
                status = GSA_STATUS_NOT_OK;
                GSA_DBG_ERROR(("Unknow Locator type = %d", pLocator1->type));
            }

        }
    }

    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_UpdateParam
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_UpdateParam( GSA_INTERNAL_PARAMETER_BAG  *param_int_bag,
                                                      GSA_PARAMETER_BAG_PARAMETER *parameter,
                                                      int param_block_num,
                                                      int param_index,
                                                      GSA_BOOLEAN overwrite)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    int l_block_index;
    GSA_PARAMMGR_PARAMETER_BLOCK *param_block;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_UpdateParam"));

    param_block = param_int_bag->search_param;
    if( (NULL != param_block) &&
        (param_block_num != -1) &&
        (param_index != -1) )
    {
        for(l_block_index = 0; l_block_index < param_block_num; l_block_index++)
        {
            param_block = param_block->next;
            if( NULL != param_block)
            {
                break;
            }
        }
        if( NULL != param_block )
        {
            if(param_index < param_block->count)
            {
                if (GSA_TRUE == overwrite)
                {
                    status = GSA_INT_PARAMMGR_DeleteParam(&(param_block->param[param_index]));
                    param_block->param[param_index].validity = GSA_PARAMETER_INVALID;

                    status = GSA_INT_PARAMMGR_CopyParam( &(param_block->param[param_index]),
                                                         parameter,
                                                         GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM );
                }
                else
                {

                    /*CQ1146863:[SRCH][REG] Wrong flag is passed to GSA_INT_PARAMMGR_UpdateParam in GSA_INT_PARAMMGR_SetSearchParam*/
                    /*GSA_INT_PARAMMGR_CopyParam is removed as only updation of sources is required when values are not same and not doing the validity
                     check of source being copied as in GSA_INT_PARAMMGR_SearchParamNextLocation when we do a copy with the option set as ALLOCATE_MEM
                     the validity if it is set to GSA_PARAMETER_VALID */

                    param_block->param[param_index].sources = parameter->sources;
                    status = GSA_STATUS_OK;

                }

            }
            else
            {
                /* Put debug logs here */
                status = GSA_STATUS_NOT_OK;
            }
        }
    }
    else
    { /* Insert at the end */
        if( NULL == param_int_bag->search_param)
        {
            param_int_bag->search_param = GSA_INT_PARAMMGR_CreateParamBlock();
            param_block = param_int_bag->search_param;
        }
        if( NULL != param_block)
        {
            while( NULL != param_block->next)
            { /* Go to the end of the list */
                param_block = param_block->next;
            }
            if( param_block->count < (int)GSA_PARAMMGR_PARAM_BLOCK_SIZE )
            { /* There is space available in this block, insert here */
                status = GSA_INT_PARAMMGR_CopyParam( &(param_block->param[param_block->count]),
                                                     parameter,
                                                     GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM );
                (param_block->count)++;
            }
            else
            { /* This block is full. Will have to create a new one */
                param_block->next = GSA_INT_PARAMMGR_CreateParamBlock();
                param_block = param_block->next;
                status = GSA_INT_PARAMMGR_CopyParam( &(param_block->param[0]),
                                                     parameter,
                                                     GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM );
                (param_block->count)++;
            }
        }
        else
        {
            status = GSA_STATUS_OUT_OF_MEMORY;
            /* Logs */
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}



/*******************************************************************************
*
*  Function Name : GSA_API_ParameterBagSetParameter
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_SetSearchParam( GSA_INTERNAL_PARAMETER_BAG *param_int_bag,
                                                         GSA_PARAMETER_BAG_PARAMETER *parameter )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PARAMMGR_PARAMETER_BLOCK *l_param_block = param_int_bag->search_param;
    GSA_PARAMETER_BAG_PARAMETER temp_param;
    int compare_result;
    int param_block_num, param_index;
    bool is_param_updated = false;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_SetSearchParam"));

    if( NULL == l_param_block)
    {
        l_param_block = GSA_INT_PARAMMGR_CreateParamBlock();
        param_int_bag->search_param = l_param_block;
    }

    param_block_num = -1;
    param_index     = -1;
    while(( NULL != l_param_block) && (!is_param_updated))
    {
        (void)GSA_PORT_memset( &temp_param,
                             0,
                             sizeof(GSA_PARAMETER_BAG_PARAMETER) );

        status = GSA_INT_PARAMMGR_SearchParamNextLocation( param_int_bag,
                                                           parameter->type,
                                                           &temp_param,
                                                           &param_block_num,
                                                           &param_index );
        if( GSA_STATUS_OK == status )
        {/* This type is already set. So, now check
        1) If its same value for different source, then, just set source_mask appropriately
        2) If different value for one of the source that was alredy set, then, reset that
           source(s) bit and Store this new value for the specified source */

            status = GSA_INT_PARAMMGR_CompareParam( parameter,
                                                    &temp_param,
                                                    &compare_result );
            if( GSA_STATUS_OK == status )
            {
                if(0 == compare_result)
                { /* Means equal */
                    /* Mark this source to the sources and update the param */

                    temp_param.sources = temp_param.sources | parameter->sources;

                    status = GSA_INT_PARAMMGR_UpdateParam( param_int_bag,
                                                           &temp_param,
                                                           param_block_num,
                                                           param_index,
                                                           GSA_TRUE);

                    /* Now delete the already allocated parameter */
                    (void)GSA_INT_PARAMMGR_DeleteParam(&temp_param);
                    is_param_updated = true;
                }
                else
                {/* The param values are found to be not equal. So now reset the
            the sources flag for sources that are set in input param */

                    /* Resetting common sources here */
                    temp_param.sources = (temp_param.sources)XOR (temp_param.sources AND parameter->sources);
                    if (GSA_SEARCH_SOURCE_INVALID == temp_param.sources)
                    {

                        status = GSA_INT_PARAMMGR_UpdateParam( param_int_bag,
                                                       parameter,
                                                       param_block_num,
                                                       param_index,
                                                       GSA_TRUE);

                      /* Now delete the already allocated parameter */
                      (void)GSA_INT_PARAMMGR_DeleteParam(&temp_param);
                      is_param_updated = true;

                    }
                    else
                    {
                        status = GSA_INT_PARAMMGR_UpdateParam( param_int_bag,
                                                       &temp_param,
                                                       param_block_num,
                                                       param_index,
                                                       GSA_FALSE);


                        /* Now delete the already allocated parameter */
                        (void)GSA_INT_PARAMMGR_DeleteParam(&temp_param);

                        /* Try to see if you find same value somewhere later. */
                        /*continue;*/
                    }
                }
            }
        }
        else
        { /* This type of param is not available from the index given. Store it at the end */
            /* Now store the new parameter */
            status = GSA_INT_PARAMMGR_UpdateParam( param_int_bag,
                                                   parameter,
                                                   -1,
                                                   -1,
                                                   GSA_FALSE);
            is_param_updated = true;
        }
    }
    return status;
}



/*******************************************************************************
*
*  Function Name : GSA_API_ParameterBagSetParameter
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_SetSettingsParam( GSA_INTERNAL_PARAMETER_BAG *param_int_bag,
                                                           GSA_PARAMETER_BAG_PARAMETER *parameter )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_PARAMETER_BAG_PARAMETER *l_parambag = NULL;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_SetSettingsParam"));

    switch(parameter->type)
    {
        case GSA_PARAM_TYPE_SEARCH_CONFIGURATION:
        {
            /* Free the parameter in-case this parameter was set previously */
            if (param_int_bag->search_setting.type == GSA_PARAM_TYPE_SEARCH_CONFIGURATION)
            {
                /* ULive01502162-[FATF][UPC~AutoComp]SEARCH memory corruption on initiating keyword search*/
                /* Workaround :No need to delete here being handled in GSA_INT_PARAMMGR_CopyParam */
#if 0
                GSA_INT_PARAMMGR_DeleteParam(&param_int_bag->search_setting);
#endif
            }

            l_parambag = &(param_int_bag->search_setting);
        }
        break;

        case GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION:
        {
            /* Free the parameter in-case this parameter was set previously */
            if (param_int_bag->autocomplete_setting.type == GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION)
            {
                GSA_INT_PARAMMGR_DeleteParam(&param_int_bag->autocomplete_setting);
            }

            l_parambag = &(param_int_bag->autocomplete_setting);
        }
        break;

        case GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST:
        {
            /* Free the parameter in-case this parameter was set previously */
            if (param_int_bag->source_target_list.type == GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST)
            {
                GSA_INT_PARAMMGR_DeleteParam(&param_int_bag->source_target_list);
            }

            l_parambag = &(param_int_bag->source_target_list);
        }
        break;


        default:
        {
            GSA_DBG_ERROR(("Unknown Settings type. type = %d", parameter->type));
            l_parambag = NULL;
        }
        break;
    }
    if(NULL != l_parambag)
    {
        status = GSA_INT_PARAMMGR_CopyParam( l_parambag,
                                             parameter,
                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM );
    }
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_API_ParameterBagSetParameter
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_ParameterBagSetParameter( __IN__ GSA_PARAMETER_BAG param_bag,
                                                        __IN__ GSA_PARAMETER_BAG_PARAMETER *param,
                                                        __IN__ uint32_t num_params )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_INTERNAL_PARAMETER_BAG *l_parambag_handle = (GSA_INTERNAL_PARAMETER_BAG *)NULL;
    int l_index;

    GSA_DBG_ENTER(("GSA_PARAMMGR_ParameterBagSetParameter"));

    GSA_DBG_INFO(("[Input] param_bag = 0x%X [Input] param = 0x%X [Input]num_param = %d", param_bag, param, num_params));

    l_parambag_handle = GSA_PARAMMGR_INT_DecodeUniqueHandle(param_bag);
    if( NULL != l_parambag_handle )
    {

        if(GSA_ALLOCATED == l_parambag_handle->state)
        {
            for( l_index = 0; l_index < (int)num_params; l_index++ )
            {
                GSA_DBG_INFO(("l_index-%d . (Source, type) = (0x%X, %d) ", l_index,
                          param[l_index].sources,
                          param[l_index].type ));

                if( (param[l_index].type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                    (param[l_index].type < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH) )
                {
                    status = GSA_INT_PARAMMGR_SetSearchParam( l_parambag_handle,
                                                              &param[l_index] );
                }
                else if( (GSA_PARAM_TYPE_SEARCH_CONFIGURATION == param[l_index].type) ||
                         (GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION == param[l_index].type) ||
                         (GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST == param[l_index].type))
                { /* Set Search_config */
                    status = GSA_INT_PARAMMGR_SetSettingsParam( l_parambag_handle,
                                                                &param[l_index] );
                }
                else if ((param[l_index].type > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                         (param[l_index].type < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH))
                {
                    status = GSA_INT_PARAMMGR_SetSearchParam( l_parambag_handle,
                                                              &param[l_index] );
                }
                else
                {
                    GSA_DBG_ERROR(("Unhandled parameter being passed!!!" ));
                }
            }
        }
    }
    GSA_DBG_INFO(("[Output]Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_PARAMMGR_GetSearchCriteria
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
static GSA_BASIC_STATUS GSA_PARAMMGR_GetSearchCriteria( const GSA_INTERNAL_PARAMETER_BAG *param_int_bag,
                                                        GSA_PARAMETER_BAG_PARAMETER *param )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    int l_index;
    GSA_PARAMMGR_PARAMETER_BLOCK *param_block = param_int_bag->search_param;
    GSA_SEARCH_SOURCE temp_source;

    GSA_DBG_ENTER(("GSA_PARAMMGR_GetSearchCriteria"));
    if(NULL != param_block)
    {
        while(NULL != param_block)
        {
            for(l_index = 0; l_index < param_block->count; l_index++)
            {
                if(param->type == param_block->param[l_index].type)
                {
                    /* Check if the sources flag of param is equal to or subset of
                             what is set */
                    if( 0U != (param_block->param[l_index].sources AND param->sources) )
                    {
                        status = GSA_STATUS_OK;
                        param->validity = GSA_PARAMETER_VALID;

                        /* Store and restore the sources value, as the copy() would have overwritten */
                        temp_source = param->sources;
                        status = GSA_INT_PARAMMGR_CopyParam( param,
                                                          &(param_block->param[l_index]),
                                                          GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM );

                        /* Sources of stored parameter which are matching with requested parameter
                            sources should only be returned */
                        if (status == GSA_STATUS_OK)
                        {
                            param->sources &= temp_source;
                        }
                        break;
                    }
                }
                else
                {
                    GSA_DBG_INFO(("param type is not mathcing... param type = %d index = %d",param->type,l_index));
                }
            }
            param_block = param_block->next;
        }
    }
    GSA_DBG_INFO(("Return status = %d",status));
    GSA_DBG_EXIT(status);
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_PARAMMGR_GetSettingsCriterion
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
static GSA_BASIC_STATUS GSA_PARAMMGR_GetSettingsCriterion( GSA_INTERNAL_PARAMETER_BAG *param_int_bag,
                                                           GSA_PARAMETER_BAG_PARAMETER *param )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_PARAMMGR_GetSettingsCriterion"));
    switch(param->type)
    {
        case GSA_PARAM_TYPE_SEARCH_CONFIGURATION:
        {
/*          if(0U != (param->sources AND param_int_bag->search_setting.sources))*/
            {
                status = GSA_INT_PARAMMGR_CopyParam( param,
                                                     &(param_int_bag->search_setting),
                                                     GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM );
            }
        }
        break;

        case GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION:
        {
/*          if(0U != (param->sources AND param_int_bag->autocomplete_setting.sources))*/
            {
                status = GSA_INT_PARAMMGR_CopyParam( param,
                                                     &(param_int_bag->autocomplete_setting),
                                                     GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM );
            }
        }
        break;

        case GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST:
        {
/*          if(0U != (param->sources AND param_int_bag->source_target_list.sources))*/
            {
                status = GSA_INT_PARAMMGR_CopyParam( param,
                                                     &(param_int_bag->source_target_list),
                                                     GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM );
            }
        }
        break;

        default:
        {
            GSA_DBG_ERROR(("Unknown Settings requested. Type = %d", param->type));
            break;
        }
    }

    GSA_DBG_EXIT(status);
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagGetParameter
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
GSA_BASIC_STATUS GSA_PARAMMGR_ParameterBagGetParameter( GSA_PARAMETER_BAG param_bag,
                                                        GSA_PARAMETER_BAG_PARAMETER *param,
                                                        uint32_t num_of_params)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_INTERNAL_PARAMETER_BAG *l_param = NULL;
    int l_index;
    int error_count = 0;

    GSA_DBG_ENTER(("GSA_PARAMMGR_ParameterBagGetParameter"));
    GSA_DBG_INFO(("param_bag = 0x%X, requested num_of_params = %d", param_bag, num_of_params));

    l_param = GSA_PARAMMGR_INT_DecodeUniqueHandle(param_bag);

    if(NULL != l_param)
    {
        for(l_index = 0; l_index < (int)num_of_params; l_index++)
        {
            GSA_DBG_INFO(("para type =%d Source = 0X%x index=%d",param[l_index].type,param[l_index].sources,l_index));

            /* Just to make sure */
            param[l_index].validity = GSA_PARAMETER_INVALID;

            if( (param[l_index].type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                (param[l_index].type < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH))
            {
                status = GSA_PARAMMGR_GetSearchCriteria( l_param, &param[l_index]);

                if(GSA_STATUS_OK != status)
                {
                    /* Debug trace */
                    error_count++;
                    param[l_index].validity = GSA_PARAMETER_INVALID;
                }
            }
            else if( (param[l_index].type > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                     (param[l_index].type < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH))
            {
                if ((param[l_index].type == GSA_PARAM_TYPE_SEARCH_CONFIGURATION) ||
                    (param[l_index].type == GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION) ||
                    (param[l_index].type == GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST))
                {
                    status = GSA_PARAMMGR_GetSettingsCriterion( l_param, &param[l_index] );
                }
                else
                {
                    status = GSA_PARAMMGR_GetSearchCriteria( l_param, &param[l_index]);
                }

                if(GSA_STATUS_OK != status)
                {
                    /* Debug trace */
                    error_count++;
                    param[l_index].validity = GSA_PARAMETER_INVALID;
                }
            }
            else
            {
                GSA_DBG_ERROR(("Invalid para type..type =%d Index = %d",param[l_index].type,l_index));
            }
        }

        if(error_count == (int)num_of_params)
        { /* If no data is being returned */
            status = GSA_STATUS_NOT_OK;
        }
        else
        {
            status = GSA_STATUS_OK;
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}



/****************************************************************************
*
*  Function Name : GSA_PARAMMGR_GetSource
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
GSA_BASIC_STATUS GSA_PARAMMGR_GetSource( GSA_PARAMETER_BAG param_handle,
                                         uint32_t *source )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    GSA_SEARCH_SOURCE_MASK source_mask = 0x00U;
    GSA_INTERNAL_PARAMETER_BAG *l_int_parambag = NULL;

    l_int_parambag = GSA_PARAMMGR_INT_DecodeUniqueHandle(param_handle);
    if(NULL != l_int_parambag)
    {
        status = GSA_STATUS_OK;
        source_mask = (source_mask) OR (l_int_parambag->search_setting.sources);
        if(!source_mask)
        {
            source_mask = (source_mask) OR (l_int_parambag->autocomplete_setting.sources);
        }

        *source = source_mask;
    }
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_GetCriteriaCount
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_GetCriteriaCount( GSA_PARAMETER_BAG param_handle,
                                                GSA_SEARCH_SOURCE sources,
                                                uint32_t *num_of_criteria)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_INTERNAL_PARAMETER_BAG *l_int_parambag = NULL;
    GSA_PARAMMGR_PARAMETER_BLOCK  *l_param_block = NULL;
    int l_index;

    GSA_DBG_ENTER(("GSA_PARAMMGR_GetCriteriaCount"));
    GSA_DBG_INFO(("param_handle = 0x%X, sources = %d", param_handle, sources));

    l_int_parambag = GSA_PARAMMGR_INT_DecodeUniqueHandle(param_handle);
    if(NULL != l_int_parambag)
    {
        status = GSA_STATUS_OK;
        *num_of_criteria = 0U;

        l_param_block = l_int_parambag->search_param;
        while( NULL != l_param_block )
        {
            for(l_index = 0; l_index < l_param_block->count; l_index++)
            {
                if( 0U != (l_param_block->param[l_index].sources AND sources) )
                { /* If any sources bit is set. Atleast one */
                    (*num_of_criteria)++;
                }
            }
            l_param_block = l_param_block->next;
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_GetCriteriaTypesSourcesSet
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_GetCriteriaTypesSourcesSet( GSA_PARAMETER_BAG param_handle,
                                                          GSA_SEARCH_SOURCE_MASK source_mask,
                                                          GSA_PARAM_TYPE_AND_SOURCE *type_sources,
                                                          uint32_t *num_type_source )
{
    int l_index;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_INTERNAL_PARAMETER_BAG *l_int_bag = NULL;
    GSA_PARAMMGR_PARAMETER_BLOCK *l_param_block = NULL;
    uint32_t count = 0U;

    GSA_DBG_ENTER(("GSA_PARAMMGR_GetCriteriaTypesSourcesSet"));
    GSA_DBG_INFO(("param_handle = 0x%X, source_mask = %d", param_handle, source_mask));

    l_int_bag = GSA_PARAMMGR_INT_DecodeUniqueHandle(param_handle);
    if(NULL != l_int_bag)
    {
        status = GSA_STATUS_OK;
        l_param_block = l_int_bag->search_param;

        while(NULL != l_param_block)
        {
            for(l_index = 0; l_index < l_param_block->count; l_index++)
            {
                if( 0U != (l_param_block->param[l_index].sources AND source_mask) )
                { /* Given Sources should be a Subset of sources in l_param_block->param[index].sources */
                    if(count >= *num_type_source)
                    {
                        break;
                    }
                    type_sources[count].type = l_param_block->param[l_index].type;

                    /* Sources of stored parameter which are matching with requested parameter
                        sources should only be returned */
                    type_sources[count].source_mask = (l_param_block->param[l_index].sources & source_mask);
                    count++;
                }
            }
            if(count >= *num_type_source)
            {
                break;
            }
            l_param_block = l_param_block->next;
        }

        *num_type_source = count;
    }
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_CopyParamBag
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_CopyParamBag( GSA_PARAMETER_BAG *dest_param_bag,
                                            GSA_PARAMETER_BAG in_param_bag )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_INTERNAL_PARAMETER_BAG *l_int_parambag = NULL;
    GSA_PARAMBAG_TYPE parambag_type = GSA_PARAMBAG_TYPE_UNDEF;

    GSA_DBG_ENTER(("GSA_PARAMMGR_CopyParamBag"));

    parambag_type = GSA_PARAMMGR_GET_PBTYPE_FROM_PARAMBAG(in_param_bag);

    l_int_parambag = (GSA_INTERNAL_PARAMETER_BAG *)
                     GSA_PARAMMGR_INT_DecodeUniqueHandle(in_param_bag);

    GSA_DBG_INFO(("The param type is %d",parambag_type));

    if(NULL != l_int_parambag)
    {
        (void)GSA_PARAMMGR_SemLock();

        status = GSA_PARAMMGR_INT_CreateUniqueHandle( l_int_parambag,
                                                      dest_param_bag );
        if(GSA_STATUS_OK == status)
        {
            (l_int_parambag->reference_count)++;
            if((GSA_PARAMBAG_TYPE_UNDEF < parambag_type) && (GSA_PARAMBAG_TYPE_LAST_VALUE > parambag_type))
            {
                *dest_param_bag = GSA_PARAMMGR_SET_PBTYPE_IN_PARAMBAG (*dest_param_bag,(uint32_t)parambag_type);
            }
        }
        else
        {
            GSA_DBG_ERROR(("Create unique id failed. So Copy failed. status = %d", status ));
            status = GSA_STATUS_FAILED;
        }
        (void)GSA_PARAMMGR_SemUnlock();
    }
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagDestroy
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_ParameterBagDestroy(__IN__ GSA_PARAMETER_BAG param_bag)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_INTERNAL_PARAMETER_BAG *l_int_parambag = NULL;
    GSA_PARAMMGR_PARAMETER_BLOCK *l_param_block = NULL, *l_prev_block = NULL;
    int l_index=0;
    GSA_PARAMBAG_TYPE parambag_type = GSA_PARAMMGR_GET_PBTYPE_FROM_PARAMBAG(param_bag);

    GSA_DBG_ENTER(("GSA_PARAMMGR_ParameterBagDestroy"));
    GSA_DBG_INFO(("param_bag: 0x%X, parambag_type: %d",param_bag,parambag_type));


    l_int_parambag = (GSA_INTERNAL_PARAMETER_BAG *)GSA_PARAMMGR_INT_DecodeUniqueHandle(param_bag);

    if(NULL != l_int_parambag)
    {
        status = GSA_STATUS_OK;
        (void)GSA_PARAMMGR_SemLock();

        (l_int_parambag->reference_count)--;

        GSA_DBG_INFO(("Reference count = %d",l_int_parambag->reference_count));

        if( 0U == l_int_parambag->reference_count)
        { /* No references left to this param bag */

            if (l_int_parambag->search_setting.type == GSA_PARAM_TYPE_SEARCH_CONFIGURATION)
            {
                GSA_INT_PARAMMGR_DeleteParam(&l_int_parambag->search_setting);
            }
            if (l_int_parambag->autocomplete_setting.type == GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION)
            {
                GSA_INT_PARAMMGR_DeleteParam(&l_int_parambag->autocomplete_setting);
            }
            if (l_int_parambag->source_target_list.type == GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST)
            {
                GSA_INT_PARAMMGR_DeleteParam(&l_int_parambag->source_target_list);
            }

            l_param_block = l_int_parambag->search_param;
            while( NULL != l_param_block)
            {
                l_prev_block = l_param_block;
                l_param_block = l_param_block->next;

                for(l_index= 0; l_index < l_prev_block->count; l_index++)
                {
                    (void)GSA_INT_PARAMMGR_DeleteParam(&(l_prev_block->param[l_index]));
                }
                GSA_PORT_free(l_prev_block);
            }

            l_int_parambag->search_param = NULL;
            l_int_parambag->state        = GSA_FREE;
            GSA_PORT_free(l_int_parambag);

            if( ( parambag_type == GSA_PARAMBAG_TYPE_REQUEST ) && ( f_gsa_num_request_parambag > 0 ) )
            {
                f_gsa_num_request_parambag--;
            }
        }
        else
        {
            GSA_DBG_INFO(("param_bag: 0x%x, Reference count = %d,",param_bag, l_int_parambag->reference_count));
        }

        status = GSA_PARAMMGR_INT_DestroyUniqueHandle(param_bag);

        if(GSA_STATUS_OK != status)
        {
            GSA_DBG_ERROR(("Destroy Unique Handle failed"));
        }
        else
        {

            status = GSA_INT_PARAMMGR_DLIST_Destroy();

            if(GSA_STATUS_OK != status)
            {
            GSA_DBG_ERROR(("Dlist Destroy failed. status: 0x%x", status));
            }
        }
        (void)GSA_PARAMMGR_SemUnlock();
    }
    else
    {
        GSA_DBG_ERROR(("Invalid params..."));
    }
    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PARAMMGR_INT_CreateUniqueHandle
*
******************************************************************************/
/*!
*  \brief                       Function to create unique handle.
*
*                                 unique handle  generated is a as follows:
*                                            bit 0 to 27 : parambag handle
*                                            bit 28 to 30 : is left empty to store parambag type.
*                                            bit 31 : unused.
*
*  \param[in]               real handle.
*  \param[out]             unique handle.
*  \return                     status returned is one of the following.
*  \return #GSA_STATUS_OK  on successful execution.
*  \return #GSA_STATUS_INVALID_PARAM if an invalid params is provided.
*  \return #GSA_STATUS_OUT_OF_MEMORY : Unable to allocate memory.
*
******************************************************************************/

static GSA_BASIC_STATUS GSA_PARAMMGR_INT_CreateUniqueHandle ( __IN__ void      *real_handle,
                                                              __OUT__ uint32_t *unique_handle )
{
	#ifdef ENABLE_LP64_SUPPORT
	static uintptr_t                 unique_num  =   0U;
	#else
	static uint32_t                 unique_num  =   0U;
	#endif
    GSA_BASIC_STATUS                status      =   GSA_STATUS_INVALID_PARAM;
    SYSTEMUTIL_DLIST_ListNode_t     lnode       =   SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_PARAMMGR_UNIQUE_HANDLE      *p_parammgr_handle =   NULL;

    GSA_DBG_ENTER(("GSA_PARAMMGR_INT_CreateUniqueHandle"));

    GSA_DBG_INFO(("real_handle: 0x%x",real_handle));

    if( (NULL != unique_handle) && (NULL != real_handle) )
    {
        p_parammgr_handle  =   GSA_PORT_malloc(sizeof(GSA_PARAMMGR_UNIQUE_HANDLE));

        if(NULL == p_parammgr_handle)
        {
            GSA_DBG_ERROR(("Failed to allocate memory .."));
            status = GSA_STATUS_OUT_OF_MEMORY;
        }
        else
        {
            GSA_DBG_INFO(("Initialize"));
            GSA_PORT_memset(  (void*)p_parammgr_handle,  0,  (uint32_t)sizeof(GSA_PARAMMGR_UNIQUE_HANDLE));
            p_parammgr_handle->state= GSA_FREE;
            p_parammgr_handle->unique_handle= 0;
            p_parammgr_handle->real_handle= NULL;


			#ifdef ENABLE_LP64_SUPPORT
			unique_num   = (uintptr_t) p_parammgr_handle;
			#else
			unique_num   = (uint32_t) p_parammgr_handle;
			#endif
            *unique_handle   =   GSA_PARAMMGR_GET_UNIQUE_HANDLE (unique_num) ;

            p_parammgr_handle->state   = GSA_ALLOCATED;
            p_parammgr_handle->real_handle  = real_handle;
            p_parammgr_handle->unique_handle  = *unique_handle;

            status = GSA_STATUS_OK;

            GSA_DBG_INFO(("state: %lu, real_handle: 0x%x, unique_handle: 0x%x",p_parammgr_handle->state, real_handle, *unique_handle));

            if ( SYSTEMUTIL_DLIST_NodeCreate((SYSTEMUTIL_DLIST_ListNode_t *)&lnode, GSA_INT_Get_Context(), (void*) p_parammgr_handle) !=  SYSTEMUTIL_STATUS_OK )
            {

                GSA_PORT_free((GSA_PARAMMGR_UNIQUE_HANDLE *)p_parammgr_handle);

                status = GSA_STATUS_NOT_OK;
                GSA_DBG_ERROR(("Node Creation failed."));

            }
            else if( SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t)parammgr_handle_dlist, lnode) !=  SYSTEMUTIL_STATUS_OK )
            {
                (void)SYSTEMUTIL_DLIST_NodeDestroy(lnode);
                GSA_PORT_free((GSA_PARAMMGR_UNIQUE_HANDLE *)p_parammgr_handle);

                status = GSA_STATUS_NOT_OK;
                GSA_DBG_ERROR(("Dlist Append failed."));
            }
            else
            {
                GSA_DBG_INFO(("Dlist create & append complete."));
            }

#ifdef __DEBUG__
        GSA_PARAMMGR_INT_Print_Dlist();
#endif
        }
    }
    else
    {

        GSA_DBG_ERROR(("Invalid params"));
        status = GSA_STATUS_INVALID_PARAM;

    }

    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_DecodeUniqueHandle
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

static void* GSA_PARAMMGR_INT_DecodeUniqueHandle ( __IN__ uint32_t unique_handle )
{
    void *ret_handle = NULL;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_PARAMMGR_UNIQUE_HANDLE              *nodeData=NULL;

    GSA_DBG_ENTER(("GSA_PARAMMGR_INT_DecodeUniqueHandle"));

    /*  GSA_DBG_INFO(("unique_handle: 0x%x",unique_handle)); */

    (void)GSA_PARAMMGR_SemLock();

    if(unique_handle != GSA_INVALID_HANDLE)
    {
        lnode = SYSTEMUTIL_DLIST_First((SYSTEMUTIL_DLIST_List_t)parammgr_handle_dlist);

        while(lnode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {

            nodeData = (GSA_PARAMMGR_UNIQUE_HANDLE*) SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)lnode);

            if( (nodeData->state  ==  GSA_ALLOCATED)  &&  ( GSA_PARAMMGR_GET_UNIQUE_HANDLE(nodeData->unique_handle)  ==  GSA_PARAMMGR_GET_UNIQUE_HANDLE (unique_handle) ) )
            {
                ret_handle = nodeData->real_handle;
                break;
            }

            lnode = SYSTEMUTIL_DLIST_Next((SYSTEMUTIL_DLIST_List_t)parammgr_handle_dlist, lnode);
        }
    }

    (void)GSA_PARAMMGR_SemUnlock();

    /*  GSA_DBG_INFO(("ret_handle: 0x%X", ret_handle)); */
    GSA_DBG_EXIT(ret_handle);

    return ret_handle;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_DestroyUniqueHandle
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
static GSA_BASIC_STATUS GSA_PARAMMGR_INT_DestroyUniqueHandle ( __IN__ uint32_t unique_handle )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_PARAMMGR_UNIQUE_HANDLE              *nodeData;
    uint32_t count=0;
    SYSTEM_STATUS sys_status=SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    GSA_DBG_ENTER(("GSA_PARAMMGR_INT_DestroyUniqueHandle"));
    GSA_DBG_INFO(("unique_handle going to destroy=0X%X",unique_handle));

    lnode = SYSTEMUTIL_DLIST_First((SYSTEMUTIL_DLIST_List_t)parammgr_handle_dlist);

    while(lnode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        nodeData = (GSA_PARAMMGR_UNIQUE_HANDLE*) SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)lnode);
        GSA_DBG_INFO(("nodeData->state: %d, nodeData->unique_handle: 0x%X, unique_handle: 0x%X", nodeData->state, GSA_PARAMMGR_GET_UNIQUE_HANDLE(nodeData->unique_handle ),GSA_PARAMMGR_GET_UNIQUE_HANDLE(unique_handle)));

        if( (nodeData->state == GSA_ALLOCATED) && (GSA_PARAMMGR_GET_UNIQUE_HANDLE(nodeData->unique_handle) == GSA_PARAMMGR_GET_UNIQUE_HANDLE(unique_handle)) )
        {
            GSA_DBG_INFO(("Going to free unique handle : 0X%X",unique_handle));

            sys_status =SYSTEMUTIL_DLIST_Remove((SYSTEMUTIL_DLIST_List_t)parammgr_handle_dlist, (SYSTEMUTIL_DLIST_ListNode_t)lnode);

            if(SYSTEMUTIL_STATUS_OK == sys_status)
            {

                sys_status = SYSTEMUTIL_DLIST_NodeDestroy((SYSTEMUTIL_DLIST_ListNode_t)lnode);

                SYSTEMUTIL_DLIST_Count( (SYSTEMUTIL_DLIST_List_t) parammgr_handle_dlist, (SYSTEMUTIL_DLIST_Count_t *)&count);

                if(SYSTEMUTIL_STATUS_OK == sys_status)
                {
                    status = GSA_STATUS_OK;
                    GSA_DBG_INFO(("SYSTEMUTIL_DLIST_NodeDestroy done. status: 0x%x, nodecount: 0x%x" ,status, count ));

                }
                else
                {
                    status = GSA_STATUS_FAILED;
                    GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed. sys_status: 0x%x, status: 0x%x,nodecount: 0x%x",sys_status, status, count ));
                }

            }
            else
            {
                status = GSA_STATUS_FAILED;
                SYSTEMUTIL_DLIST_Count( (SYSTEMUTIL_DLIST_List_t) parammgr_handle_dlist,(SYSTEMUTIL_DLIST_Count_t *)&count);
                GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Remove failed. sys_status: 0x%x, status: 0x%x, nodecount: 0x%x",sys_status, status, count ));


            }

            if( status  ==  GSA_STATUS_OK )
            {

                GSA_PORT_memset( (void*)nodeData, 0, (uint32_t)sizeof(GSA_PARAMMGR_UNIQUE_HANDLE));
                GSA_PORT_free((GSA_PARAMMGR_UNIQUE_HANDLE*)nodeData);

            }

#ifdef __DEBUG__
                GSA_PARAMMGR_INT_Print_Dlist();
#endif

            break;

        }
        else
        {

            GSA_DBG_INFO(("Can't decode handle. MSG:: %s",( GSA_ALLOCATED == nodeData->state ) ? "Id verify mismatch" : "Unallocated handle or freed handle" ));

        }

        lnode = SYSTEMUTIL_DLIST_Next((SYSTEMUTIL_DLIST_List_t)parammgr_handle_dlist, lnode);
    }

    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_CreateSyncSem
*  Description   : To initialise the mutex.
*
*  Parameters    : none
*  Returns       : GSA_STATUS_OK            - if success
*                  GSA_STATUS_NOT_OK        - if fails
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_CreateSyncSem( void )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    status = GSA_PORT_CreateSyncSem(&f_gsa_parammgr_sem);

    return status;
}

/********************************************************************************/

/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_DestroySyncSem
*  Description   : To destroy the mutex created.
*
*  Parameters    : none
*  Returns       : GSA_STATUS_OK            - if success
*                  GSA_STATUS_NOT_OK        - if fails
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_DestroySyncSem( void )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    status = GSA_PORT_DestroySyncSem(&f_gsa_parammgr_sem);

    return status;
}


/********************************************************************************/

/****************************************************************************
*
*  Function Name : GSA_PARAMMGR_SemLock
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
static GSA_BASIC_STATUS GSA_PARAMMGR_SemLock(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status;

    GSA_DBG_ENTER(("GSA_PARAMMGR_SemLock"));
    sys_status = SYSTEMUTIL_THR_MutexLock(&f_gsa_parammgr_sem);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        GSA_DBG_ERROR(("Pending on f_gsa_pluginmgr_sem returned sys_status = 0x%X\n", sys_status));
        status = GSA_STATUS_NOT_OK;
    }
    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PARAMMGR_SemUnlock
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
static GSA_BASIC_STATUS GSA_PARAMMGR_SemUnlock(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status;

    GSA_DBG_ENTER(("GSA_PARAMMGR_SemUnlock"));
    sys_status = SYSTEMUTIL_THR_MutexUnlock(&f_gsa_parammgr_sem);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        GSA_DBG_ERROR(("Pending on f_gsa_pluginmgr_sem returned error\n"));
        status = GSA_STATUS_NOT_OK;
    }
    GSA_DBG_EXIT(status);
    return status;
}

static GSA_BASIC_STATUS GSA_PARAMMGR_DeleteLocator(GSA_LOCATOR *locator)
{
    GSA_BASIC_STATUS    status = GSA_STATUS_OK;
    SYSTEM_STATUS       sys_status;

    GSA_DBG_ENTER(("GSA_PARAMMGR_DeleteLocator"));

    if(locator != NULL)
    {
        /*Check the type of locator*/
        if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == locator->type)
        {
            if((SYSTEMLOCATOR_ILLEGAL_HANDLE != locator->locator.locator_handle) &&
               (SYSTEMLOCATOR_NULL_HANDLE != locator->locator.locator_handle))
            {
                sys_status = SYSTEMLOCATOR_Delete(locator->locator.locator_handle);
                if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
                    status = GSA_STATUS_FAILED;
                }
            }
            else
            {
                GSA_DBG_ERROR(("SYSTEMLOCATR handle is ILLEGAL or NULL handle"));
            }
        }
        else if((GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR == locator->type) ||
                (GSA_LOCATOR_TYPE_DVB_REF == locator->type) ||
                (GSA_LOCATOR_TYPE_SERVICE_REF == locator->type))
        {
             GSA_PORT_free(locator->locator.aggr_id.pData);
             locator->locator.aggr_id.data_len = 0U;
        }
        else if(GSA_LOCATOR_TYPE_DLNA_OBJECT == locator->type)
        {
            GSA_DLNA_OBJECT_LOCATOR* pDlna_locator = (GSA_DLNA_OBJECT_LOCATOR*)locator->locator.aggr_id.pData;
            if(pDlna_locator != NULL)
            {
                (void)GSA_INT_StringFree(&pDlna_locator->object_id,
                                            GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                (void)GSA_INT_StringFree(&pDlna_locator->server_udn,
                                            GSA_UTIL_STRING_TYPE_API_RESULT_STR);
                GSA_PORT_free(pDlna_locator);
                locator->locator.aggr_id.data_len = 0U;
            }
        }
        else
        {
            /*Nothing to do*/
        }
    }
    else
    {
        GSA_DBG_ERROR(("Invalid Params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyContentIdentifiers
*
******************************************************************************/
/*!
*  \brief       This function will copies the content identifiers to destination pointer.
*               If the option is ALLOCATE_MEM , then it will allocate a memory and
*               copy. If the option is DONT_ALLOCATE_MEM, then it will assign the
*               source pointer memory to destination pointer.
*
*  \param[in]   src - Source pointer
*
*  \param[in]   option - it will tell,DO ALLOCATE_MEM or DONT_ALLOCATE_MEM
*
*  \param[out]  dest - fill the data from src pointer
*
*  \return
*               GSA_STATUS_OK - if it is success
*               GSA_STATUS_OUT_OF_MEMORY - failed to allocate memory
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*               GSA_STATUS_FAILED        - if it is failed
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyContentIdentifiers( GSA_CONTENT_IDENTIFIER_LIST *dest,
                                                                const GSA_CONTENT_IDENTIFIER_LIST *src,
                                                                GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t id_index = 0U;
    uint32_t num_valid_instances = 0U;
    uint16_t  src_length = 0U;
    uint8_t   *src_string = NULL;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyContentIdentifiers"));

    if((NULL == src) || (NULL == dest) ||
       (0U == src->nb_identifiers) ||
       (NULL == src->content_identifier))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM == option)
    {
        /* Since the option is 'Dont allocate memory', the src pointer is
         * directly assigned to destination pointer. Care must be taken by the
         * caller and caller should not free this pointer after usage.
         */
        dest->content_identifier = src->content_identifier;
        /* assigned no.of content identifiers to desc..*/
        dest->nb_identifiers = src->nb_identifiers;
    }
    else if(NULL == (dest->content_identifier = (GSA_PLAIN_STRING *)
                                GSA_PORT_malloc(sizeof(GSA_PLAIN_STRING) * src->nb_identifiers)))
    {
        GSA_DBG_ERROR(("Failed to allocate memmory size :%lu",sizeof(GSA_PLAIN_STRING) * dest->nb_identifiers));
        status = GSA_STATUS_OUT_OF_MEMORY;
    }
    else
    {
        memset(dest->content_identifier, 0x0U, (sizeof(GSA_PLAIN_STRING) * src->nb_identifiers));

        for(id_index = 0U; id_index < src->nb_identifiers; ++id_index)
        {
            if ((NULL != src->content_identifier[id_index].pString) &&
                (0U != src->content_identifier[id_index].string_len))
            {
                src_string = src->content_identifier[id_index].pString;
                src_length = src->content_identifier[id_index].string_len;

                dest->content_identifier[num_valid_instances].pString =(uint8_t*)GSA_PORT_malloc(sizeof(uint8_t)*(src_length + 1));

                if(NULL != dest->content_identifier[num_valid_instances].pString)
                {
                    memset(dest->content_identifier[num_valid_instances].pString, 0x0, (src_length + 1));

                    memcpy(dest->content_identifier[num_valid_instances].pString, src_string, src_length);
                    dest->content_identifier[num_valid_instances].string_len = src_length;
                    /* increment the value of num_valid_instances */
                    ++num_valid_instances;
                }
                else
                {
                    GSA_DBG_ERROR(("GSA malloc failed.len:%d",src_length + 1));
                    /* mark status flag as failed */
                    status = GSA_STATUS_FAILED;
                    /* assign max value to id_index to quit loop due to malloc failed */
                    id_index = src->nb_identifiers;
                }
            }
            else
            {
                GSA_DBG_INFO(("content identifier is INVALID id_index %u", id_index));
            }
        }

        /* Assinged the valid no.of.content instances */
        dest->nb_identifiers = num_valid_instances;

        if(GSA_STATUS_OK != status)
        {
            GSA_DBG_ERROR(("copy Content identifier failed status:%d",
                            status));
            (void)GSA_INT_PARAMMGR_DeleteContentIdentifiers(dest);
        }
    }

    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DeleteContentIdentifiers
*
******************************************************************************/
/*!
*  \brief       This function will free all allocated memory for
*               list of content identifiers
*
*  \param[in]   content_identifier_list - reference will point list of content identifiers and
*                                           and number of identifiers
*  \return
*               GSA_STATUS_OK            - if it is success
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteContentIdentifiers( GSA_CONTENT_IDENTIFIER_LIST *content_identifier_list )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t id_index = 0U;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DeleteContentIdentifiers"));

    if((NULL == content_identifier_list) ||
       (NULL == content_identifier_list->content_identifier))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else if(0U == content_identifier_list->nb_identifiers)
    {
        GSA_PORT_free(content_identifier_list->content_identifier);
        content_identifier_list->content_identifier = NULL;
    }
    else
    {
        /* free all already copied plain strings */
        for(id_index = 0U; id_index < content_identifier_list->nb_identifiers; ++id_index)
        {
            if(NULL != content_identifier_list->content_identifier[id_index].pString)
            {
                GSA_PORT_free(content_identifier_list->content_identifier[id_index].pString);
                content_identifier_list->content_identifier[id_index].pString = NULL;
                content_identifier_list->content_identifier[id_index].string_len = 0U;
            }
            else
            {
                GSA_DBG_ERROR(("invalid String id_index %u", id_index));
            }
        }

        /* free the allocated memory incase of failure */
        GSA_PORT_free(content_identifier_list->content_identifier);
        content_identifier_list->content_identifier = NULL;
        content_identifier_list->nb_identifiers = 0U;
    }

    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyClassificationKeyList
*
******************************************************************************/
/*!
*  \brief       This function copies the list of classification keys to the
*               destination pointer.
*               If the option is ALLOCATE_MEM , then it will allocate a memory and
*               copy. If the option is DONT_ALLOCATE_MEM, then it will assign the
*               source pointer memory to destination pointer.
*
*  \param[in]   src - Source pointer
*
*  \param[in]
*           option - it will tell,DO ALLOCATE_MEM or DONT_ALLOCATE_MEM
*
*  \param[out]  dest - fill the data from src pointer
*
*  \return
*               GSA_STATUS_OK - if it is success
*               GSA_STATUS_OUT_OF_MEMORY - failed to allocate memory
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyClassificationKeyList (GSA_CLASSIFICATION_KEY_LIST *dest,
                                                                             const GSA_CLASSIFICATION_KEY_LIST *src,
                                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    uint32_t l_index = 0U;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyClassificationKeyList"));

    if((NULL == src) || (NULL == dest) ||
       (0U == src->num_of_classification_keys) ||
       (NULL == src->classification_key_list))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM == option)
    {
        /* Since the option is 'Dont allocate memory', the src pointer is
         * directly assigned to destination pointer. Care must be taken by the
         * caller and caller should not free this pointer after usage.
         */
        dest->classification_key_list = src->classification_key_list;
        /* Assigned no. of classification keys to dest. */
        dest->num_of_classification_keys = src->num_of_classification_keys;
        status = GSA_STATUS_OK;
    }
    else
    {
        dest->num_of_classification_keys = 0U;
        dest->classification_key_list    = NULL;

        if(NULL == (dest->classification_key_list = (GSA_STRING_DATA *)
                                        GSA_PORT_malloc(sizeof(GSA_STRING_DATA) * src->num_of_classification_keys)))
        {
            GSA_DBG_ERROR(("ERROR: Failed to allocate memmory size :%lu",
                        sizeof(GSA_STRING_DATA) * src->num_of_classification_keys));
            status = GSA_STATUS_OUT_OF_MEMORY;
        }
        else
        {
            memset(dest->classification_key_list, 0x0U, (sizeof(GSA_STRING_DATA) * src->num_of_classification_keys));

            for(l_index = 0; l_index < src->num_of_classification_keys; l_index++)
            {
                status = GSA_INT_StringCopy( (void*)&(dest->classification_key_list[l_index]),
                                    GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                    (void*)&(src->classification_key_list[l_index]),
                                    GSA_UTIL_STRING_TYPE_API_CRI_STR );

                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("copy classification_key_list failed at index %d, status:%d",
                                    l_index, status));
                    break;
                }
            }

            if(GSA_STATUS_OK == status)
            {
                dest->num_of_classification_keys = src->num_of_classification_keys;
            }
            else
            {
                GSA_DBG_ERROR(("Copy classification_key_list failed... Freeing the memory "));
                (void)GSA_INT_PARAMMGR_DeleteClassificationKeyList(dest);
            }
        }
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DeleteClassificationKeyList
*
******************************************************************************/
/*!
*  \brief       This function will free all the memory allocated for the
*               list of classification keys.
*
*  \param[in]   classification_keys - reference will point to the list of
*                                     classification keys.
*  \return
*               GSA_STATUS_OK            - if it is success
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteClassificationKeyList( GSA_CLASSIFICATION_KEY_LIST *classification_keys )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t id_index = 0U;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DeleteClassificationKeyList"));

    if((NULL == classification_keys) ||
       (NULL == classification_keys->classification_key_list))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else if(0U == classification_keys->num_of_classification_keys)
    {
        GSA_PORT_free(classification_keys->classification_key_list);
        classification_keys->classification_key_list = NULL;
    }
    else
    {
        /* free all already copied system string's handles. */
        for(id_index = 0U; id_index < classification_keys->num_of_classification_keys; ++id_index)
        {
            (void)GSA_INT_StringFree((void *)&(classification_keys->classification_key_list[id_index]),
                                            GSA_UTIL_STRING_TYPE_API_CRI_STR);
        }

        /* free the allocated memory incase of failure */
        GSA_PORT_free(classification_keys->classification_key_list);
        classification_keys->classification_key_list = NULL;
        classification_keys->num_of_classification_keys= 0U;
    }

    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyServiceIDList
*
******************************************************************************/
/*!
*  \brief       This function copies the list of service ID's of the catch up content to the
 *               destination pointer.
*                If the option is ALLOCATE_MEM , then it will allocate a memory and
*                copy. If the option is DONT_ALLOCATE_MEM, then it will assign the
*                source pointer memory to destination pointer.
*
*  \param[in] src - Source pointer
*
*  \param[in] option - It will tell,DO ALLOCATE_MEM or DONT_ALLOCATE_MEM
*
*  \param[out] dest - Fill the data from src pointer
*
*  \return
*               GSA_STATUS_OK - if it is success
*               GSA_STATUS_OUT_OF_MEMORY - failed to allocate memory
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyServiceIDList (GSA_SERVICE_ID_LOCATOR_LIST *dest,
                                                                           const GSA_SERVICE_ID_LOCATOR_LIST *src,
                                                                           GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    uint32_t l_index = 0U;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyServiceIDList"));

    if((NULL == src) || (NULL == dest) || (0U == src->num_service_ids) || (NULL == src->service_id_list))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM == option)
    {
         /* Since the option is 'Dont allocate memory', the src pointer is  directly assigned to destination pointer.
                   Care must be taken by the caller and caller should not free this pointer after usage.
             */
        dest->service_id_list = src->service_id_list;
        dest->num_service_ids = src->num_service_ids;
        status = GSA_STATUS_OK;
    }
    else
    {
        dest->num_service_ids = 0U;
        dest->service_id_list = NULL;

        if(NULL == (dest->service_id_list = (GSA_LOCATOR *) GSA_PORT_malloc(sizeof(GSA_LOCATOR) * src->num_service_ids)))
        {
            GSA_DBG_ERROR(("Failed to allocate memmory size :%lu", sizeof(GSA_LOCATOR) * src->num_service_ids));
            status = GSA_STATUS_OUT_OF_MEMORY;
        }
        else
        {
            memset(dest->service_id_list, 0x0U, (sizeof(GSA_LOCATOR) * src->num_service_ids));

            for(l_index = 0; l_index < src->num_service_ids; l_index++)
            {
                status = GSA_INT_PARAMMGR_CopyLocator((GSA_LOCATOR*)&(dest->service_id_list[l_index]),
                                                      (GSA_LOCATOR*)&(src->service_id_list[l_index]),
                                                      option);
                if(GSA_STATUS_OK != status)
                {
                    break;
                }
                else
                {
                    dest->num_service_ids++;
                }
            }

            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("Copy service id list failed... Freeing the memory "));
                (void)GSA_INT_PARAMMGR_DeleteServiceIDList(dest);
            }
        }
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DeleteServiceIDList
*
******************************************************************************/
/*!
*  \brief        This function will free all the memory allocated for the
*                 list of service ID's of the VOD Catch-up content.
*
*  \param[in] service_id_list - reference will point to the list of
*                                       service ID's.
*  \return
*               GSA_STATUS_OK                   - if it is success
*               GSA_STATUS_FAILED             - if the SYSTEMLOCATOR_Delete fails.
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteServiceIDList( GSA_SERVICE_ID_LOCATOR_LIST *service_id_locator_list )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t id_index = 0U;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DeleteServiceIDList"));

    if((NULL == service_id_locator_list) ||
       (NULL == service_id_locator_list->service_id_list))
    {
        GSA_DBG_ERROR(("Invalid Parameters..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        for(id_index = 0U; id_index < service_id_locator_list->num_service_ids; ++id_index)
        {
            status = GSA_PARAMMGR_DeleteLocator((GSA_LOCATOR *)&(service_id_locator_list->service_id_list[id_index]));
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("SYSTEMLOCATOR_Delete failed"));
            }
        }

        /* free the allocated memory */
        GSA_PORT_free(service_id_locator_list->service_id_list);
        service_id_locator_list->service_id_list = NULL;
        service_id_locator_list->num_service_ids = 0U;
    }

    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DeleteSourceTargetList
*
******************************************************************************/
/*!
*  \brief       This function will free all the memory allocated for the
*               list of source targets.
*
*  \param[in]   source_target_list - reference will point to the list of
*                                     source targets.
*  \return
*               GSA_STATUS_OK            - if it is success
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteSourceTargetList(
                                GSA_SEARCH_SOURCE_TARGET_LIST *source_target_list)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DeleteSourceTargetList"));

    if((NULL == source_target_list) ||
       (NULL == source_target_list->search_source_target_list))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        GSA_PORT_free(source_target_list->search_source_target_list);
        source_target_list->search_source_target_list = NULL;
        source_target_list->nb_values = 0U;
    }

    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyAssetMediaURLSettings
*
******************************************************************************/
/*!
*  \brief       This function copies the list of url's associated with a media object to the
*                destination pointer.
*                If the option is ALLOCATE_MEM , then it will allocate a memory and
*                copy. If the option is DONT_ALLOCATE_MEM, then it will assign the
*                source pointer memory to destination pointer.
*
*  \param[in]   src - Source pointer
*
*  \param[in]
*           option - It will tell,DO ALLOCATE_MEM or DONT_ALLOCATE_MEM
*
*  \param[out]  dest - Fill the data from src pointer
*
*  \return
*               GSA_STATUS_OK            - if it is success
*               GSA_STATUS_OUT_OF_MEMORY - Not able to allocate memory
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyAssetMediaURLSettings (GSA_ASSET_MEDIA_URL_INFO_LIST *dest,
                                                                                     const GSA_ASSET_MEDIA_URL_INFO_LIST *src,
                                                                                     GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyAssetMediaURLSettings"));

    if((NULL != src) && (NULL != dest) && (0U != src->num_urls) && (NULL != src->asset_media_info))
    {
        dest->num_urls = 0U;
        dest->asset_media_info = NULL;

        if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option)
        {
            if(NULL == (dest->asset_media_info = (GSA_ASSET_MEDIA_URL_INFO *)GSA_PORT_malloc(sizeof(GSA_ASSET_MEDIA_URL_INFO) * src->num_urls)))
            {
                GSA_DBG_ERROR(("ERROR: Failed to allocate memmory size :%lu", sizeof(GSA_ASSET_MEDIA_URL_INFO) * src->num_urls));
                status = GSA_STATUS_OUT_OF_MEMORY;
            }
            else
            {
                memset(dest->asset_media_info, 0x0U, (sizeof(GSA_ASSET_MEDIA_URL_INFO) * src->num_urls));

                for(l_index = 0; l_index < src->num_urls; l_index++)
                {
                    status = GSA_INT_StringCopy( (void*)&(dest->asset_media_info[l_index].url),
                                        GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                        (void*)&(src->asset_media_info[l_index].url),
                                        GSA_UTIL_STRING_TYPE_API_CRI_STR );
                    if(GSA_STATUS_OK != status)
                    {
                        GSA_DBG_ERROR(("copy asset_media_info failed at index %d, status:%d", l_index, status));
                        status = GSA_STATUS_NOT_OK;
                        break;
                    }
                    else
                    {
                        dest->num_urls++;
                        dest->asset_media_info[l_index].url_type = src->asset_media_info[l_index].url_type;
                    }
                }

                if(GSA_STATUS_OK != status)
                {
                    (void)GSA_INT_PARAMMGR_DeleteAssetMediaInfoList(dest);
                }
            }
        }
        else
        {
            /* Since the option is 'Dont allocate memory', the src pointer is
                     * directly assigned to destination pointer. Care must be taken by the
                     * caller and caller should not free this pointer after usage.
                     */
            dest->asset_media_info = src->asset_media_info;
            /* Assigned no. of urls to dest. */
            dest->num_urls = src->num_urls;
        }
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }
    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DeleteAssetMediaInfoList
*
******************************************************************************/
/*!
*  \brief       This function will free all the memory allocated for the
*                list of url's.
*
*  \param[in]   asset_media_info_url - reference will point to the list of
*                                                  asset media url's.
*  \return
*               GSA_STATUS_OK            - if it is success
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteAssetMediaInfoList( GSA_ASSET_MEDIA_URL_INFO_LIST *asset_media_info_url )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t id_index = 0U;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DeleteAssetMediaInfoList"));

    if((NULL == asset_media_info_url) ||
       (NULL == asset_media_info_url->asset_media_info))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        if(0U != asset_media_info_url->num_urls)
        {
            /* free all already copied system string's handles. */
            for(id_index = 0U; id_index < asset_media_info_url->num_urls; ++id_index)
            {
                (void)GSA_INT_StringFree((void *)&(asset_media_info_url->asset_media_info[id_index].url),
                                                GSA_UTIL_STRING_TYPE_API_CRI_STR);
            }

            /* free the allocated memory incase of failure */
            GSA_PORT_free(asset_media_info_url->asset_media_info);
            asset_media_info_url->asset_media_info = NULL;
            asset_media_info_url->num_urls= 0U;
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}



/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopySearchStringInfo
*
******************************************************************************/
/*!
*  \brief       This function copies the search string and the string field to the destination pointer.
 *               If the option is ALLOCATE_MEM , then it will allocate a memory and
*                copy. If the option is DONT_ALLOCATE_MEM, then it will assign the
*                source pointer memory to destination pointer.
*
*  \param[in]   src - Source pointer
*
*  \param[in]
*           option - it will tell,DO ALLOCATE_MEM or DONT_ALLOCATE_MEM
*
*  \param[out]  dest - fill the data from src pointer
*
*  \return
*               GSA_STATUS_OK - if it is success
*               GSA_STATUS_OUT_OF_MEMORY - failed to allocate memory
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopySearchStringInfo (GSA_SEARCH_STRING_INFO *dest,
                                                                                    const GSA_SEARCH_STRING_INFO *src,
                                                                                    GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopySearchStringInfo"));

    if((NULL == src) || (NULL == dest) || (0U == src->string_fields))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else if((GSA_STATUS_OK != GSA_INT_VerifyString(&(src->search_string))))
    {
        GSA_DBG_ERROR(("GSA_INT_VerifyString failed"));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM == option)
    {
        dest->string_fields   = 0U;

        /* Since the option is 'Dont allocate memory', the src pointer is directly assigned to destination pointer. Care must be taken by the
               caller and caller should not free this pointer after usage. */
        dest->search_string.string_type = src->search_string.string_type;

        if (src->search_string.string_type == GSA_STRING_TYPE_PLAIN_STRING)
        {
            if (src->search_string.string.plain_string.pString != NULL)
            {
                dest->search_string.string.plain_string.pString = src->search_string.string.plain_string.pString;
                dest->search_string.string.plain_string.string_len = src->search_string.string.plain_string.string_len;
                dest->string_fields   = src->string_fields;
            }
        }
        else if (src->search_string.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
        {
            /* Directly, set the system string handle in the destination */
            dest->search_string.string.system_string = src->search_string.string.system_string;
            dest->string_fields   = src->string_fields;
        }
        else
        {
            GSA_DBG_INFO(("Invalid string type being passed: %d",
                            src->search_string.string_type));
            status = GSA_STATUS_NOT_OK;
        }
    }
    else
    {
        status = GSA_INT_StringCopy(&(dest->search_string),
                            GSA_UTIL_STRING_TYPE_API_CRI_STR,
                            (void*)&(src->search_string),
                            GSA_UTIL_STRING_TYPE_API_CRI_STR);
        if(GSA_STATUS_OK != status)
        {
            GSA_DBG_ERROR(("StringCopy failed..."));
        }
        else
        {
            dest->string_fields = src->string_fields;
        }
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyARRParameterList
*
******************************************************************************/
/*!
*  \brief       This function copies the ARR filter list to the destination pointer. If the option is ALLOCATE_MEM ,
*                 then it will allocate a memory and copy. If the option is DONT_ALLOCATE_MEM, then it will assign
*                 the source pointer memory to destination pointer.
*
*  \param[in] src - Source pointer
*
*  \param[in] option - it will tell,DO ALLOCATE_MEM or DONT_ALLOCATE_MEM
*
*  \param[out]  dest - fill the data from src pointer
*
*  \return
*               GSA_STATUS_OK - if it is success
*               GSA_STATUS_OUT_OF_MEMORY - failed to allocate memory
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyARRParameterList (GSA_ARR_PARAMETER_LIST *dest,
                                                                             const GSA_ARR_PARAMETER_LIST *src,
                                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyARRParameterList"));

    if((NULL == src) || (NULL == dest) || (0U == src->num_filter_parameters) || (NULL == src->arr_filter_parameter))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM == option)
    {
        /* Since the option is 'Dont allocate memory', the src pointer is directly assigned to destination pointer. Care must be taken by the
               caller and caller should not free this pointer after usage. */

        dest->arr_filter_parameter = src->arr_filter_parameter;
        /* Assigned no. of filter parameters set to dest. */
        dest->num_filter_parameters = src->num_filter_parameters;
    }
    else
    {
        dest->num_filter_parameters = 0U;
        if(NULL == (dest->arr_filter_parameter = (GSA_ARR_PARAMETER *)GSA_PORT_malloc(sizeof(GSA_ARR_PARAMETER) * src->num_filter_parameters)))
        {
            GSA_DBG_ERROR(("ERROR: Failed to allocate memory size :%lu", sizeof(GSA_ARR_PARAMETER) * src->num_filter_parameters));
            status = GSA_STATUS_OUT_OF_MEMORY;
        }
        else
        {
            memset(dest->arr_filter_parameter, 0x0U, (sizeof(GSA_ARR_PARAMETER) * src->num_filter_parameters));

            for(l_index = 0; l_index < src->num_filter_parameters; l_index++)
            {
                dest->arr_filter_parameter[l_index].filter_type = src->arr_filter_parameter[l_index].filter_type;
                dest->arr_filter_parameter[l_index].filter_value = src->arr_filter_parameter[l_index].filter_value;
                dest->num_filter_parameters++;
            }
        }
    }

    GSA_DBG_EXIT(status);

    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DeleteARRFilterList
*
******************************************************************************/
/*!
*  \brief       This function will free all the memory allocated for the ARR filter list
*
*  \param[in]   arr_filter_list - reference will point to the list of ARR filters.
*
*  \return
*               GSA_STATUS_OK            - if it is success
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteARRParameterList( GSA_ARR_PARAMETER_LIST *arr_filter_list )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DeleteARRParameterList"));

    if((NULL == arr_filter_list) || (NULL == arr_filter_list->arr_filter_parameter))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
            /* free the allocated memory */
            GSA_PORT_free(arr_filter_list->arr_filter_parameter);
            arr_filter_list->arr_filter_parameter = NULL;
            arr_filter_list->num_filter_parameters = 0U;
    }
    GSA_DBG_EXIT(status);
    return status;
}
/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyStringParameterList
*
******************************************************************************/
/*!
*  \brief                    This function copies the String list to the destination pointer. If the option is ALLOCATE_MEM ,
*                            then it will allocate a memory and copy. If the option is DONT_ALLOCATE_MEM, then it will assign
*                            the source pointer memory to destination pointer.
*
*  \param[in]                src - Source pointer
*
*  \param[in]                option - it will tell,DO ALLOCATE_MEM or DONT_ALLOCATE_MEM
*
*  \param[out]               dest - fill the data from src pointer
*
*  \return
*  GSA_STATUS_OK            - if it is success
*  GSA_STATUS_OUT_OF_MEMORY - failed to allocate memory
*  GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyStringParameterList (GSA_STRING_LIST *dest,
                                                                  const GSA_STRING_LIST *src,
                                                                  GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyStringParameterList"));

    if((NULL == src) || (NULL == dest) || (0U == src->num_string) || (NULL == src->string))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM == option)
    {
        /* Since the option is 'Dont allocate memory', the src pointer is directly assigned to destination pointer. Care must be taken by the
               caller and caller should not free this pointer after usage. */

        dest->string = src->string;
        /* Assigned no. of string parameters set to dest. */
        dest->num_string = src->num_string;
    }
    else
    {
        dest->num_string = 0U;
        if(NULL == (dest->string = (GSA_STRING_DATA*)GSA_PORT_malloc(sizeof(GSA_STRING_DATA) * src->num_string)))
        {
            GSA_DBG_ERROR(("ERROR: Failed to allocate memory size :%lu", sizeof(GSA_STRING_DATA) * src->num_string));
            status = GSA_STATUS_OUT_OF_MEMORY;
        }
        else
        {
            memset(dest->string, 0, (sizeof(GSA_STRING_DATA) * src->num_string));

            for(l_index = 0; l_index < src->num_string; l_index++)
            {
                status = GSA_INT_StringCopy((void*)&(dest->string[l_index]),
                                             GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                             (void*)&(src->string[l_index]),
                                             GSA_UTIL_STRING_TYPE_API_CRI_STR);

                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("copy string list failed at index %d, status:%d", l_index, status));
                    status = GSA_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    dest->num_string ++;
                }
            }

            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("Copy string list failed... Freeing the memory "));
                (void)GSA_INT_PARAMMGR_DeleteStringList(dest);
            }
        }
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DeleteStringList
*
******************************************************************************/
/*!
*  \brief                     This function will free all the memory allocated for the
*                             list of strings.
*
*  \param[in]                 string_list   - reference will point to the list of strings.
*
*  \return
*  GSA_STATUS_OK            - if it is success
*  GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteStringList( GSA_STRING_LIST *string_list )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t list_index = 0U;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DeleteStringList"));

    if((NULL == string_list) ||
       (NULL == string_list->string))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        if(0U != string_list->num_string)
        {
            /* free all already copied system string's handles. */
            for(list_index = 0U; list_index < string_list->num_string;list_index++)
            {
                (void)GSA_INT_StringFree((void *)&(string_list->string[list_index]),
                                          GSA_UTIL_STRING_TYPE_API_CRI_STR);
            }

            /* free the allocated memory incase of failure */
            GSA_PORT_free(string_list->string);
            string_list->string = NULL;
            string_list->num_string = 0U;
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyDeviceAddressInfo
*
******************************************************************************/
/*!
*  \brief                    This function copies the Device Address Info to the destination pointer. If the option is ALLOCATE_MEM ,
*                            then it will allocate a memory and copy. If the option is DONT_ALLOCATE_MEM, then it will assign
*                            the source pointer memory to destination pointer.
*
*  \param[in]                src - Source pointer
*
*  \param[in]                option - it will tell,DO ALLOCATE_MEM or DONT_ALLOCATE_MEM
*
*  \param[out]               dest - fill the data from src pointer
*
*  \return
*  GSA_STATUS_OK            - if it is success
*  GSA_STATUS_OUT_OF_MEMORY - failed to allocate memory
*  GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyDeviceAddressInfo (GSA_DEVICE_ADDR *dest,
                                                                  GSA_DEVICE_ADDR *src,
                                                                  GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_STRING_DATA* src_ptr = NULL;
    GSA_STRING_DATA* dest_ptr = NULL;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyDeviceAddressInfo"));

    if((NULL == src) || (NULL == dest) || (GSA_DEVICE_ADDRESS_TYPE_UNDEF == src->type))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM == option)
    {
        /* Since the option is 'Dont allocate memory', the src pointer is directly assigned to destination pointer. Care must be taken by the
               caller and caller should not free this pointer after usage. */
        memcpy(dest, src, sizeof(GSA_DEVICE_ADDR));
        GSA_DBG_INFO(("OPTION_DONT_ALLOCATE_MEM, So Do Shallow Copy"));
    }
    else
    {
        dest->type = src->type;
        if(src->type == GSA_DEVICE_ADDRESS_TYPE_DEVICE_INFO)
        {
            dest_ptr = &dest->data.device_info.device_id;
            src_ptr = &src->data.device_info.device_id;
        }
        else if(src->type == GSA_DEVICE_ADDRESS_TYPE_HOUSEHOLD_INFO)
        {
            dest_ptr = &dest->data.household_info;
            src_ptr = &src->data.household_info;
        }
        else
        {
                GSA_DBG_ERROR(("Un supported Device Address type"));
        }

        if((src_ptr != NULL) && (dest_ptr != NULL))
        {
                status = GSA_INT_StringCopy(dest_ptr,
                                             GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                             src_ptr,
                                             GSA_UTIL_STRING_TYPE_API_CRI_STR);
        }
        else
        {
            status = GSA_STATUS_NOT_OK;
        }

        GSA_DBG_INFO(("OPTION_ALLOCATE_MEM, Deep Copy"));
        GSA_DBG_INFO(("dest_ptr string_type %u system_string_handle %u", dest_ptr->string_type, dest_ptr->string.system_string));
        GSA_DBG_INFO(("src_ptr string_type %u system_string_handle %u", src_ptr->string_type, src_ptr->string.system_string));

    }

    GSA_DBG_EXIT(status);

    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DeleteDeviceAddressInfo
*
******************************************************************************/
/*!
*  \brief                     This function will free all the memory allocated for the device address info.
*
*  \param[in]                 device_add   - reference will point to the addressing info of device.
*
*  \return
*  GSA_STATUS_OK            - if it is success
*  GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteDeviceAddressInfo (GSA_DEVICE_ADDR *device_add)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_STRING_DATA* free_ptr = NULL;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DeleteDeviceAddressInfo"));

    if((NULL == device_add) ||
       (GSA_DEVICE_ADDRESS_TYPE_UNDEF == device_add->type))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        if(device_add->type == GSA_DEVICE_ADDRESS_TYPE_DEVICE_INFO)
        {
            free_ptr = &device_add->data.device_info.device_id;
        }
        else if(device_add->type == GSA_DEVICE_ADDRESS_TYPE_HOUSEHOLD_INFO)
        {
            free_ptr = &device_add->data.household_info;
        }
        else
        {
                GSA_DBG_ERROR(("Un supported Device Address type"));
        }

        GSA_DBG_INFO(("Deleting string_type %u system_string_handle %u", free_ptr->string_type, free_ptr->string.system_string));
        /* free already copied system string's handles. */
        (void)GSA_INT_StringFree(free_ptr,
                                      GSA_UTIL_STRING_TYPE_API_CRI_STR);
        /* free the allocated memory incase of failure */
    }
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_CopyExtendedDescriptor
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_CopyExtendedDescriptor (GSA_EXTENDED_DESCRIPTION_LIST *dest,
                                                                 const GSA_EXTENDED_DESCRIPTION_LIST *src,
                                                                 GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_CopyExtendedDescriptor"));

    if((NULL != src) && (NULL != dest) && (0U != src->num_of_desc) && (NULL != src->ext_desc))
    {
        dest->num_of_desc = 0U;
        dest->ext_desc = NULL;

        if(GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option)
        {
            if(NULL == (dest->ext_desc = (GSA_EXTENDED_DESCRIPTION *)GSA_PORT_malloc(sizeof(GSA_EXTENDED_DESCRIPTION) * src->num_of_desc)))
            {
                GSA_DBG_ERROR(("ERROR: Failed to allocate memmory size :%lu", sizeof(GSA_EXTENDED_DESCRIPTION) * src->num_of_desc));
                status = GSA_STATUS_OUT_OF_MEMORY;
            }
            else
            {
                memset(dest->ext_desc, 0x0U, (sizeof(GSA_EXTENDED_DESCRIPTION) * src->num_of_desc));

                for(l_index = 0; l_index < src->num_of_desc; l_index++)
                {
                    status = GSA_INT_StringCopy( (void*)&(dest->ext_desc[l_index].desc_key),
                                        GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                        (void*)&(src->ext_desc[l_index].desc_key),
                                        GSA_UTIL_STRING_TYPE_API_CRI_STR );
                    status |= GSA_INT_StringCopy( (void*)&(dest->ext_desc[l_index].desc_handle),
                                        GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                        (void*)&(src->ext_desc[l_index].desc_handle),
                                        GSA_UTIL_STRING_TYPE_API_CRI_STR );
                    if(GSA_STATUS_OK != status)
                    {
                        GSA_DBG_ERROR(("copy ext_desc failed at index %d, status:%d", l_index, status));
                        status = GSA_STATUS_NOT_OK;
                        break;
                    }
                    else
                    {
                        dest->num_of_desc++;
                    }
                }

                if(GSA_STATUS_OK != status)
                {
                    (void)GSA_INT_PARAMMGR_DeleteExtendedDescriptor(dest);
                }
            }
        }
        else
        {
            /* Since the option is 'Dont allocate memory', the src pointer is
             * directly assigned to destination pointer. Care must be taken by the
             * caller and caller should not free this pointer after usage.
             */
            dest->ext_desc = src->ext_desc;
            /* Assigned no. of descriptors to dest. */
            dest->num_of_desc = src->num_of_desc;
        }
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }
    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_INT_PARAMMGR_DeleteExtendedDescriptor
*
******************************************************************************/
/*!
*  \brief       This function will free all the memory allocated for the
*                list of extended descriptors.
*
*  \param[in]   asset_media_info_url - reference will point to the list of
*                                                  asset media url's.
*  \return
*               GSA_STATUS_OK            - if it is success
*               GSA_STATUS_INVALID_PARAM - Invalid param(s) given by caller
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_INT_PARAMMGR_DeleteExtendedDescriptor(GSA_EXTENDED_DESCRIPTION_LIST *ext_desc_list)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t id_index = 0U;

    GSA_DBG_ENTER(("GSA_INT_PARAMMGR_DeleteExtendedDescriptor"));

    if((NULL == ext_desc_list) ||
       (NULL == ext_desc_list->ext_desc))
    {
        GSA_DBG_ERROR(("invalid params..."));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        if(0U != ext_desc_list->num_of_desc)
        {
            /* free all already copied system string's handles. */
            for(id_index = 0U; id_index < ext_desc_list->num_of_desc; ++id_index)
            {
                (void)GSA_INT_StringFree((void *)&(ext_desc_list->ext_desc[id_index].desc_key),
                                                GSA_UTIL_STRING_TYPE_API_CRI_STR);
                (void)GSA_INT_StringFree((void *)&(ext_desc_list->ext_desc[id_index].desc_handle),
                                                GSA_UTIL_STRING_TYPE_API_CRI_STR);
            }

            /* free the allocated memory incase of failure */
            GSA_PORT_free(ext_desc_list->ext_desc);
            ext_desc_list->ext_desc = NULL;
            ext_desc_list->num_of_desc = 0U;
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}


/*-----------------------------------------------------------------------------------*/
