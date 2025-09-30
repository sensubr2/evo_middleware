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
*  Task/Module Name    : GSE PLuginMgr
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

#include <stdio.h>
#include <string.h>
#include "time.h"

/* CMCF includes */
#include "system_common.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "memman_api.h"

#include "gsa_types.h"          /*To remove dependancy*/
#include "gsa.h"
#include "gsa_api.h"


#include "gsa_plugin.h"

#include "cmdc_v2_plugin_test.h"

//#include "cmdc_test_init_term.h"

#include "cmdc_test.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "CUnit.h"

#include "gsa.h"
#include "gsa_api.h"
#include "gsa_plugin.h"
#include "gsa_cmdc_plugin.h"
//#include "mock_gsa.h"

#define MOCK_GSA_PARAMMGR_PARAM_BLOCK_SIZE               (10U)

extern MEMMAN_API_MemoryPoolHandle  *f_gcpl_test_mem_pool_handle;

SYSTEMUTIL_THR_Thread_t  GCPL_TEST_MAIN_THREAD = SYSTEMUTIL_THR_INITIALIZER;

MEMMAN_API_MemoryPoolHandle *f_gsa_cmdc_plugin_mempoolhandle;


/* Structures and enums required for MOCK GSA PLUGIN*/
/*=============================================================================================*/


/* Internal mock structure into which Parammgr stores all the set params */
typedef struct _mock_gsa_internal_parameter_bag
{
    MOCK_GSA_INT_AVAILABILITY        state;
    GSA_PARAMETER_BAG_PARAMETER      mock_param[MOCK_GSA_PARAMMGR_PARAM_BLOCK_SIZE];
    GSA_PARAMETER_BAG_PARAMETER      search_setting;
    GSA_PARAMETER_BAG_PARAMETER      autocomplete_setting;
    /* Reference count will tell how many are referring to this ParamBag, and will destroy
       this bag only when it reached 0 */
    uint32_t                         reference_count;
}MOCK_GSA_INTERNAL_PARAMETER_BAG;

typedef enum _gsa_int_parammgr_copy_param_option
{
    GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM,
    GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM
}GSA_INT_PARAMMGR_COPY_PARAM_OPTION;


/* Global Structures required for MOCK GSA PLUGIN*/
/*=============================================================================================*/

/* Global structure to store the param bag[Currently supports creation on one param BAG]*/
MOCK_GSA_INTERNAL_PARAMETER_BAG my_f_intParamBagPool;

GSA_PLUGIN_SEARCH_HANDLE g_search_handle;

uint32_t g_num_results;


/* Prototype of test cases */
/*=============================================================================================*/

static void GCPL_TEST_term_noInit(void);
static void GCPL_TEST_init_term_start_search(void);
static void GCPL_TEST_init_termTwice(void);
static void GCPL_TEST_init_term(void);
static void GCPL_TEST_init_term_validate(void);
static void GCPL_TEST_Register_Diregister(void);
static void GCPL_TEST_Parameter_Query(void);
static void GCPL_TEST_Register_GSA_Mocks();
static void GCPL_TEST_Parameter_Create_Destroy_AC(void);
static void GCPL_TEST_AC_start_stop(void);
static void GCPL_TEST_Set_SEARCH(void);
static void GCPL_TEST_Set_SI_SEARCH(void);
static void GCPL_TEST_AC_lang_start_stop(void);
static void GCPL_TEST_AC_string_lang_start_stop(void);
static void GCPL_TEST_init(void);
static void GCPL_TEST_term(void);

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;



void GCPL_TEST_term_noInit_cunit(void)
{
    GCPL_TEST_term_noInit();
}

void GCPL_TEST_init_termTwice_cunit(void)
{
    GCPL_TEST_init_termTwice();
}

void GCPL_TEST_init_term_cunit(void)
{
    GCPL_TEST_init_term();
}

void GCPL_TEST_init_term_validate_cunit(void)
{
    GCPL_TEST_init_term_validate();
}

CU_ErrorCode GCPL_TEST_init_term_start_search_cunit(void)
{
    GCPL_TEST_init_term_start_search();
}


CU_ErrorCode GCPL_TEST_Register_Diregister_cunit(void)
{
    GCPL_TEST_Register_Diregister();
}

CU_ErrorCode GCPL_TEST_init_cunit(void)
{
    GCPL_TEST_init();
}

CU_ErrorCode GCPL_TEST_memory_init_cunit(void)
{
    GCPL_TEST_memory_init();
}

CU_ErrorCode GCPL_TEST_memory_term_cunit(void)
{
    GCPL_TEST_memory_term();
}

CU_ErrorCode GCPL_TEST_term_cunit(void)
{
    GCPL_TEST_term();
}


/*Mock API prototypes */
/*=============================================================================================*/


GSA_API_STATUS MOCK_API_GSA_PLUGINMGR_API_Register (GSA_PLUGIN_CLASS  *plugin_reg_class,
                                                GSA_PLUGIN_HANDLE *plugin_handle );

GSA_BASIC_STATUS MOCK_GSA_PARAMMGR_ParameterBagSetParameter(  GSA_PARAMETER_BAG param_bag,
                                                         GSA_PARAMETER_BAG_PARAMETER *param,
                                                         uint32_t num_params );

GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_SetSearchParam( GSA_PARAMETER_BAG_PARAMETER *param_int_bag,
                                                         GSA_PARAMETER_BAG_PARAMETER *parameter );

static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_SetSettingsParam( MOCK_GSA_INTERNAL_PARAMETER_BAG *param_int_bag,
                                                           GSA_PARAMETER_BAG_PARAMETER *parameter );

static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_CopyParam( GSA_PARAMETER_BAG_PARAMETER *dest_param,
                                                    GSA_PARAMETER_BAG_PARAMETER *src_param,
                                                    GSA_INT_PARAMMGR_COPY_PARAM_OPTION option );

GSA_BASIC_STATUS MOCK_GSA_INT_StringCopy( GSA_STRING_DATA *dest_str,
                                     GSA_STRING_DATA *src_str);

GSA_BASIC_STATUS MOCK_GSA_INT_StringFree (GSA_STRING_DATA *pString);

static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_CopyLocator (GSA_LOCATOR *dest,
                                                             const GSA_LOCATOR *src,
                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_CopyAutoCompleteSettings(GSA_AUTOCOMPLETE_CONFIGURATIONS *dest,
                                                                   const GSA_AUTOCOMPLETE_CONFIGURATIONS *src,
                                                                   GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_CopySearchSettings (GSA_SEARCH_CONFIGURATIONS *dest,
                                                             const GSA_SEARCH_CONFIGURATIONS *src,
                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option);

GSA_API_STATUS MOCK_GSA_PARAMMGR_ParameterBagCreateEx(GSA_PARAMETER_BAG *parambag_handle,
                                                      GSA_PARAMBAG_TYPE parambag_type);


GSA_PLUGIN_STATUS Cmdc_Plugin_Callback(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                       GSA_PLUGIN_SEARCH_STATUS search_status,
                                       uint32_t num_results,
                                       GSA_PLUGIN_USER_CTX user_ctxt);

GSA_API_STATUS MOCK_GSA_PLUGINMGR_API_Deregister(  GSA_PLUGIN_HANDLE plugin_handle );

void* MOCK_GSA_PLUGINMGR_API_GetMemory(GSA_MEM_TYPE mem_type, uint32_t Num);

void* MOCK_GSA_INT_GetResultElement(GSA_RESULT_TYPE result_type);
void* MOCK_GSA_API_GetResultElement(GSA_RESULT_TYPE result_type);


uint32_t GCPL_TEST_check_memleak(void);
void GCPL_TEST_Set_RegionID(void);


/*=============================================================================================*/

/* Helper functions */

uint32_t GCPL_TEST_check_memleak(void)
{
    uint32_t poolfree = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_check_memleak");

    poolfree = MEMMAN_API_GetMemorySizeP(f_gsa_cmdc_plugin_mempoolhandle,MEMMAN_API_MemInfoPoolFreeSize);

    return poolfree;
    GCPL_TEST_DBG_EXIT(poolfree);
}


void GCPL_TEST_Set_RegionID(void)
{
    CMDC_API_PB_Localization_Info_t localization_info;
    GSA_CMDC_PLUGIN_API_STATUS      status;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_Process_DList");

    memset(&localization_info, 0, sizeof(CMDC_API_PB_Localization_Info_t));

    localization_info.regionID = GCPL_test_malloc(strlen("0"));
    strcpy((char *)localization_info.regionID, "0");

    status = CMDC_API_PB_SetLocalizationInformation(&localization_info);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    GCPL_test_free(localization_info.regionID);

    GCPL_TEST_DBG_EXIT(0U);
}


/*Mock API Definitions*/
/*=============================================================================================*/

void *GCPL_test_malloc(uint32_t size)
{
    void *ptr = NULL;

    GCPL_TEST_DBG_ENTER("GCPL_test_malloc");

    ptr = MEMMAN_API_AllocStaticP(f_gcpl_test_mem_pool_handle,size);

    if(!ptr)
    {
        GCPL_TEST_DBG_ERROR(("MEMMAN_API_AllocStaticP failed"));
    }

    return ptr;
    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_test_free(void *ptr)
{
    SYSTEM_STATUS sys_status;

    GCPL_TEST_DBG_ENTER("GCPL_test_free");

    sys_status = MEMMAN_API_FreeStaticP(f_gcpl_test_mem_pool_handle,ptr);
    if(MEMMAN_API_STATUS_OK != sys_status)
    {
        GCPL_TEST_DBG_ERROR(("MEMMAN_API_FreeStaticP failed"));
    }

    GCPL_TEST_DBG_EXIT(0U);
}

GSA_PLUGIN_STATUS Cmdc_Plugin_Callback(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                       GSA_PLUGIN_SEARCH_STATUS search_status,
                                       uint32_t num_results,
                                       GSA_PLUGIN_USER_CTX user_ctxt)
{
    GCPL_TEST_DBG_ENTER("Inside Cmdc_Plugin_Callback");
}

GSA_PLUGIN_STATUS Cmdc_Plugin_SearchSession_Callback(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                       GSA_PLUGIN_SEARCH_STATUS search_status,
                                       uint32_t num_results,
                                       GSA_PLUGIN_USER_CTX user_ctxt)
{
    bool post_flag = false;

    GCPL_TEST_DBG_ENTER("Cmdc_Plugin_SearchSession_Callback");

    switch(search_status)
    {
        case GSA_PLUGIN_SEARCH_STATUS_COMPLETED:
            GCPL_TEST_DBG_INFO(("Response Succesfully downloaded"));
            g_search_handle = search_handle;
            g_num_results = num_results;
            GCPL_TEST_DBG_INFO(("g_search_handle = 0x%X, g_num_results = %d",g_search_handle, g_num_results));
            post_flag = true;
            break;

        case GSA_PLUGIN_SEARCH_STATUS_PARTIAL:
            GCPL_TEST_DBG_INFO(("Response Partially downloaded"));
            break;

        case GSA_PLUGIN_SEARCH_STATUS_FAILED:
            GCPL_TEST_DBG_INFO(("Response Failed"));
            break;

        case GSA_PLUGIN_SEARCH_STATUS_INITIATED:
            GCPL_TEST_DBG_INFO(("SEARCH Initiated"));
            break;
    }
    if( true == post_flag)
    {
       (void)sem_post(&sync_semaphore);
    }
    else
    {
        GCPL_TEST_DBG_INFO(("search_status = %d",search_status));
        GCPL_TEST_DBG_INFO(("Will not post semaphore, waiting for complete status"));
    }

    GCPL_TEST_DBG_EXIT(0U);
}


static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_SetSettingsParam( MOCK_GSA_INTERNAL_PARAMETER_BAG *param_int_bag,
                                                           GSA_PARAMETER_BAG_PARAMETER *parameter )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_PARAMETER_BAG_PARAMETER *l_parambag = NULL;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_INT_PARAMMGR_SetSettingsParam");

    switch(parameter->type)
    {
        case GSA_PARAM_TYPE_SEARCH_CONFIGURATION:
        {
            l_parambag = &(param_int_bag->search_setting);
            break;
        }
        case GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION:
        {
            l_parambag = &(param_int_bag->autocomplete_setting);
            break;
        }

        default:
        {
            GCPL_TEST_DBG_ERROR(("Unknown Settings type. type = %d", parameter->type));
            l_parambag = NULL;
            status = GSA_STATUS_NOT_OK;
            break;
        }
    }
    if(NULL != l_parambag)
    {
        status = MOCK_GSA_INT_PARAMMGR_CopyParam( l_parambag,
                                             parameter,
                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM );
    }

    return status;
    GCPL_TEST_DBG_EXIT(status);
}


static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_CopyLocator (GSA_LOCATOR *dest,
                                                             const GSA_LOCATOR *src,
                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_INT_PARAMMGR_CopyLocator");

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
                    GCPL_TEST_DBG_ERROR(("Function: GSA_INT_PARAMMGR_CopyLocator. SYSTEMLOCATOR_Clone failed with status:%d",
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

        case GSA_LOCATOR_TYPE_SERIALIZED_SYSTEM_LOCATOR:
        case GSA_LOCATOR_TYPE_DVB_REF:
        case GSA_LOCATOR_TYPE_SERVICE_REF:
        {
            if(src->locator.aggr_id.data_len)
            {
                if (option == GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM)
                {
                    /* Allocate memmory and copy the locator. */
                    dest->locator.aggr_id.pData = GCPL_test_malloc(src->locator.aggr_id.data_len);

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
                        GCPL_TEST_DBG_ERROR(("Failed to allocate memmory .."));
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
                GCPL_TEST_DBG_ERROR(("agregate data length is zero"));
                status = GSA_STATUS_FAILED;
            }
            break;

        }
        default:
        {
            GCPL_TEST_DBG_ERROR(("No type matching"));
            status = GSA_STATUS_FAILED;
            break;
        }

    }

    return status;
    GCPL_TEST_DBG_EXIT(status);
}

GSA_BASIC_STATUS MOCK_GSA_INT_StringFree (GSA_STRING_DATA *pString)
{
    SYSTEM_STATUS sys_status = 0U;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_INT_StringFree");

    if (pString != NULL)
    {
        if (pString->string_type == GSA_STRING_TYPE_SYSTEM_STRING)
        {
            sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)pString->string.system_string);

            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                GCPL_TEST_DBG_ERROR(("GSA_INT_StringFree. SYSTEMSTRING_Destroyfailed for string:%d",sys_status));
            }
            else
            {
                pString->string.system_string = SYSTEMSTRING_NULL_HANDLE;
                status = GSA_STATUS_OK;
            }
        }
        else if (pString->string_type == GSA_STRING_TYPE_PLAIN_STRING)
        {
            GCPL_test_free(pString->string.plain_string.pString);
            pString->string.plain_string.pString = NULL;
            pString->string.plain_string.string_len = 0;
            status = GSA_STATUS_OK;
        }
        else
        {
            /*Misra*/
        }
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_INT_StringFree.String Data pointer provided is null"));
        status = GSA_STATUS_INVALID_PARAM;
    }

    return status;
    GCPL_TEST_DBG_EXIT(status);
}

static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_CopyAutoCompleteSettings( GSA_AUTOCOMPLETE_CONFIGURATIONS *dest,
                                                                   const GSA_AUTOCOMPLETE_CONFIGURATIONS *src,
                                                                   GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint8_t l_index;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_INT_PARAMMGR_CopyAutoCompleteSettings");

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
    dest->string_fields = src->string_fields;
    dest->lang_handle   = src->lang_handle;

    return status;
    GCPL_TEST_DBG_EXIT(status);
}


static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_CopySearchSettings (GSA_SEARCH_CONFIGURATIONS *dest,
                                                             const GSA_SEARCH_CONFIGURATIONS *src,
                                                             GSA_INT_PARAMMGR_COPY_PARAM_OPTION option)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    int l_index;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_INT_PARAMMGR_CopySearchSettings");

    if( (NULL != src) && (NULL != dest))
    {
        dest->sort_criteria.num_sort_criterion = (src->sort_criteria.num_sort_criterion < GSA_MAX_SORT_CRITERIA)?
                                                (src->sort_criteria.num_sort_criterion):
                                                GSA_MAX_SORT_CRITERIA;

        for(l_index = 0; l_index < (int) dest->sort_criteria.num_sort_criterion; l_index++)
        {
            dest->sort_criteria.criteria[l_index] = src->sort_criteria.criteria[l_index];
        }

        dest->source_list.num_sources = (src->source_list.num_sources < GSA_MAX_SEARCH_SOURCES)?
                                         src->source_list.num_sources:
                                         GSA_MAX_SEARCH_SOURCES;
        for(l_index = 0; l_index < (int) dest->source_list.num_sources; l_index++)
        {
            dest->source_list.source[l_index] = src->source_list.source[l_index];
        }

        dest->max_results_req   = src->max_results_req;
        dest->char_encoding     = src->char_encoding;
        dest->partial_threshold = src->partial_threshold;
        dest->search_lang       = src->search_lang;
        dest->string_type       = src->string_type;
        dest->search_type       = src->search_type;
        dest->time_out_limit    = src->time_out_limit;
        dest->is_collapse_disabled = src->is_collapse_disabled;
        dest->lang_handle       = src->lang_handle;
        dest->search_string_info.string_fields     = src->search_string_info.string_fields;

        if ( 0U != src->search_string_info.string_fields)
        {
            if ( GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option )
            {
            /* Memory is not provied for the string, so GSA needs to allocate
                        memory for the destination string and then copy. */
                MOCK_GSA_INT_StringCopy(&(dest->search_string_info.search_string),
                                        (void*)&(src->search_string_info.search_string));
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
                        dest->search_string_info.search_string.string.plain_string.string_len = dest->search_string_info.search_string.string.plain_string.string_len;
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
                }
                else
                {
                    GCPL_TEST_DBG_ERROR(("Function: MOCK_GSA_INT_PARAMMGR_CopySearchSettings, Invalid String Type being copied: %d",
                                    src->search_string_info.search_string.string_type));
                }
            }
        }
        else
        {
            memset(&(dest->search_string_info.search_string), 0, sizeof(GSA_STRING_DATA));
        }
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }

    return status;
    GCPL_TEST_DBG_EXIT(status);
}


GSA_BASIC_STATUS MOCK_GSA_INT_StringCopy( GSA_STRING_DATA *dest_str,
                                     GSA_STRING_DATA *src_str)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t str_len = 0U;

    /*GSA_BOOLEAN isClonable = GSA_FALSE;*/
    bool isClonable= false;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_INT_StringCopy");

    if(GSA_STRING_TYPE_PLAIN_STRING == src_str->string_type )
    {
        GCPL_TEST_DBG_INFO((" Inside GSA_STRING_TYPE_PLAIN_STRING "));
        str_len =  src_str->string.plain_string.string_len;
        GCPL_TEST_DBG_INFO(("Value of str_len: %d",str_len));
        dest_str->string.plain_string.pString = GCPL_test_malloc( str_len + 1U );
        strncpy(dest_str->string.plain_string.pString,src_str->string.plain_string.pString,str_len);
        dest_str->string_type = GSA_STRING_TYPE_PLAIN_STRING;
    }
    else if(GSA_STRING_TYPE_SYSTEM_STRING == src_str->string_type )
    {
        GCPL_TEST_DBG_INFO((" Inside GSA_STRING_TYPE_SYSTEM_STRING "));
        (void)SYSTEMSTRING_IsClonable(src_str->string.system_string, &isClonable);
        if(true == isClonable)
        {
            (void)SYSTEMSTRING_Clone(src_str->string.system_string,&dest_str->string.system_string);
        }
        else
        {
            GCPL_TEST_DBG_ERROR((" MOCK: BIG PROBLEM-- SYSTEM_STRING not clonable "));
        }
        dest_str->string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("MOCK: ERROR Unhandled string type Give proper inputs to MOCK"));
        status = GSA_STATUS_INVALID_PARAM;
    }

    return status;
    GCPL_TEST_DBG_EXIT(status);
}


static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_CopyParam( GSA_PARAMETER_BAG_PARAMETER *dest_param,
                                                    GSA_PARAMETER_BAG_PARAMETER *src_param,
                                                    GSA_INT_PARAMMGR_COPY_PARAM_OPTION option )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_INT_PARAMMGR_CopyParam");

    if(GSA_PARAMETER_VALID == src_param->validity)
    {
        if( (src_param->type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
            (src_param->type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
        {
                dest_param->sources = src_param->sources;
                dest_param->type    = src_param->type;

            if ( GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option )
            {
                /* Memory is not provied for the string, so GSA MOCK needs to allocate
                   memory for the destination string and then copy. */
                (void)MOCK_GSA_INT_StringCopy(&(dest_param->data.string_data),
                                         &(src_param->data.string_data));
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
                    GCPL_TEST_DBG_ERROR(("Function: GSA_INT_PARAMMGR_CopyParam, Invalid String Type being copied: %d",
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
        else if( (src_param->type > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                 (src_param->type < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) )
        {
            dest_param->sources = src_param->sources;
            dest_param->type    = src_param->type;
            dest_param->data.aggr_data.data_len = src_param->data.aggr_data.data_len;

            if( GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM == option )
            {
                dest_param->data.aggr_data.pData =
                                GCPL_test_malloc(src_param->data.aggr_data.data_len);

                dest_param->data.aggr_data.data_len = src_param->data.aggr_data.data_len;
            }
            if(NULL != dest_param->data.aggr_data.pData)
            {
                if(GSA_PARAM_TYPE_SEARCH_CONFIGURATION == src_param->type)
                {
                    status = MOCK_GSA_INT_PARAMMGR_CopySearchSettings((GSA_SEARCH_CONFIGURATIONS*)dest_param->data.aggr_data.pData,
                                                                 (GSA_SEARCH_CONFIGURATIONS*)src_param->data.aggr_data.pData,
                                                                  option);
                   dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if(GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION == src_param->type)
                {
                    status = MOCK_GSA_INT_PARAMMGR_CopyAutoCompleteSettings((GSA_AUTOCOMPLETE_CONFIGURATIONS*) dest_param->data.aggr_data.pData,
                                                                       (GSA_AUTOCOMPLETE_CONFIGURATIONS*) src_param->data.aggr_data.pData,
                                                                        option);
                   dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if( (GSA_PARAM_TYPE_SI_SERVICE == src_param->type) || (GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR == src_param->type))
                {
                    status = MOCK_GSA_INT_PARAMMGR_CopyLocator((GSA_LOCATOR*) dest_param->data.aggr_data.pData,
                                                             (GSA_LOCATOR*) src_param->data.aggr_data.pData,
                                                             option);
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if((GSA_PARAM_TYPE_AUDIO_LANG == src_param->type) ||
                        (GSA_PARAM_TYPE_SUBTITLE_LANG == src_param->type))
                {
                    memcpy(dest_param->data.aggr_data.pData, src_param->data.aggr_data.pData,
                                                           src_param->data.aggr_data.data_len);
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
                #if 0
                else if(GSA_PARAM_TYPE_ASSET_MEDIA_URL_INFO_LIST == src_param->type)
                {
                    status = MOCK_GSA_INT_PARAMMGR_CopyAssetMediaURLSettings((GSA_ASSET_MEDIA_URL_INFO_LIST*) dest_param->data.aggr_data.pData,
                                                                             (GSA_ASSET_MEDIA_URL_INFO_LIST*) src_param->data.aggr_data.pData,
                                                                             option);
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
                else if(GSA_PARAM_TYPE_SERVICE_ID_LIST == src_param->type)
                {
                    status = MOCK_GSA_INT_PARAMMGR_CopyAssetMediaURLSettings((GSA_SERVICE_ID_LOCATOR_LIST*) dest_param->data.aggr_data.pData,
                                                                             (GSA_SERVICE_ID_LOCATOR_LIST*) src_param->data.aggr_data.pData,
                                                                             option);
                    dest_param->validity = GSA_PARAMETER_VALID;
                }
                #endif
                else
                {
                    status = GSA_STATUS_INVALID_PARAM;
                    GCPL_TEST_DBG_ERROR(("Unknown Aggregate data type!!! Type = %d", src_param->type));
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
            dest_param->type    = GSA_PARAM_TYPE_UNDEF;
            dest_param->validity = GSA_PARAMETER_INVALID;

            status = GSA_STATUS_NOT_OK;
            GCPL_TEST_DBG_ERROR(("Unknow data type = %d", src_param->type ));
        }
    }
    else
    {
        dest_param->sources = GSA_SEARCH_SOURCE_INVALID;
        dest_param->type    = GSA_PARAM_TYPE_UNDEF;
        dest_param->validity = GSA_PARAMETER_INVALID;

        status = GSA_STATUS_NOT_OK;
        GCPL_TEST_DBG_ERROR(("Invalid type chosen = %d", src_param->type));
    }

    return status;
    GCPL_TEST_DBG_EXIT(status);
}


GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_SetSearchParam( GSA_PARAMETER_BAG_PARAMETER *param_int_bag,
                                                         GSA_PARAMETER_BAG_PARAMETER *parameter )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    uint32_t l_index = 0U;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_INT_PARAMMGR_SetSearchParam");

    for(l_index = 0;l_index < MOCK_GSA_PARAMMGR_PARAM_BLOCK_SIZE ; l_index++)
    {
        if( param_int_bag[l_index].type == GSA_PARAM_TYPE_UNDEF)
        {
            GCPL_TEST_DBG_INFO(("Found a free Slot to set param l_index:%d",l_index));
            status = MOCK_GSA_INT_PARAMMGR_CopyParam( &(param_int_bag[l_index]),
                                                 parameter,
                                                 GSA_INT_PARAMMGR_COPY_PARAM_OPTION_ALLOCATE_MEM );
            status = GSA_STATUS_OK;
            break;
        }
        else
        {
            GCPL_TEST_DBG_ERROR((" l_index: %d is not Available Value set is: %d ",l_index,param_int_bag[l_index].type));
        }
    }

    return status;
    GCPL_TEST_DBG_EXIT(status);
}


/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_API_Register
*
*******************************************************************************/
/*!
  \brief API called by a GSA Plugin to register itself with the GSA.

  \param[in] pPlugin_reg_class Pointer to the structure containing plug-in's
                               capabilities and the interfaces.
  \param[out] pPlugin_handle   Pointer to the handle given by GSA to the plugin.*/

GSA_API_STATUS MOCK_API_GSA_PLUGINMGR_API_Register (  GSA_PLUGIN_CLASS  *plugin_reg_class,
                                                GSA_PLUGIN_HANDLE *plugin_handle )
{
    uint32_t l_index = 0;
    GSA_API_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGIN_CLASS *l_plugin_class_info;
    void *  p_mem_cpy_ret;
    static uint32_t user_plugin_handle = 0;
    SYSTEMCONFIG_HANDLE config_handle;
    SYSTEM_STATUS config_status = SYSTEMCONFIG_STATUS_NOT_OK;
    uint32_t gsa_cmdc_plugin_cfg_source_info = 0U;
    uint32_t i = 0U, value = 0U;

    char arr[4][13] = { "SI",
                      "DVR",
                      "VOD",
                      "PDL",
                      "RESTART_TV",
                      "CATCHUP_TV",
                      "DLNA",
                      "VOD_LIBRARY",
                      "GROUP" };

    GCPL_TEST_DBG_ENTER("MOCK_API_GSA_PLUGINMGR_API_Register");
    if(( NULL != plugin_reg_class ) &&
       ( NULL != plugin_handle ))
    {
        /*Give the handle*/
        user_plugin_handle++;
        *plugin_handle = user_plugin_handle;
        GCPL_TEST_DBG_INFO(("Plugin handle: %d",*plugin_handle));
        status = GSA_API_STATUS_OK;
        memset(&my_f_gsa_pluginmgr_plugin_reg_info,0,sizeof(TEST_GSA_PLUGIN_REGISTRY));

        /* Make sure you have no other plugin registered... Currently supports only one plugin*/
        l_plugin_class_info = &my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin;  /* For the sake of readability */
        p_mem_cpy_ret= memcpy ( l_plugin_class_info,
                          plugin_reg_class,
                          sizeof(GSA_PLUGIN_CLASS) );

        /* Successfully registered */
       GCPL_TEST_DBG_INFO(("Sources supported: %d",l_plugin_class_info->plugin_capability.sources_supported));

       config_status = SYSTEMCONFIG_OpenFile((char*)"gsa_cmdc_plugin.cfg",
                                               &config_handle);
       CU_ASSERT_EQUAL(config_status, SYSTEMCONFIG_STATUS_OK);

       if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                       "GCPL_CONFIG",
                                                       "SOURCES_SUPPORTED",
                                                       &gsa_cmdc_plugin_cfg_source_info))
       {
           GCPL_TEST_DBG_ERROR(("Failed to get config sources "));
           CU_ASSERT(0);
       }

       //CU_ASSERT_EQUAL(l_plugin_class_info->plugin_capability.sources_supported, gsa_cmdc_plugin_cfg_source_info);
       GCPL_TEST_DBG_INFO(("Sources supported = %d, Source mask from config file = %d",
                 l_plugin_class_info->plugin_capability.sources_supported, gsa_cmdc_plugin_cfg_source_info));

       GCPL_TEST_DBG_INFO(("Possible sources supported are --> "));

       value = l_plugin_class_info->plugin_capability.sources_supported;

       for(i = 0U; i < 10U; i++)
       {
           if((value &01) == 1)
           {
               GCPL_TEST_DBG_INFO(("%s >> ",arr[i]));
           }

           value = value >>1;
       }

       /* CU_ASSERT_EQUAL(l_plugin_class_info->plugin_capability.sources_supported,
                        (GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_VOD | GSA_SEARCH_SOURCE_PDL | GSA_SEARCH_SOURCE_DVR)); */
       /* CU_ASSERT_EQUAL(l_plugin_class_info->plugin_capability.source_flags,
                         (GSA_PLUGIN_SOURCE_FLAGS_REMOTE_SERVER | GSA_PLUGIN_SOURCE_FLAGS_SERVER_AGGREGATION)); */
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("Invalid paramters "));
        CU_ASSERT(0);
    }
    GCPL_TEST_DBG_INFO(("MOCK_API_GSA_PLUGINMGR_API_Register is over,now posting the sem"));
    sem_post(&f_cmdc_plugin_v2_sem);

    return status;
    GCPL_TEST_DBG_EXIT(status);
}

GSA_API_STATUS MOCK_API_GSA_PARAMMGR_ParameterBagCreate( GSA_PARAMETER_BAG *param_bag )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_API_STATUS api_ret_status;
    int32_t l_index;

    GCPL_TEST_DBG_ENTER("MOCK_API_GSA_PARAMMGR_ParameterBagCreate");

    if( param_bag != NULL )
    {
        //if( my_f_intParamBagPool.state == GSA_FREE )
        //{
            (void)memset( (void*)&my_f_intParamBagPool,
                                   0,
                                   (uint32_t)sizeof(MOCK_GSA_INTERNAL_PARAMETER_BAG));


            my_f_intParamBagPool.state                = GSA_ALLOCATED; /* Mark allocated */
            my_f_intParamBagPool.reference_count++; /* Increment the reference count */
            status = GSA_STATUS_OK;

            /* Assign Address of the structure to PARAM BAG*/
            *param_bag = &my_f_intParamBagPool;
        //}
        /*else
        {
            GCPL_TEST_DBG_INFO(("No free param bag in the pool"));
            CU_ASSERT(0);
        }*/
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("NULL  Handle Usage"));
    }

    if(status == GSA_STATUS_OK)
    {
        api_ret_status = GSA_API_STATUS_OK;
    }
    else
    {
        api_ret_status = GSA_API_STATUS_OK;
    }
    GCPL_TEST_DBG_INFO(("[Output]api_ret_status = %d", api_ret_status));

    return api_ret_status;
    GCPL_TEST_DBG_EXIT(api_ret_status);
}


static GSA_BASIC_STATUS MOCK_GSA_INT_PARAMMGR_DeleteParam( GSA_PARAMETER_BAG_PARAMETER *parameter)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_SEARCH_CONFIGURATIONS *psrch_config = NULL;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_INT_PARAMMGR_DeleteParam");

    if( (parameter->type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
        (parameter->type < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
    {
        status = MOCK_GSA_INT_StringFree(&(parameter->data.string_data));
    }
    else if( (parameter->type > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
             (parameter->type < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) )
    {
        GCPL_test_free(parameter->data.aggr_data.pData);
        parameter->data.aggr_data.data_len = 0U;
    }
    else
    {
        /*Nothing to do*/
    }
    GCPL_TEST_DBG_INFO(("Ret status = %d",status));

    return status;
    GCPL_TEST_DBG_EXIT(status);
}


GSA_API_STATUS MOCK_GSA_PARAMMGR_ParameterBagDestroy(GSA_PARAMETER_BAG param_bag)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_API_STATUS api_ret_status;
    MOCK_GSA_INTERNAL_PARAMETER_BAG *l_int_parambag = NULL;
    int l_index;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_PARAMMGR_ParameterBagDestroy");

    l_int_parambag = (MOCK_GSA_INTERNAL_PARAMETER_BAG *)(param_bag);
    if(NULL != l_int_parambag)
    {
        status = GSA_STATUS_OK;
        (l_int_parambag->reference_count)--;

        GCPL_TEST_DBG_INFO(("Reference count = %d",l_int_parambag->reference_count));

        if( 0U == l_int_parambag->reference_count)
        { /* No references left to this param bag */

            if (l_int_parambag->search_setting.type == GSA_PARAM_TYPE_SEARCH_CONFIGURATION)
            {
                MOCK_GSA_INT_PARAMMGR_DeleteParam(&l_int_parambag->search_setting);
            }
            if (l_int_parambag->autocomplete_setting.type == GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION)
            {
                MOCK_GSA_INT_PARAMMGR_DeleteParam(&l_int_parambag->autocomplete_setting);
            }
            /* Very important because we have only one param bag as of now :)*/
            l_int_parambag->state        = GSA_FREE;

            for(l_index= 0; l_index < MOCK_GSA_PARAMMGR_PARAM_BLOCK_SIZE; l_index++)
            {
                GCPL_TEST_DBG_INFO(("Value of l_index = %d",l_index));
                (void)MOCK_GSA_INT_PARAMMGR_DeleteParam(&(l_int_parambag->mock_param[l_index]));
            }
        }
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("Invalid params.."));
    }

    if(status == GSA_STATUS_OK)
    {
        api_ret_status = GSA_API_STATUS_OK;
    }
    else
    {
        api_ret_status = GSA_API_STATUS_NOT_OK;
    }
    GCPL_TEST_DBG_INFO(("[Output]api_ret_status = %d", api_ret_status));

    return api_ret_status;
    GCPL_TEST_DBG_EXIT(api_ret_status);
}

void* MOCK_GSA_API_GetResultElement(GSA_RESULT_TYPE result_type)
{
    GCPL_TEST_DBG_ENTER("MOCK_GSA_API_GetResultElement");
    GCPL_TEST_DBG_INFO(("result_type: %d",result_type));
    void *p_result= NULL;

    p_result = MOCK_GSA_INT_GetResultElement( result_type );

    return p_result;
    GCPL_TEST_DBG_EXIT(0U);
}

void* MOCK_GSA_INT_GetResultElement(GSA_RESULT_TYPE result_type)
{
    void *result_elem = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_INT_GetResultElement");

    switch(result_type)
    {
       case GSA_RESULT_TYPE_SEARCH_RESULT_ELEM:
        {
            status = GSA_STATUS_OUT_OF_MEMORY;
            result_elem = GCPL_test_malloc(sizeof(GSA_RESULT_ELEM));
            if(NULL != result_elem)
            {
                (void)memset( result_elem,
                                 0,
                                 sizeof(GSA_RESULT_ELEM) );
                status = GSA_STATUS_OK;
            }
            break;
        }
        case GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM:
        {
            status = GSA_STATUS_OUT_OF_MEMORY;
            result_elem = GCPL_test_malloc(sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT));
            if(NULL != result_elem)
            {
                (void)memset( result_elem,
                                 0,
                                 sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT) );
                status = GSA_STATUS_OK;
            }
            break;
        }
        case GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM:
        {
            status = GSA_STATUS_OUT_OF_MEMORY;
            result_elem = GCPL_test_malloc(sizeof(GSA_RESULT_PARAM_VALUE));
            if(NULL != result_elem)
            {
                (void)memset( result_elem,
                                 0,
                                 sizeof(GSA_RESULT_PARAM_VALUE) );
                status = GSA_STATUS_OK;
            }
            break;
        }
        default:
        {
            status = GSA_STATUS_OUT_OF_MEMORY;
            GCPL_TEST_DBG_ERROR(("Unknown result type has been requested. type = %d", result_type));
            break;
        }
    }
    GCPL_TEST_DBG_INFO(("RETURN status: %d",status));

    return result_elem;
    GCPL_TEST_DBG_EXIT(0U);
}

void MOCK_GSA_API_DestroyResultElement (void *result_elem ,
                                  GSA_RESULT_TYPE result_type )
{
    GCPL_TEST_DBG_ENTER("MOCK_GSA_API_DestroyResultElement");

    /* Just to write simple mocks deleting main pointers
    This is wrong.. Please make time to write proper mockd to delete proper results
    Please dDONT FORGET :(*/
    if ( NULL != result_elem )
    {
        switch(result_type)
        {
            case GSA_RESULT_TYPE_SEARCH_RESULT_ELEM:
            {
                GCPL_test_free(result_elem);
                break;
            }
            case GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM:
            {
                GCPL_test_free(result_elem);
                break;
            }
            case GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM:
            {
                GCPL_test_free(result_elem);
                break;
            }
            default:
            {
                GCPL_TEST_DBG_INFO(("Unhandled Result type has been passed to free. Type = %d", result_type));
            }
        }
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("result_elem is NULL"));
    }

    GCPL_TEST_DBG_EXIT(0U);
}


/*******************************************************************************
*
*  Function Name : MOCK_GSA_API_ParameterBagSetParameter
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
GSA_API_STATUS MOCK_GSA_PARAMMGR_ParameterBagSetParameter(  GSA_PARAMETER_BAG param_bag,
                                                         GSA_PARAMETER_BAG_PARAMETER *param,
                                                         uint32_t num_params )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_API_STATUS api_ret_status;
    MOCK_GSA_INTERNAL_PARAMETER_BAG *l_parambag_handle = (MOCK_GSA_INTERNAL_PARAMETER_BAG *)NULL;
    int l_index;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_PARAMMGR_ParameterBagSetParameter");

    GCPL_TEST_DBG_INFO(("[Input] param_bag = 0x%X [Input] param = 0x%X [Input]num_param = %d", param_bag, param, num_params));

    l_parambag_handle = (MOCK_GSA_INTERNAL_PARAMETER_BAG *)(param_bag);
    if( NULL != l_parambag_handle )
    {

        if(GSA_ALLOCATED == l_parambag_handle->state)
        {
            for( l_index = 0; l_index < (int)num_params; l_index++ )
            {
                GCPL_TEST_DBG_INFO(("l_index-%d . (Source, type) = (0x%X, %d) ", l_index,
                          param[l_index].sources,
                          param[l_index].type ));

                if( (param[l_index].type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                    (param[l_index].type < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
                {
                    status = MOCK_GSA_INT_PARAMMGR_SetSearchParam( l_parambag_handle->mock_param,
                                                              &param[l_index] );
                }
                else if( (GSA_PARAM_TYPE_SEARCH_CONFIGURATION == param[l_index].type) ||
                         (GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION == param[l_index].type))
                { 
                    /* Set Search_config */
                    status = MOCK_GSA_INT_PARAMMGR_SetSettingsParam( l_parambag_handle,
                                                                &param[l_index] );
                }
                else if ((param[l_index].type > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                         (param[l_index].type < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH))
                {
                    status = MOCK_GSA_INT_PARAMMGR_SetSearchParam( l_parambag_handle->mock_param,
                                                              &param[l_index] );
                }
                else
                {
                    GCPL_TEST_DBG_ERROR(("Unhandled parameter being passed!!!"));
                }
            }
        }
    }

    if(status == GSA_STATUS_OK)
    {
        api_ret_status = GSA_API_STATUS_OK;
    }
    else
    {
        api_ret_status = GSA_API_STATUS_OK;
    }
    GCPL_TEST_DBG_INFO(("[Output]api_ret_status = %d", api_ret_status));

    return api_ret_status;
    GCPL_TEST_DBG_EXIT(api_ret_status);
}

GSA_BASIC_STATUS MOCK_GSA_PARAMMGR_GetCriteriaCount( GSA_PARAMETER_BAG param_handle,
                                                GSA_SEARCH_SOURCE_MASK sources,
                                                uint32_t *num_of_criteria)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    MOCK_GSA_INTERNAL_PARAMETER_BAG *l_int_parambag = NULL;
    GSA_PARAMETER_BAG_PARAMETER  *l_param_block = NULL;
    GSA_API_STATUS api_ret_status;
    int l_index;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_PARAMMGR_GetCriteriaCount");

    l_int_parambag = (MOCK_GSA_INTERNAL_PARAMETER_BAG *)(param_handle);
    if(NULL != l_int_parambag)
    {
        status = GSA_STATUS_OK;
        *num_of_criteria = 0U;

        for(l_index = 0; l_index < MOCK_GSA_PARAMMGR_PARAM_BLOCK_SIZE; l_index++)
        {
            if( 0U != (l_int_parambag->mock_param[l_index].sources & sources) )
            { /* If any sources bit is set. Atleast one */
                (*num_of_criteria)++;
            }
        }
    }
    if(status == GSA_STATUS_OK)
    {
        api_ret_status = GSA_API_STATUS_OK;
    }
    else
    {
        api_ret_status = GSA_API_STATUS_NOT_OK;
    }
    GCPL_TEST_DBG_INFO(("Value of num_of_criteria: %d Ret status : 0x%x",*num_of_criteria,status));
    GCPL_TEST_DBG_INFO(("[Output]api_ret_status = %d", api_ret_status));
    usleep(10);

    return api_ret_status;
    GCPL_TEST_DBG_EXIT(api_ret_status);
}

GSA_API_STATUS MOCK_GSA_PARAMMGR_GetCriteriaTypeSet( GSA_PARAMETER_BAG param_handle,
                                                  GSA_SEARCH_SOURCE_MASK sources,
                                                  GSA_PARAM_TYPE *types,
                                                  const uint32_t *num_types )
{
    int l_index;
    GSA_API_STATUS status = GSA_STATUS_INVALID_PARAM;
    MOCK_GSA_INTERNAL_PARAMETER_BAG *l_int_parambag = NULL;
    uint32_t l_count = 0U;


    GCPL_TEST_DBG_ENTER("MOCK_GSA_PARAMMGR_GetCriteriaCount");

    l_int_parambag = (MOCK_GSA_INTERNAL_PARAMETER_BAG *)(param_handle);

    if(NULL != l_int_parambag)
    {
        status = GSA_API_STATUS_OK;
        for(l_index = 0; l_index < MOCK_GSA_PARAMMGR_PARAM_BLOCK_SIZE; l_index++)
        {
            if( 0U != (l_int_parambag->mock_param[l_index].sources & sources ))
            { /* Given Sources should be a Subset of sources in l_param_block->param[index].sources */
                types[l_count] = l_int_parambag->mock_param[l_index].type;
                GCPL_TEST_DBG_INFO(("Sources match for type: :%d",types[l_count]));
                l_count++;
            }
        }
    }

    GCPL_TEST_DBG_INFO(("Value of num_types: %d REtcstatus : 0x%x",*num_types,status));
    usleep(10);

    return status;
    GCPL_TEST_DBG_EXIT(status);
}

GSA_API_STATUS MOCK_GSA_PARAMMGR_GetCriteriaTypesSourcesSet( GSA_PARAMETER_BAG param_handle,
                                                          GSA_SEARCH_SOURCE_MASK source_mask,
                                                          GSA_PARAM_TYPE_AND_SOURCE *type_sources,
                                                          uint32_t *num_type_source )
{
    int l_index;
    GSA_API_STATUS status = GSA_STATUS_INVALID_PARAM;
    MOCK_GSA_INTERNAL_PARAMETER_BAG *l_int_parambag = NULL;
    uint32_t l_count = 0U;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_PARAMMGR_GetCriteriaTypesSourcesSet");

    l_int_parambag = (MOCK_GSA_INTERNAL_PARAMETER_BAG *)(param_handle);
    if(NULL != l_int_parambag)
    {
        status = GSA_API_STATUS_OK;
        for(l_index = 0; l_index < MOCK_GSA_PARAMMGR_PARAM_BLOCK_SIZE; l_index++)
        {
            if( 0U != (l_int_parambag->mock_param[l_index].sources & source_mask ))
            { /* Given Sources should be a Subset of sources in l_param_block->param[index].sources */
                type_sources[l_count].type          = l_int_parambag->mock_param[l_index].type;
                type_sources[l_count].source_mask   = l_int_parambag->mock_param[l_index].sources;
                GCPL_TEST_DBG_INFO(("Sources match for type: :%d",type_sources[l_count].type));
                GCPL_TEST_DBG_INFO(("Sources returned :%d",type_sources[l_count].source_mask));
                l_count++;
            }
        }
    }
    GCPL_TEST_DBG_INFO(("Value of num_types: %d RET status : 0x%x",*num_type_source,status));
    usleep(10);

    return status;
    GCPL_TEST_DBG_EXIT(status);
}
static GSA_BASIC_STATUS MOCK_GSA_PARAMMGR_GetSearchCriteria( const MOCK_GSA_INTERNAL_PARAMETER_BAG *param_int_bag,
                                                        GSA_PARAMETER_BAG_PARAMETER *param )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    int l_index;
    GSA_PARAMETER_BAG_PARAMETER *param_block = param_int_bag->mock_param;
    GSA_SEARCH_SOURCE temp_source;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_PARAMMGR_GetSearchCriteria");
    if(NULL != param_int_bag->mock_param)
    {
        for(l_index = 0; l_index < MOCK_GSA_PARAMMGR_PARAM_BLOCK_SIZE; l_index++)
        {
            if(param->type == param_int_bag->mock_param[l_index].type)
            {
                /* Check if the sources flag of param is equal to or subset of
                         what is set */
                if( 0U != (param_int_bag->mock_param[l_index].sources & param->sources) )
                {
                    status = GSA_STATUS_OK;
                    param->validity = GSA_PARAMETER_VALID;

                    /* Store and restore the sources value, as the copy() would have overwritten */
                    temp_source = param->sources;
                    status = MOCK_GSA_INT_PARAMMGR_CopyParam( param,
                                                      &(param_int_bag->mock_param[l_index]),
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
                GCPL_TEST_DBG_ERROR(("param type is not mathcing... param type = %d index = %d",param->type,l_index));
            }
        }
    }
    GCPL_TEST_DBG_INFO(("The return status for GetSearchCriteria: %d",status));
    usleep(10);

    return status;
    GCPL_TEST_DBG_EXIT(status);
}
static GSA_BASIC_STATUS MOCK_GSA_PARAMMGR_GetSettingsCriterion( MOCK_GSA_INTERNAL_PARAMETER_BAG *param_int_bag,
                                                           GSA_PARAMETER_BAG_PARAMETER *param )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_PARAMMGR_GetSettingsCriterion");

    switch(param->type)
    {
        case GSA_PARAM_TYPE_SEARCH_CONFIGURATION:
        {
            status = MOCK_GSA_INT_PARAMMGR_CopyParam( param,
                                                 &(param_int_bag->search_setting),
                                                 GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM );
            break;
        }
        case GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION:
        {
            status = MOCK_GSA_INT_PARAMMGR_CopyParam( param,
                                                 &(param_int_bag->autocomplete_setting),
                                                 GSA_INT_PARAMMGR_COPY_PARAM_OPTION_DONT_ALLOCATE_MEM );
            break;
        }

        default:
        {
            GCPL_TEST_DBG_ERROR(("Unknown Settings requested. Type = %d", param->type));
            break;
        }
    }
    GCPL_TEST_DBG_INFO(("The return status for GetSettingsCriterion: %d",status));
    usleep(10);

    return status;
    GCPL_TEST_DBG_EXIT(status);
}

GSA_API_STATUS MOCK_GSA_PARAMMGR_ParameterBagGetParameter( GSA_PARAMETER_BAG param_bag,
                                                        GSA_PARAMETER_BAG_PARAMETER *param,
                                                        uint32_t num_of_params)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_API_STATUS api_ret_status;
    MOCK_GSA_INTERNAL_PARAMETER_BAG *l_param = NULL;
    int l_index;
    int error_count = 0;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_PARAMMGR_ParameterBagGetParameter");
    GCPL_TEST_DBG_INFO(("Requested num_of_params %d", num_of_params));

    l_param = (MOCK_GSA_INTERNAL_PARAMETER_BAG *)(param_bag);

    if(NULL != l_param)
    {
        for(l_index = 0; l_index < (int)num_of_params; l_index++)
        {
            GCPL_TEST_DBG_INFO(("para type =%d Source = 0X%x index=%d",param[l_index].type,param[l_index].sources,l_index));

            /* Just to make sure */
            param[l_index].validity = GSA_PARAMETER_INVALID;

            if( (param[l_index].type > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                (param[l_index].type < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH))
            {
                status = MOCK_GSA_PARAMMGR_GetSearchCriteria( l_param, &param[l_index]);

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
                    (param[l_index].type == GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION))
                {
                    status = MOCK_GSA_PARAMMGR_GetSettingsCriterion( l_param, &param[l_index] );
                }
                else
                {
                    status = MOCK_GSA_PARAMMGR_GetSearchCriteria( l_param, &param[l_index]);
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
                GCPL_TEST_DBG_ERROR(("Invalid para type..type =%d Index = %d",param[l_index].type,l_index));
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

    if(status == GSA_STATUS_OK)
    {
        api_ret_status = GSA_API_STATUS_OK;
    }
    else
    {
        api_ret_status = GSA_API_STATUS_NOT_OK;
    }
    GCPL_TEST_DBG_INFO(("The return status for GET PARAM BAG : %d",status));
    GCPL_TEST_DBG_INFO(("The return api_ret_status for GET PARAM BAG : %d",api_ret_status));
    usleep(10);

    return api_ret_status;
    GCPL_TEST_DBG_EXIT(api_ret_status);
}

GSA_API_STATUS MOCK_GSA_PLUGINMGR_API_Deregister( GSA_PLUGIN_HANDLE plugin_handle )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_OK;
    /* Get the real address */

    GCPL_TEST_DBG_ENTER("MOCK_GSA_PLUGINMGR_API_Deregister");

    my_f_gsa_pluginmgr_plugin_reg_info.state = GSA_FREE;
            /* Just making sure we do it properly*/
    (void)memset( &(my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin),
                         0,
                         sizeof(GSA_PLUGIN_CLASS));

    GCPL_TEST_DBG_INFO(("-----------MOCK_GSA_PLUGINMGR_API_Deregister is over,now posting the sem"));
    //sem_post(&f_cmdc_plugin_v2_sem);

    GCPL_TEST_DBG_EXIT(0U);
}

void* MOCK_GSA_PLUGINMGR_API_GetMemory(GSA_MEM_TYPE mem_type, uint32_t Num)
{
    void *p_result= NULL;

    GCPL_TEST_DBG_ENTER("MOCK_GSA_PLUGINMGR_API_GetMemory");

    if(GSA_MEM_GSA_SERIALIZED_LOCATOR == mem_type)
    {
        p_result = GCPL_test_malloc(sizeof(SYSTEMLANG_ISO639_CODE));
    }
    return p_result;
    GCPL_TEST_DBG_EXIT(0U);
}

GSA_API_STATUS MOCK_GSA_PARAMMGR_ParameterBagCreateEx(GSA_PARAMETER_BAG *parambag_handle,
                                                      GSA_PARAMBAG_TYPE parambag_type)
{
    return GSA_API_STATUS_OK;
}


static void GCPL_TEST_init_term(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,param_bag_verify;
    GSA_BASIC_STATUS                  api_status;
    GSA_SEARCH_SOURCE_MASK          source_mask;
    uint32_t                        num_cri = 0;
    GSA_PARAMETER_BAG_PARAMETER          param_bag_for_test_number;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_init_term");

    Register_Mock_GSA_PLUGINMGR_API_Register(MOCK_API_GSA_PLUGINMGR_API_Register);

    status = GSA_CMDC_Plugin_Init();
    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_OK);

    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_ERROR(("GSA_PARAMMGR_API_ParameterBagCreate failed"));
        CU_ASSERT(0);
    }
    param_bag.type      = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
    param_bag.sources   = GSA_SEARCH_SOURCE_SI;
    param_bag.validity = GSA_PARAMETER_VALID;
    param_bag.data.int_value = 5;

    api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                parambag_handle,
                                                &param_bag,
                                                1 );

    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
        CU_ASSERT(0);
    }
    else
    {
        GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);
    }

    source_mask = GSA_SEARCH_SOURCE_SI;

    api_status = MOCK_GSA_PARAMMGR_GetCriteriaCount(parambag_handle,
                                                source_mask,
                                                 &num_cri);

    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_GetCriteriaCount failed"));
        CU_ASSERT(0);
    }
    else
    {
        GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_GetCriteriaCount passed num_cri = %d",num_cri));
        CU_ASSERT(1);
    }
    memset(&param_bag_for_test_number,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
    param_bag_for_test_number.type = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI;

    status = MOCK_GSA_PARAMMGR_ParameterBagGetParameter( parambag_handle,
                                                          &param_bag_for_test_number,
                                                          1);
    if(GSA_API_STATUS_OK == status)
    {
        GCPL_TEST_DBG_INFO(("GSA_PARAMMGR_API_ParameterBagGetParameter Passed for setting test ID"));
        GCPL_TEST_DBG_INFO(("values are "));
        GCPL_TEST_DBG_INFO(("type = %d",param_bag_for_test_number.type));
        GCPL_TEST_DBG_INFO(("int_value = %d",param_bag_for_test_number.data.int_value));
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_PARAMMGR_API_ParameterBagSetParameter failed for setting testID status =%d ",status));
    }

    status = GSA_CMDC_Plugin_Term();
    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_OK);

    GCPL_TEST_DBG_EXIT(0U);
}

static void GCPL_TEST_init_term_validate(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,param_bag_verify;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_SOURCE_MASK          source_mask;
    uint32_t                        num_cri = 0;
    GSA_PARAMETER_BAG_PARAMETER     param_bag_for_test_number;
    GSA_SEARCH_CONFIGURATIONS       search_config,search_config_1;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "abcd";
    SYSTEMLANG_ISO639               language;
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    SYSTEMSTRING_CompareResult      result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_init_term_validate");

    Register_Mock_GSA_PLUGINMGR_API_Register(MOCK_API_GSA_PLUGINMGR_API_Register);
    Register_Mock_GSA_PLUGINMGR_API_Deregister(MOCK_GSA_PLUGINMGR_API_Deregister);

    status = GSA_CMDC_Plugin_Init();
    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_OK);

    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_ERROR(("GSA_PARAMMGR_API_ParameterBagCreate failed"));
        CU_ASSERT(0);
    }

        /*Fill the data for setting parambag*/
    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 2U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 50U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;

    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                strlen(test_system_string_1),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                true,
                                                &test_system_string_handle_1);
    if(SYSTEMSTRING_STATUS_OK != sys_status)
    {
        GCPL_TEST_DBG_ERROR(("SYSTEMSTRING_Create failed"));
    }
    else
    {
        GCPL_TEST_DBG_INFO(("test_system_string_handle_1 systemstring handle created... handle = 0x%X",test_system_string_handle_1));
    }

    l_index++;
    test_data[l_index].type                         = GSA_PARAM_TYPE_KEYWORD;
    test_data[l_index].validity                     = GSA_PARAMETER_VALID;
    test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

    api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                parambag_handle,
                                                test_data,
                                                2 );

    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
        CU_ASSERT(0);
    }
    else
    {
        GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);
    }

    /* Please note below commented code for testing purpose Param BAG testing*/
    /*============================================================*/
#if 0
    source_mask = GSA_SEARCH_SOURCE_SI;

    api_status = MOCK_GSA_PARAMMGR_GetCriteriaCount(parambag_handle,
                                                source_mask,
                                                 &num_cri);

    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_GetCriteriaCount failed"));
        CU_ASSERT(0);
    }
    else
    {
        GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_GetCriteriaCount passed num_cri = %d",num_cri));
        CU_ASSERT(1);
    }
    memset(&param_bag_for_test_number,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
    param_bag_for_test_number.type = GSA_PARAM_TYPE_KEYWORD;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI;

    status = MOCK_GSA_PARAMMGR_ParameterBagGetParameter( parambag_handle,
                                                          &param_bag_for_test_number,
                                                          1);
    if(GSA_API_STATUS_OK == status)
    {
        GCPL_TEST_DBG_INFO(("GSA_PARAMMGR_API_ParameterBagGetParameter Passed for setting test ID"));
        GCPL_TEST_DBG_INFO(("values are "));
        GCPL_TEST_DBG_INFO(("type = %d",param_bag_for_test_number.type));
        GCPL_TEST_DBG_INFO(("system_string = %d",param_bag_for_test_number.data.string_data.string.system_string));
    }
    else
    {
        GCPL_TEST_DBG_INFO(("GSA_PARAMMGR_API_ParameterBagSetParameter failed for setting testID status =%d ",status));
    }

    sys_status = SYSTEMSTRING_Compare(test_system_string_handle_1,
                                                    (SYSTEMSTRING_Handle *)param_bag_for_test_number.data.string_data.string.system_string,
                                                    language,
                                                    &result_comp);
    if(SYSTEMSTRING_STATUS_OK != sys_status)
    {
        GCPL_TEST_DBG_INFO(("SYSTEMSTRING COMPARE failed sys_status = %d",sys_status));
        CU_ASSERT(0);
    }
    else
    {
        GCPL_TEST_DBG_INFO(("System string Compare successsfull %X",sys_status));
    }

    memset(&param_bag_for_test_number,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
    param_bag_for_test_number.type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI;
    param_bag_for_test_number.data.aggr_data.pData = &search_config_1;
    param_bag_for_test_number.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

    status = MOCK_GSA_PARAMMGR_ParameterBagGetParameter( parambag_handle,
                                                          &param_bag_for_test_number,
                                                          1);
    if(GSA_API_STATUS_OK == status)
    {
        GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagGetParameter Passed for setting test ID"));
        GCPL_TEST_DBG_INFO(("values are "));
        GCPL_TEST_DBG_INFO(("type = %d",param_bag_for_test_number.type));
        GCPL_TEST_DBG_INFO(("max_results_req = 50  = %d",search_config_1.max_results_req));
    }
    else
    {
        GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagGetParameter failed for setting testID status =%d ",status));
    }
#endif


    /*Now starts the actual validation Fnction.. JAI HIND*/

    /*--------->> Step 1 register all API requied by plugin*/
    Register_Mock_GSA_PARAMMGR_API_GetCriteriaCount(MOCK_GSA_PARAMMGR_GetCriteriaCount);
    Register_Mock_GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet(MOCK_GSA_PARAMMGR_GetCriteriaTypesSourcesSet);
    Register_Mock_GSA_PARAMMGR_API_ParameterBagGetParameter(MOCK_GSA_PARAMMGR_ParameterBagGetParameter);
    Register_Mock_GSA_PARAMMGR_API_ParameterBagDestroy(MOCK_GSA_PARAMMGR_ParameterBagDestroy);

    /*--------->> Step 2 Assuming all required APIs are registered with the MOCK
                                        a)Create Param BAG
                                        b)Set the Param bag with required feilds
                                        c)Call validtre interface in the my_f_gsa_pluginmgr_plugin_reg_info*/


    req_sources = GSA_SEARCH_SOURCE_SI;
#if 0
    if(NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCriteria_validationInterface )
    {
        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCriteria_validationInterface(parambag_handle,
                                                                                          &req_sources,
                                                                                          GSA_VALIDATION_TYPE_SEARCH);
    }
    else
    {
        GCPL_TEST_DBG_INFO(("xCriteria_validationInterface->NULL"));
    }
#endif


    if(GSA_PLUGIN_STATUS_OK == plugin_rep_ststus)
    {
        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("Failure plugin_rep_ststus = %d",plugin_rep_ststus));
        CU_ASSERT(0);
    }

    usleep(100);
    api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_ERROR(("\GSA_PARAMMGR_ParameterBagDestroy failed api_status = ox%X",api_status));
        CU_ASSERT(0);
    }
    else
    {
        GCPL_TEST_DBG_INFO(("GSA_PARAMMGR_ParameterBagDestroy passed"));
        CU_ASSERT(1);
    }

    status = GSA_CMDC_Plugin_Term();
    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_OK);

    GCPL_TEST_DBG_EXIT(0U);
}


static void GCPL_TEST_init_term_start_search(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,param_bag_verify;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_SOURCE_MASK          source_mask;
    uint32_t                        num_cri = 0;
    GSA_PARAMETER_BAG_PARAMETER     param_bag_for_test_number;
    GSA_SEARCH_CONFIGURATIONS       search_config,search_config_1;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "hello world 1";
    SYSTEMLANG_ISO639               language;
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    SYSTEMSTRING_CompareResult      result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint8_t                         lang_buf[] = { (uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_init_term_start_search");

    cmdc_pb_server_set(0);

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    do
    {
        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" GSA_PARAMMGR_API_ParameterBagCreate failed"));
            CU_ASSERT(0);
            break;
        }

        memset(&search_config, 0, sizeof(GSA_SEARCH_CONFIGURATIONS));

        /* Fill the data for setting parambag */
        /* For SERACH configuration */
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 50U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        if(SYSTEMLANG_MapIso639(lang_buf, &language) != SYSTEMLANG_STATUS_OK)
        {
            GCPL_TEST_DBG_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.int_value               = 170U;


        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    2);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        if(NULL == my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCriteria_validationInterface )
        {
            GCPL_TEST_DBG_ERROR((" xCriteria_validationInterface is NULL"));
            break;
        }
        req_sources = (GSA_SEARCH_SOURCE_SI);

        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCriteria_validationInterface(parambag_handle,
                                                                                              &req_sources,
                                                                                              GSA_VALIDATION_TYPE_SEARCH);
        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR((" Failure GSA_PLUGIN_STATUS_OK"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" Success plugin_rep_ststus = %d",plugin_rep_ststus));
        CU_ASSERT(1);

        usleep(100);

        if(NULL == my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xSearchStartInterface)
        {
            GCPL_TEST_DBG_ERROR((" xSearchStartInterface->NULL"));
            break;
        }
        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xSearchStartInterface(parambag_handle,
                                                                                              &req_sources,
                                                                                              &plugin_search_handle,
                                                                                              Cmdc_Plugin_SearchSession_Callback,
                                                                                              1);

        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR(("Failure plugin_rep_ststus = %d",plugin_rep_ststus));
            CU_ASSERT(0);
            break;
        }

        status = TEST_WaitForResponse(200);

        if(NULL == my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetrieveResultsInterface)
        {
            GCPL_TEST_DBG_ERROR((" xRetrieveResultsInterface->NULL"));
            break;
        }
        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetrieveResultsInterface(g_search_handle,
                                                                                                              0,
                                                                                                              &g_num_results,
                                                                                                              &output_result_list);

        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR((" Failure xRetrieveResultsInterface = %d",plugin_rep_ststus));
            CU_ASSERT(0);
            break;
        }

        sys_status = SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)output_result_list,&num_nodes_plugin_list );
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GCPL_TEST_DBG_ERROR((" Failure SYSTEMUTIL_DLIST_Count = %d",plugin_rep_ststus));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" From Callback Num_Results = %d",g_num_results));
        GCPL_TEST_DBG_INFO((" From SYSTEMUTIL Num_Results = %d",num_nodes_plugin_list));

        for(node = 0;node < num_nodes_plugin_list;node++)
        {
            sys_status = SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)output_result_list,
                                                      &temp_node);
            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                GCPL_TEST_DBG_ERROR((" Failure SYSTEMUTIL_DLIST_RemoveFirst = %d",sys_status));
                CU_ASSERT(0);
                break;
            }

            cmdc_data = (GSA_RESULT_ELEM*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)temp_node);
            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                GCPL_TEST_DBG_ERROR((" Failure SYSTEMUTIL_DLIST_NodeGet = %d",sys_status));
                CU_ASSERT(0);
                break;
            }
            if(cmdc_data == NULL)
                break;

            GCPL_TEST_DBG_INFO((" DATA_TYPE = %d",cmdc_data->type));
            if((cmdc_data->type) == GSA_RESULT_ELEM_TYPE_SI_EVENT)
            {
                if(cmdc_data->elem.si_info.result_name.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                {
                    sys_status = test_cmdc_GetStringFromHandle(cmdc_data->elem.si_info.result_name.string.system_string,&sys_str_val);
                    GCPL_TEST_DBG_INFO((" SI_Data->System_String = %s",sys_str_val));
                }
                else
                    GCPL_TEST_DBG_INFO((" SI_Data->Plain_String = %s",cmdc_data->elem.si_info.result_name.string.plain_string));

                GCPL_TEST_DBG_INFO((" SI_Data->Duration = %d",cmdc_data->elem.si_info.duration));
                GCPL_TEST_DBG_INFO((" SI_Data->price = %d",cmdc_data->elem.si_info.price));
                GCPL_TEST_DBG_INFO((" SI_Data->series_id = %d",cmdc_data->elem.si_info.series_id));
                GCPL_TEST_DBG_INFO((" SI_Data->parental_rating = %s",cmdc_data->elem.si_info.parental_rating));
                GCPL_TEST_DBG_INFO((" SI_Data->season_num = %d",cmdc_data->elem.si_info.season_num));
                GCPL_TEST_DBG_INFO((" SI_Data->genre = %d",cmdc_data->elem.si_info.genre));
                GCPL_TEST_DBG_INFO((" SI_Data->subgenre = %d",cmdc_data->elem.si_info.sub_genre));
                GCPL_TEST_DBG_INFO((" SI_Data->date = %d",cmdc_data->elem.si_info.date));
                GCPL_TEST_DBG_INFO((" SI_Data->episode_num = %d",cmdc_data->elem.si_info.episode_num));
                GCPL_TEST_DBG_INFO((" SI_Data->star_rating = %d",cmdc_data->elem.si_info.star_rating));
                GCPL_TEST_DBG_INFO((" SI_Data->date = %d",cmdc_data->elem.si_info.date));
                GCPL_TEST_DBG_INFO((" SI_Data->epg_info_bits = %s",cmdc_data->elem.si_info.epg_info_bits));
                GCPL_TEST_DBG_INFO((" SI_Data->start_time = %d",cmdc_data->elem.si_info.start_time));
                GCPL_TEST_DBG_INFO((" SI_Data->year_of_release = %d",cmdc_data->elem.si_info.year_of_release));
                GCPL_TEST_DBG_INFO((" SI_Data->content = %d",cmdc_data->elem.si_info.content));
            }
            else
            {
                GCPL_TEST_DBG_INFO((" Undefined SOURCE"));
            }
        }
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            break;
        }

        /* Close the search */
        if (NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseSearchInterface)
        {
            GCPL_TEST_DBG_INFO(("Close search"));
            plugin_rep_ststus =
                my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseSearchInterface(plugin_search_handle);
            CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
        }
        sleep(2);

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    GCPL_TEST_DBG_EXIT(0U);
}



static void GCPL_TEST_term_noInit(void)
{
    GSA_CMDC_PLUGIN_API_STATUS status;

    CMDC_TEST_DECLARE_FUNC(("GCPL_TEST_term_noInit"));

    status = GSA_CMDC_Plugin_Term();
    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_NOT_OK);
    CMDC_TEST_DEBUG(("GSA_CMDC_Plugin_Term failed"));

    CMDC_TEST_FUNC_EXIT(0);
}


static void GCPL_TEST_init_termTwice(void)
{
    SYSTEM_STATUS status;

    CMDC_TEST_DECLARE_FUNC(("GCPL_TEST_init_termTwice"));

    status = GSA_CMDC_Plugin_Init();
    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_OK);
    CMDC_TEST_DEBUG(("GSA_CMDC_Plugin_Init success"));

    status = GSA_CMDC_Plugin_Term();
    CU_ASSERT_EQUAL (status, GSA_CMDC_PLUGIN_API_STATUS_OK);
    CMDC_TEST_DEBUG(("GSA_CMDC_Plugin_Term success"));

    status = GSA_CMDC_Plugin_Term();
    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_NOT_OK);
    CMDC_TEST_DEBUG(("GSA_CMDC_Plugin_Term success"));
    CMDC_TEST_FUNC_EXIT (0);
}

static void GCPL_TEST_Register_Diregister(void)
{
    GSA_CMDC_PLUGIN_API_STATUS status;

    CMDC_TEST_DECLARE_FUNC(("GCPL_TEST_init_term"));

    status = GSA_CMDC_Plugin_Init();
    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_OK);
    CMDC_TEST_DEBUG(("GSA_CMDC_Plugin_Init success"));

//    Register_Mock_GSA_PLUGINMGR_API_Register();

    status = GSA_CMDC_Plugin_Term();
    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_OK);
    CMDC_TEST_DEBUG(("GSA_CMDC_Plugin_Term success"));

    CMDC_TEST_FUNC_EXIT(0);
}


static void GCPL_TEST_Register_GSA_Mocks()
{
    (void) sem_init(&f_cmdc_plugin_v2_sem, 0, 0U);
    Register_Mock_GSA_PLUGINMGR_API_Register(MOCK_API_GSA_PLUGINMGR_API_Register);
    Register_Mock_GSA_PLUGINMGR_API_Deregister(MOCK_GSA_PLUGINMGR_API_Deregister);
    Register_Mock_GSA_PARAMMGR_API_GetCriteriaCount(MOCK_GSA_PARAMMGR_GetCriteriaCount);
    Register_Mock_GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet(MOCK_GSA_PARAMMGR_GetCriteriaTypesSourcesSet);
    Register_Mock_GSA_PARAMMGR_API_ParameterBagGetParameter(MOCK_GSA_PARAMMGR_ParameterBagGetParameter);
    Register_Mock_GSA_PARAMMGR_API_ParameterBagDestroy(MOCK_GSA_PARAMMGR_ParameterBagDestroy);
    Register_Mock_GSA_API_GetResultElement(MOCK_GSA_API_GetResultElement);
    Register_Mock_GSA_API_DestroyResultElement(MOCK_GSA_API_DestroyResultElement);
    Register_Mock_GSA_PLUGINMGR_API_GetMemory(MOCK_GSA_PLUGINMGR_API_GetMemory);
    Register_Mock_GSA_PARAMMGR_API_ParameterBagCreateEx(MOCK_GSA_PARAMMGR_ParameterBagCreateEx);
    Register_Mock_GSA_PARAMMGR_API_ParameterBagSetParameter(MOCK_GSA_PARAMMGR_ParameterBagSetParameter);
}


static GSA_PLUGIN_STATUS GCPL_TEST_PrepareMemory(void)
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    SYSTEMCONFIG_HANDLE config_handle;

    /* Memory pool details */
    char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t poolNameLen = (uint32_t) MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t poolFlags = 0U;
    uint32_t systemutil_ExtraMemory = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_PrepareMemory");

    /* Read all the values I need from the config file first... */
    if (SYSTEMCONFIG_OpenFile("gcpl_test.cfg", &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        GCPL_TEST_DBG_ERROR(("GCPL tests : SYSTEMCONFIG_OpenFile Failed"));
        status = GSA_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        /* --- Memory pool stuff --- */

        /* What's my memory pool? */
        if (SYSTEMCONFIG_GetStringValue(config_handle, "memory_pool", "pool_name", &poolNameLen, poolName) != SYSTEMCONFIG_STATUS_OK)
        {
            status = GSA_PLUGIN_STATUS_NOT_OK;
        }

        /* And do we need any memory pool flags? */
        if (SYSTEMCONFIG_GetIntegerValue(config_handle, "memory_pool", "pool_flags", &poolFlags) != SYSTEMCONFIG_STATUS_OK)
        {
            status = GSA_PLUGIN_STATUS_NOT_OK;
        }

        /* Extra memory for systemutil thread */

        if (SYSTEMCONFIG_GetIntegerValue(config_handle, "memory_pool", "systemutil_extramemory", &systemutil_ExtraMemory) != SYSTEMCONFIG_STATUS_OK)
        {
            status = GSA_PLUGIN_STATUS_NOT_OK;
        }

        /* --- Close up... --- */
        /* We're done here - Close up the file */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            status = GSA_PLUGIN_STATUS_NOT_OK;
        }
    }

    if (status != GSA_PLUGIN_STATUS_OK)
    {
        GCPL_TEST_DBG_ERROR(("GCPL tests : Failed to read the values from config file, cannot create gcpl test mempool"));
    }
    else
    {
        SYSTEM_STATUS memman_status = MEMMAN_API_STATUS_OK;

        memman_status = MEMMAN_API_MemoryPoolCreateP(&f_gcpl_test_mem_pool_handle,
                                                     poolName,
                                                     poolFlags,
                                                     NULL,
                                                     systemutil_ExtraMemory,
                                                     (uint32_t) MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                     0U);

        if ((memman_status != MEMMAN_API_STATUS_OK) &&
            (memman_status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
            GCPL_TEST_DBG_ERROR(("GCPL tests : MEMMAN_API_MemoryPoolCreateP Failed for creating gcpl test mempool"));
            status = GSA_PLUGIN_STATUS_NOT_OK;
        }
    }

    return status;
    GCPL_TEST_DBG_EXIT(status);
}

static void *GCPL_TEST_ThreadMalloc(uint32_t size)
{
    GCPL_TEST_DBG_ENTER("GCPL_TEST_ThreadMalloc");

    GCPL_TEST_DBG_INFO(("memory allocat size %d", size));
    return MEMMAN_API_AllocStaticP(f_gcpl_test_mem_pool_handle, size);

    GCPL_TEST_DBG_EXIT(0U);
}


/**  @brief free function passed to SYSTEMUTIL for thread destruction
 *	 @param[in] ptr
 *	 @return SYSTEM_STATUS
 */
static SYSTEM_STATUS GCPL_TEST_ThreadFree(void *ptr)
{
    GCPL_TEST_DBG_ENTER("GCPL_TEST_ThreadFree");

    GCPL_TEST_DBG_INFO(("Inside GCPL_TEST_ThreadFree"));
    return MEMMAN_API_FreeStaticP(f_gcpl_test_mem_pool_handle, ptr);

    GCPL_TEST_DBG_EXIT(0U);
}


/**  @brief DIAG function passed to SYSTEMUTIL for thread related messages.
 *	 @param[in] msg.
 *	 @return 0
 */
static int GCPL_TEST_Thread_PrintMsg(char *msg)
{
    GCPL_TEST_DBG_ENTER("GCPL_TEST_Thread_PrintMsg");

    GCPL_TEST_DBG_INFO(("GCPL_TEST_Thread_PrintMsg %s", msg));
    return 0;

    GCPL_TEST_DBG_EXIT(0U);
}

/**  @brief DIAG function passed to SYSTEMUTIL for thread related error messages.
*   @param[in] msg.
*   @return 0
*/
static int GCPL_TEST_Thread_PrintError(char *msg)
{
    GCPL_TEST_DBG_ENTER("GCPL_TEST_Thread_PrintError");

    GCPL_TEST_DBG_INFO(("GCPL_TEST_Thread_PrintError %s", msg));
    return 0;

    GCPL_TEST_DBG_EXIT(0U);
}

static void *GCPL_mainTestThread(void * args)
{
    GCPL_TEST_DBG_ENTER("GCPL_mainTestThread");

    GCPL_TEST_DBG_INFO(("Inside GCPL_mainTestThread"));
    return 0;

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_memory_init(void)
{
    SYSTEM_STATUS     status;
    static SYSTEMUTIL_CTX_Context ctx;
    GSA_PLUGIN_STATUS gcpl_status = GSA_PLUGIN_STATUS_NOT_OK;

    CMDC_TEST_DECLARE_FUNC(("GCPL_TEST_memory_init"));

    status = MEMMAN_Init();

    if(MEMMAN_API_STATUS_OK != status)
    {
        GCPL_TEST_DBG_ERROR(("GCPL tests : MEMMAN_Init failed"));
    }
    else
    {
        gcpl_status = GCPL_TEST_PrepareMemory();

        if(GSA_PLUGIN_STATUS_OK != gcpl_status)
        {
            GCPL_TEST_DBG_ERROR(("GCPL tests : GCPL_TEST_PrepareMemory failed"));
        }
        else
        {
            if (DIAG_LOG_RegisterTraceSegment("GCPL_TEST", (uint32_t)strlen((const char *)"GCPL_TEST"), NULL, &g_gcpl_diag_test_id) != DIAG_LOG_STATUS_SUCCESS)
            {
                GCPL_TEST_DBG_ERROR(("DIAG_LOG_RegisterTraceSegment failed"));
            }

            /* Create a thread for GCPL tests using SYSTEMUTIL */
            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Init())
            {
                GCPL_TEST_DBG_ERROR(("GCPL tests : SYSTEMUTIL_THR_Init failed"));
            }
            else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&ctx,
                                                                          GCPL_TEST_ThreadMalloc,
                                                                          GCPL_TEST_ThreadFree,
                                                                          GCPL_TEST_Thread_PrintMsg,
                                                                          GCPL_TEST_Thread_PrintError))
            {
                GCPL_TEST_DBG_ERROR(("GCPL tests : SYSTEMUTIL_CTX_ContextCreate failed"));
            }
            else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&GCPL_TEST_MAIN_THREAD, "gcpl_test.cfg", "GCPL_MAIN_THREAD"))
            {
                GCPL_TEST_DBG_ERROR(("GCPL tests : SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed"));
            }
            else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(&GCPL_TEST_MAIN_THREAD, SYSTEMUTIL_THR_STATE_JOINABLE))
            {
                GCPL_TEST_DBG_ERROR(("GCPL tests : SYSTEMUTIL_THR_SetDetachState failed"));
            }
            else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(&GCPL_TEST_MAIN_THREAD, "GCPL_TEST_MAIN_THREAD", GCPL_mainTestThread, NULL, ctx))
            {
                GCPL_TEST_DBG_ERROR(("GCPL tests : SYSTEMUTIL_THR_Create failed"));
            }
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
}

void GCPL_TEST_init(void)
{
    GSA_CMDC_PLUGIN_API_STATUS status;

    CMDC_TEST_DECLARE_FUNC(("GCPL_TEST_init"));

    /* Register all the required API */
    GCPL_TEST_Register_GSA_Mocks();

    status = GSA_CMDC_Plugin_Init();

    GCPL_TEST_DBG_INFO(("Now waiting for Init"));
    (void) sem_wait(&f_cmdc_plugin_v2_sem);

    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_OK);

    CMDC_TEST_FUNC_EXIT(0);
}

void GCPL_TEST_term(void)
{
    GSA_CMDC_PLUGIN_API_STATUS status;
    uint32_t poolfree;

    CMDC_TEST_DECLARE_FUNC(("GCPL_TEST_term"));
    
    status = GSA_CMDC_Plugin_Term();
    CU_ASSERT_EQUAL(status, GSA_CMDC_PLUGIN_API_STATUS_OK);

    sleep(2);

    GCPL_TEST_DBG_INFO(("semaphore is destroyed"));
    (void)sem_destroy(&f_cmdc_plugin_v2_sem);

    CMDC_TEST_FUNC_EXIT(0);
}

void GCPL_TEST_memory_term(void)
{
    SYSTEM_STATUS     status;
    uint32_t mainexit_value;
    uint32_t *p_mainexit_value = &mainexit_value;

    CMDC_TEST_DECLARE_FUNC(("GCPL_TEST_memory_term"));

    (void) SYSTEMUTIL_THR_Join(&GCPL_TEST_MAIN_THREAD, (void **) &p_mainexit_value);

    status = MEMMAN_API_MemoryPoolDestroyP(f_gcpl_test_mem_pool_handle);

    if(status == MEMMAN_API_STATUS_OK)
    {
        GCPL_TEST_DBG_INFO(("GCPL tests : MEMMAN_API_MemoryPoolDestroyP Successfull"));
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GCPL tests : Error in MEMMAN_API_MemoryPoolDestroyP"));
    }

    status = MEMMAN_API_Term();

    if(MEMMAN_API_STATUS_OK != status)
    {
        GCPL_TEST_DBG_ERROR(("GCPL tests : MEMMAN_API_Term failed"));
    }

    /* Terminate Diag */
    if (DIAG_LOG_UnregisterTraceSegment(g_gcpl_diag_test_id) != DIAG_LOG_STATUS_SUCCESS)
    {
        GCPL_TEST_DBG_ERROR(("DIAG_LOG_UnregisterTraceSegment failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

