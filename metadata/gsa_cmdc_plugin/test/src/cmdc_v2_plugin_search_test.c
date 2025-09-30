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
*  Project Name        : GSA CMDC V2 Plugin
*  Task/Module Name    : GSA CMDC V2 Plugin Search Test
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

#include "cmdc_test.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "CUnit.h"

#include "gsa.h"
#include "gsa_api.h"
#include "gsa_plugin.h"
#include "gsa_cmdc_plugin.h"
#include "gsa_cmdc_plugin_int.h"
#include "gsa_cmdc_plugin_cfg.h"

#include "cmdc_v2_plugin_test.h"

/*Mock API Definitions*/
/*=============================================================================================*/

extern MEMMAN_API_MemoryPoolHandle *f_gsa_cmdc_plugin_mempoolhandle;
extern GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetClassIdUsageType(const GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO *cfg_info);
/* User Context Structures */
typedef struct
{
    GSA_PLUGIN_SEARCH_HANDLE search_handle;
    uint32_t num_results;
}START_SEARCH_USER_CTX;

typedef struct
{
    GSA_PLUGIN_SEARCH_STATUS search_status;
}STOP_SEARCH_USER_CTX;


CU_ErrorCode GCPL_TEST_search_int_filter_set_lang_config_cunit(void)
{
    GCPL_TEST_search_int_filter_set_lang_config();
}

CU_ErrorCode GCPL_TEST_search_int_filter_set_lang_string_cunit(void)
{
    GCPL_TEST_search_int_filter_set_lang_string();
}

CU_ErrorCode GCPL_TEST_search_int_sub_genre_filter_cunit(void)
{
    GCPL_TEST_search_int_sub_genre_filter();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_cunit(void)
{
    GCPL_TEST_search_int_filter_sort_relevancy();
}
CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_search_origin_classid_cunit(void){
    GCPL_TEST_search_int_filter_sort_relevancy_search_origin_locator();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_search_origin_classid_canal_cunit(void){
    GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO config;
    config.class_id_usage_type = GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE_TYPE_FILTER;
    GSA_CMDC_Plugin_SetClassIdUsageType(&config);
    GCPL_TEST_search_int_filter_sort_relevancy_search_origin_locator();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_classid_cunit(void){
    GCPL_TEST_search_int_filter_locator_classId();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_classid_canal_cunit(void){
    GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO config;
    config.class_id_usage_type = GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE_TYPE_FILTER;
    GSA_CMDC_Plugin_SetClassIdUsageType(&config);
    GCPL_TEST_search_int_filter_locator_classId();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_search_origin_library_cunit(void)
{
    GCPL_TEST_search_int_filter_sort_relevancy_search_origin_library();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_headend_specific_cunit(void)
{
    GCPL_TEST_search_int_filter_sort_relevancy_headend_specific();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_start_time_cunit(void)
{
    GCPL_TEST_search_int_filter_sort_start_time();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_result_name_cunit(void)
{
    GCPL_TEST_search_int_filter_sort_result_name();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_result_name_source_dvr_cunit(void)
{
    GCPL_TEST_search_int_filter_sort_result_name_source_dvr();
}

CU_ErrorCode GCPL_TEST_search_string_filter_result_name_cunit(void)
{
    GCPL_TEST_search_string_filter_result_name();
}

CU_ErrorCode GCPL_TEST_search_string_filter_keyword_sort_cunit(void)
{
    GCPL_TEST_search_string_filter_keyword_sort();
}

CU_ErrorCode GCPL_TEST_search_string_filter_synopsis_sort_cunit(void)
{
    GCPL_TEST_search_string_filter_synopsis_sort();
}

CU_ErrorCode GCPL_TEST_search_string_filter_title_sort_cunit(void)
{
    GCPL_TEST_search_string_filter_title_sort();
}

CU_ErrorCode GCPL_TEST_Set_locator_SI_SEARCH_cunit(void)
{
    GCPL_TEST_Set_locator_SI_SEARCH();
}

CU_ErrorCode GCPL_TEST_search_sources_cunit(void)
{
    GCPL_TEST_search_sources();
}

CU_ErrorCode GCPL_TEST_set_search_configuration_only_cunit(void)
{
    GCPL_TEST_set_search_configuration_only();
}

CU_ErrorCode GCPL_TEST_search_int_string_filter_cunit(void)
{
    GCPL_TEST_search_int_string_filter();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_primary_cunit(void)
{
    GCPL_TEST_search_int_filter_sort_relevancy_primary();
}

CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_invalid_cunit(void)
{
    GCPL_TEST_search_int_filter_sort_relevancy_invalid();
}

CU_ErrorCode GCPL_TEST_search_set_int_filter_check_results_cunit(void)
{
    GCPL_TEST_search_set_int_filter_check_results();
}

CU_ErrorCode GCPL_TEST_Start_Stop_SEARCH_cunit(void)
{
    GCPL_TEST_Start_Stop_SEARCH();
}

CU_ErrorCode GCPL_TEST_negative_Start_complete_Stop_SEARCH_cunit(void)
{
    GCPL_TEST_negative_Start_complete_Stop_SEARCH();
}

CU_ErrorCode GCPL_TEST_search_int_filter_check_availability_status_cunit(void)
{
    GCPL_TEST_search_int_filter_check_availability_status();
}

/*=============================================================================================*/

/* Helper functions */

static void GCPL_TEST_Process_DList (GSA_RESULT_SYSTEM_DLIST pResult_list)
{
    SYSTEMUTIL_DLIST_ListNode_t temp_node;
    GSA_RESULT_PARAM_VALUE      *pResult  = NULL;
    uint32_t                    nb_nodes_plugin_list = 0U;
    uint32_t                    node_index = 0U;
    SYSTEM_STATUS               sys_status;
    GSA_RESULT_ELEM             *cmdc_data = NULL;
    uint8_t                     *sys_str_val = NULL;
    GSA_PARAMETER_BAG_PARAMETER param = {0};

    GCPL_TEST_DBG_ENTER("GCPL_TEST_Process_DList");

	if( NULL == pResult_list ) {
		CU_ASSERT(0);
		GCPL_TEST_DBG_EXIT(0U);
	}

    do
    {
        sys_status = SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)pResult_list,&nb_nodes_plugin_list );
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GCPL_TEST_DBG_ERROR((" Failure SYSTEMUTIL_DLIST_Count = %d",sys_status));
            CU_ASSERT(0);
            break;
        }

        GCPL_TEST_DBG_INFO((" From SYSTEMUTIL Num_Results = %d",nb_nodes_plugin_list));

        for(node_index = 0; node_index < nb_nodes_plugin_list; node_index++)
        {
            sys_status = SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)pResult_list,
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
            {
                break;
            }

            GCPL_TEST_DBG_INFO((" DATA_TYPE = %d",cmdc_data->type));
            if((cmdc_data->type) == GSA_RESULT_ELEM_TYPE_SI_EVENT)
            {
                if(cmdc_data->elem.si_info.result_name.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                {
                    sys_status = test_cmdc_GetStringFromHandle(cmdc_data->elem.si_info.result_name.string.system_string,&sys_str_val);
                    GCPL_TEST_DBG_INFO((" SI_Data->System_String = %s",sys_str_val));

                    if(sys_str_val != NULL)
                    {
                        free(sys_str_val);
                        sys_str_val = NULL;
                    }
                }
                else
                GCPL_TEST_DBG_INFO((" SI_Data->Plain_String = %s",cmdc_data->elem.si_info.result_name.string.plain_string));

                GCPL_TEST_DBG_INFO((" SI_Data->Duration = %d",cmdc_data->elem.si_info.duration));
                GCPL_TEST_DBG_INFO((" SI_Data->price = %d",cmdc_data->elem.si_info.price));
                GCPL_TEST_DBG_INFO((" SI_Data->series_id = %d",cmdc_data->elem.si_info.series_id));
                GCPL_TEST_DBG_INFO((" SI_Data->parental_rating = %d",cmdc_data->elem.si_info.parental_rating));
                GCPL_TEST_DBG_INFO((" SI_Data->season_num = %d",cmdc_data->elem.si_info.season_num));
                GCPL_TEST_DBG_INFO((" SI_Data->genre = %d",cmdc_data->elem.si_info.genre));
                GCPL_TEST_DBG_INFO((" SI_Data->subgenre = %d",cmdc_data->elem.si_info.sub_genre));
                GCPL_TEST_DBG_INFO((" SI_Data->date = %d",cmdc_data->elem.si_info.date));
                GCPL_TEST_DBG_INFO((" SI_Data->episode_num = %d",cmdc_data->elem.si_info.episode_num));
                GCPL_TEST_DBG_INFO((" SI_Data->star_rating = %d",cmdc_data->elem.si_info.star_rating));
                GCPL_TEST_DBG_INFO((" SI_Data->date = %d",cmdc_data->elem.si_info.date));
                GCPL_TEST_DBG_INFO((" SI_Data->epg_info_bits = %d",cmdc_data->elem.si_info.epg_info_bits));
                GCPL_TEST_DBG_INFO((" SI_Data->start_time = %d",cmdc_data->elem.si_info.start_time));
                GCPL_TEST_DBG_INFO((" SI_Data->year_of_release = %d",cmdc_data->elem.si_info.year_of_release));
                GCPL_TEST_DBG_INFO((" SI_Data->content = %d",cmdc_data->elem.si_info.content));

                param.type      = GSA_PARAM_TYPE_ENTITLEMENT_STATUS;
                param.validity  = GSA_PARAMETER_INVALID;
                param.sources   = GSA_SEARCH_SOURCE_ALL;

                if(GSA_API_STATUS_OK == GSA_PARAMMGR_API_ParameterBagGetParameter (cmdc_data->elem.si_info.extended_info,&param,1))
                {
                    GCPL_TEST_DBG_INFO(("\nGSA_PARAMMGR_API_ParameterBagGetParameter Passed for setting test ID"));
                    GCPL_TEST_DBG_INFO(("\nvalues are \n"));
                    GCPL_TEST_DBG_INFO(("type = %d\n",param.type));
                    GCPL_TEST_DBG_INFO(("Source = 0x%X\n",param.sources));
                    GCPL_TEST_DBG_INFO(("Validity = %d\n",param.validity));
                    GCPL_TEST_DBG_INFO(("entitlement status = %d\n",param.data.int_value));
                }


                

            }
            else
            {
                GCPL_TEST_DBG_ERROR((" Undefined SOURCE"));
            }

            sys_status = SYSTEMUTIL_DLIST_NodeDestroy(temp_node);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                GCPL_TEST_DBG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed status = %d", sys_status));
                CU_ASSERT(0);
                break;
            }
        }

        sys_status = SYSTEMUTIL_DLIST_Destroy(pResult_list);

        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GCPL_TEST_DBG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed status = %d", sys_status));
            CU_ASSERT(0);
            break;
        }
    }while(0);

    GCPL_TEST_DBG_EXIT(0U);
}


static void GCPL_TEST_validate_criteria(GSA_PARAMETER_BAG criteria_bag,
                                                   GSA_SEARCH_SOURCE *psources,
                                                   GSA_VALIDATION_TYPE validation_type)
{
    GSA_PLUGIN_STATUS      plugin_rep_ststus;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_validate_criteria");

    if(NULL == my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCriteria_validationInterface )
    {
        GCPL_TEST_DBG_ERROR((" xCriteria_validationInterface is NULL"));
        CU_ASSERT(0);
    }
    else
    {
        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCriteria_validationInterface(criteria_bag,
                                                                                                  psources,
                                                                                                  validation_type);
        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR((" Failure GSA_PLUGIN_STATUS_OK"));
            CU_ASSERT(0);
        }
        else
        {
            GCPL_TEST_DBG_INFO((" Success plugin_rep_ststus = %d",plugin_rep_ststus));
            CU_ASSERT(1);
        }
    }

    GCPL_TEST_DBG_EXIT(0U);
}

static void GCPL_TEST_start_search(GSA_PARAMETER_BAG criteria_bag,
                                               GSA_SEARCH_SOURCE search_source,
                                               GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                               GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                               GSA_PLUGIN_USER_CTX user_ctxt)
{
    GSA_PLUGIN_STATUS      plugin_rep_ststus;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_start_search");

    if(NULL == my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xSearchStartInterface)
    {
        GCPL_TEST_DBG_ERROR((" xSearchStartInterface->NULL"));
        CU_ASSERT(0);
    }
    else
    {
        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xSearchStartInterface(criteria_bag,
                                                                                                  search_source,
                                                                                                  pSearch_handle,
                                                                                                  status_notify_cb,
                                                                                                  user_ctxt);

        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR(("Failure plugin_rep_ststus = %d",plugin_rep_ststus));
            CU_ASSERT(0);
        }
    }

    GCPL_TEST_DBG_EXIT(0U);
}

static void GCPL_TEST_retrieve_results(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                   uint32_t retrieval_index,
                                                   uint32_t* pNum_elems,
                                                   GSA_RESULT_SYSTEM_DLIST *output_result_list)
{
    GSA_PLUGIN_STATUS      plugin_rep_ststus;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_retrieve_results");
	memset(output_result_list,0,sizeof(GSA_RESULT_SYSTEM_DLIST));
    if(NULL == my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetrieveResultsInterface)
    {
        GCPL_TEST_DBG_ERROR((" xRetrieveResultsInterface->NULL"));
        CU_ASSERT(0);
    }
    else
    {
        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetrieveResultsInterface(search_handle,
                                                                                                              retrieval_index,
                                                                                                              pNum_elems,
                                                                                                              output_result_list);

        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR((" Failure xRetrieveResultsInterface = %d",plugin_rep_ststus));
            CU_ASSERT(0);
        }
    }

    GCPL_TEST_DBG_EXIT(0U);
}

static void GCPL_TEST_close_search(GSA_PLUGIN_SEARCH_HANDLE search_handle)
{
    GSA_PLUGIN_STATUS      plugin_rep_ststus;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_close_search");

    /* Close the search */
    if (NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseSearchInterface)
    {
        GCPL_TEST_DBG_INFO(("Close search"));

        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseSearchInterface(search_handle);
        CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("xCloseSearchInterface->NULL"));
        CU_ASSERT(0);
    }

    GCPL_TEST_DBG_EXIT(0U);
}

/*=============================================================================================*/

/* Callback */
static GSA_PLUGIN_STATUS GCPL_TEST_SearchSession_Callback(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                       GSA_PLUGIN_SEARCH_STATUS search_status,
                                       uint32_t num_results,
                                       GSA_PLUGIN_USER_CTX user_ctxt)
{
    bool post_flag = false;
    START_SEARCH_USER_CTX *user_ctx_payload = (START_SEARCH_USER_CTX *)user_ctxt;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_SearchSession_Callback");

    switch(search_status)
    {
        case GSA_PLUGIN_SEARCH_STATUS_COMPLETED:
            user_ctx_payload->search_handle = search_handle;
            user_ctx_payload->num_results = num_results;
            post_flag = true;
            GCPL_TEST_DBG_INFO(("Response Succesfully downloaded and search_handle = %lu",user_ctx_payload->search_handle));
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
        GCPL_TEST_DBG_ERROR(("Will not post semaphore, waiting for complete status"));
    }
    GCPL_TEST_DBG_EXIT(0U);
    return GSA_PLUGIN_STATUS_OK;
}

GSA_PLUGIN_STATUS GCPL_TEST_StopSearchSession_Callback(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                       GSA_PLUGIN_SEARCH_STATUS search_status,
                                       GSA_PLUGIN_USER_CTX user_ctxt)
{
    bool post_flag = false;
    STOP_SEARCH_USER_CTX *user_ctx_payload = (STOP_SEARCH_USER_CTX *)user_ctxt;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_StopSearchSession_Callback");

    user_ctx_payload->search_status = search_status;

    switch(search_status)
    {
        case GSA_PLUGIN_SEARCH_STATUS_FAILED:
            GCPL_TEST_DBG_INFO(("Response Failed"));
            post_flag = true;
            break;

        case GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED:
            GCPL_TEST_DBG_INFO(("SEARCH Interrupted"));
            post_flag = true;
            break;
    }
    if( true == post_flag)
    {
       (void)sem_post(&sync_semaphore);
    }
    else
    {
        GCPL_TEST_DBG_INFO(("search_status = %d",search_status));
        GCPL_TEST_DBG_ERROR(("Will not post semaphore, waiting for interrupted status"));
    }
    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_search_int_filter_set_lang_config(void)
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
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "P";
    SYSTEMLANG_ISO639               language = SYSTEMLANG_ANY;
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_set_lang_config");

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    cmdc_pb_server_set(0);

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

    do
    {
        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" GSA_PARAMMGR_API_ParameterBagCreate failed"));
            CU_ASSERT(0);
            break;
        }

        memset(&search_config, 0, sizeof(GSA_SEARCH_CONFIGURATIONS));

        /*Create system_string*/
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

        /* Fill the data for setting parambag */
        /* For SERACH configuration */
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.search_string_info.string_fields      = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
		
        search_config.search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.search_string_info.search_string.string.system_string = test_system_string_handle_1;
        

        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.int_value               = 0U;

 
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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if(SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status,SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_int_filter_set_lang_string(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PARAMETER_BAG_PARAMETER     param_bag,param_bag_verify;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_SOURCE_MASK          source_mask;
    uint32_t                        num_cri = 0;
    GSA_PARAMETER_BAG_PARAMETER     param_bag_for_test_number;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "P";
    SYSTEMLANG_ISO639               language = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_set_lang_string");

    poolfree = GCPL_TEST_check_memleak();

   GCPL_TEST_Set_RegionID();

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

        /*Create system_string*/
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

        /* Fill the data for setting parambag */
        /* For SERACH configuration */
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.search_string_info.string_fields      = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_config.search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.search_string_info.search_string.string.system_string = test_system_string_handle_1;
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);


        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    1);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if(SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status,SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_search_int_sub_genre_filter(void)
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
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_sub_genre_filter");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_SUB_GENRE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.int_value               = 9U;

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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            free(start_user_ctxt);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_search_int_filter_sort_relevancy(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    SYSTEMSTRING_CompareResult      result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    GSA_LOCATOR                     *searchloc;
    uint8_t                         classifid[15] = "1073741825";
    SYSTEMLOCATOR_Handle            loc_handle;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "P";
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST         output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_sort_relevancy");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RELEVANCY;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_KEYWORD;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_SEARCH_ORIGIN;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.int_value               = GSA_SEARCH_ORIGIN_STORE;

        l_index++;

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &loc_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
        else if (SYSTEMLOCATOR_SetStringProperty(loc_handle, SYSTEMLOCATOR_PROPID_S_CRID_URI, classifid) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
        
        searchloc = GCPL_test_malloc(sizeof(GSA_LOCATOR));

        memset(searchloc, 0, sizeof(GSA_LOCATOR));

        searchloc->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        searchloc->locator.locator_handle = loc_handle;

        test_data[l_index].type                         = GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData         = searchloc;
        test_data[l_index].data.aggr_data.data_len      = sizeof(GSA_LOCATOR);

        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    4);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        GCPL_test_free(searchloc);

        req_sources = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if(SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status,SYSTEMSTRING_STATUS_OK);
        }

        if(SYSTEMLOCATOR_NULL_HANDLE != loc_handle)
        {
            sys_status = SYSTEMLOCATOR_Delete(loc_handle);
            CU_ASSERT_EQUAL(sys_status,SYSTEMLOCATOR_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_int_filter_locator_classId(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    SYSTEMSTRING_CompareResult      result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "P";
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;
    SYSTEMLOCATOR_Handle            loc_handle;
    GSA_LOCATOR                     *searchloc;
    uint32_t                        classifid = 1U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_locator_classId");

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    cmdc_pb_server_set(0);

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

       

        test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.int_value               = 0U;


        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);
        l_index ++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_PERSON_TITLE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_SEARCH_ORIGIN;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.int_value               = GSA_SEARCH_ORIGIN_STORE;
 
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_PDL_CLASSIFICATION_ITEM, &loc_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(loc_handle, SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID, classifid) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
      
        searchloc = GCPL_test_malloc(sizeof(GSA_LOCATOR));

        memset(searchloc, 0, sizeof(GSA_LOCATOR));

        searchloc->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        searchloc->locator.locator_handle = loc_handle;

        l_index++;
        test_data[l_index].type                   = GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR;
        test_data[l_index].validity               = GSA_PARAMETER_VALID;
        test_data[l_index].sources                = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData   = searchloc;
        test_data[l_index].data.aggr_data.data_len= sizeof(GSA_LOCATOR);


        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    5);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);
        GCPL_test_free(searchloc);

        req_sources = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if(SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status,SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
        CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_search_int_filter_sort_relevancy_search_origin_locator(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    SYSTEMSTRING_CompareResult      result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "P";
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    SYSTEMLOCATOR_Handle            loc_handle;
    GSA_LOCATOR                     *searchloc;
    uint32_t                        classifid = 1U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_sort_relevancy_search_origin_locator");

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    cmdc_pb_server_set(0);

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RELEVANCY;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

       

        test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.int_value               = 0U;



        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);
        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_PERSON_TITLE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_SEARCH_ORIGIN;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.int_value               = GSA_SEARCH_ORIGIN_STORE;

 
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_PDL_CLASSIFICATION_ITEM, &loc_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
          CU_ASSERT(0);
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(loc_handle, SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID, classifid) != SYSTEMLOCATOR_STATUS_OK)
        {
          CU_ASSERT(0);
        }

        searchloc = GCPL_test_malloc(sizeof(GSA_LOCATOR));

        memset(searchloc, 0, sizeof(GSA_LOCATOR));

        searchloc->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        searchloc->locator.locator_handle = loc_handle;

        l_index++;
        test_data[l_index].type                         = GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData         = searchloc;
        test_data[l_index].data.aggr_data.data_len      = sizeof(GSA_LOCATOR);


        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    5);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);
        GCPL_test_free(searchloc);

        req_sources = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if(SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status,SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_int_filter_sort_relevancy_search_origin_library(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    SYSTEMSTRING_CompareResult      result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "P";
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_sort_relevancy_search_origin_library");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RELEVANCY;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD|GSA_SEARCH_SOURCE_DVR);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        /* For Keyword */
       sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_KEYWORD;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD|GSA_SEARCH_SOURCE_DVR);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_SEARCH_ORIGIN;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD|GSA_SEARCH_SOURCE_DVR);
        test_data[l_index].data.int_value               = GSA_SEARCH_ORIGIN_LIBRARY;

        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    3);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        req_sources = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD|GSA_SEARCH_SOURCE_DVR);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if(SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status,SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_int_filter_sort_relevancy_headend_specific(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    SYSTEMSTRING_CompareResult      result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    GSA_LOCATOR                     *searchloc;
    uint32_t                        classifid = 1073741825U;
    SYSTEMLOCATOR_Handle            loc_handle;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] ="P";
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_sort_relevancy_headend_specific");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RELEVANCY;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_KEYWORD;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_SEARCH_ORIGIN;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.int_value               = GSA_SEARCH_ORIGIN_STORE;

        l_index++;

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_PDL_CLASSIFICATION_ITEM, &loc_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(loc_handle, SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID, classifid) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
        
        searchloc = GCPL_test_malloc(sizeof(GSA_LOCATOR));

        memset(searchloc, 0, sizeof(GSA_LOCATOR));

        searchloc->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        searchloc->locator.locator_handle = loc_handle;

        test_data[l_index].type                         = GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData         = searchloc;
        test_data[l_index].data.aggr_data.data_len      = sizeof(GSA_LOCATOR);

        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    4);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        GCPL_test_free(searchloc);

        req_sources = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if(SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status,SYSTEMSTRING_STATUS_OK);
        }

        if(SYSTEMLOCATOR_NULL_HANDLE != loc_handle)
        {
            sys_status = SYSTEMLOCATOR_Delete(loc_handle);
            CU_ASSERT_EQUAL(sys_status,SYSTEMLOCATOR_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_int_filter_sort_start_time(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    SYSTEMSTRING_CompareResult      result_comp = SYSTEMSTRING_COMPARE_RESULT_UNDEF;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST         output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_sort_start_time");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.int_value               = 22U;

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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_int_filter_sort_result_name(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_sort_result_name");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.int_value               = 22U;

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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_search_int_filter_sort_result_name_source_dvr(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST         output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_sort_result_name_source_dvr");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);
	
    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = GSA_SEARCH_SOURCE_DVR;
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    1);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        req_sources = (GSA_SEARCH_SOURCE_DVR);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_string_filter_result_name(void)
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
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "post";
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
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST         output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_string_filter_result_name");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
        search_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        if(SYSTEMLANG_MapIso639(lang_buf, &language) != SYSTEMLANG_STATUS_OK)
        {
            GCPL_TEST_DBG_WARN(("SYSTEMLANG_MapIso639 failed"));
        }

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_RESULT_NAME;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_search_string_filter_keyword_sort(void)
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
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "Post_Event";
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
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST         output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_string_filter_keyword_sort");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        if(SYSTEMLANG_MapIso639(lang_buf, &language) != SYSTEMLANG_STATUS_OK)
        {
            GCPL_TEST_DBG_WARN(("SYSTEMLANG_MapIso639 failed"));
        }

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_KEYWORD;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_search_string_filter_synopsis_sort(void)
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
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "Post_Event";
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
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST         output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_string_filter_synopsis_sort");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;		
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        if(SYSTEMLANG_MapIso639(lang_buf, &language) != SYSTEMLANG_STATUS_OK)
        {
            GCPL_TEST_DBG_WARN(("SYSTEMLANG_MapIso639 failed"));
        }

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_RESULT_SYNOPSIS;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_string_filter_title_sort(void)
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
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "post";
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
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST         output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_string_filter_title_sort");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;		
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        if(SYSTEMLANG_MapIso639(lang_buf, &language) != SYSTEMLANG_STATUS_OK)
        {
            GCPL_TEST_DBG_WARN(("SYSTEMLANG_MapIso639 failed"));
        }

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_PERSON_TITLE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_Set_locator_SI_SEARCH(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    GSA_LOCATOR                     *searchloc;
    GSA_SYSTEM_LOCATOR              loc_handle;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST         output_result_list;
    uint32_t tsid = 0x0001;
    uint32_t sid  = 0x0065;
    uint32_t onid = 0x0046;


    GCPL_TEST_DBG_ENTER("GCPL_TEST_Set_SI_SEARCH");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

    do
    {
        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" GSA_PARAMMGR_API_ParameterBagCreate failed"));
            CU_ASSERT(0);
            break;
        }

        memset(&search_config, 0, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(&test_data, 0, (32 * sizeof(GSA_PARAMETER_BAG_PARAMETER)));

        /* Fill the data for setting parambag */
        /* For SERACH configuration */
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_SERVICE, &loc_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(loc_handle, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, onid) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(loc_handle, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, tsid) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(loc_handle, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, sid) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }

        searchloc = GCPL_test_malloc(sizeof(GSA_LOCATOR));

        memset(searchloc, 0, sizeof(GSA_LOCATOR));

        searchloc->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        searchloc->locator.locator_handle = loc_handle;

        test_data[l_index].type                         = GSA_PARAM_TYPE_SI_SERVICE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData         = searchloc;
        test_data[l_index].data.aggr_data.data_len      = sizeof(GSA_LOCATOR);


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

        GCPL_test_free(searchloc);

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if(SYSTEMLOCATOR_NULL_HANDLE != loc_handle)
        {
            sys_status = SYSTEMLOCATOR_Delete(loc_handle);
            CU_ASSERT_EQUAL(sys_status,SYSTEMLOCATOR_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_search_sources(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_sources");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;		
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_VOD | GSA_SEARCH_SOURCE_GROUP;
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_VOD | GSA_SEARCH_SOURCE_GROUP;
        test_data[l_index].data.int_value               = 1U;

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

        req_sources = (GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_VOD | GSA_SEARCH_SOURCE_GROUP);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_set_search_configuration_only(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_set_search_configuration_only");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_VOD | GSA_SEARCH_SOURCE_GROUP;
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    1);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        req_sources = (GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_VOD | GSA_SEARCH_SOURCE_GROUP);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_int_string_filter(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "Post";
    SYSTEMLANG_ISO639               language;
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint8_t                         lang_buf[] = { (uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_string_filter");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;		
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        if(SYSTEMLANG_MapIso639(lang_buf, &language) != SYSTEMLANG_STATUS_OK)
        {
            GCPL_TEST_DBG_WARN(("SYSTEMLANG_MapIso639 failed"));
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
        test_data[l_index].sources                      = GSA_SEARCH_SOURCE_SI;
        test_data[l_index].data.int_value               = 4U;

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_RESULT_NAME;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    3);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_search_int_filter_sort_relevancy_primary(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    GSA_LOCATOR                     *searchloc;
    uint8_t                         classifid[15] = "1073741825";
    SYSTEMLOCATOR_Handle            loc_handle;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "Post";
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_sort_relevancy_primary");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RELEVANCY;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 2U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
	 search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_KEYWORD;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_SEARCH_ORIGIN;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.int_value               = GSA_SEARCH_ORIGIN_STORE;

        l_index++;

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &loc_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
        else if (SYSTEMLOCATOR_SetStringProperty(loc_handle, SYSTEMLOCATOR_PROPID_S_CRID_URI, classifid) != SYSTEMLOCATOR_STATUS_OK)
        {
            CU_ASSERT(0);
        }
        
        searchloc = GCPL_test_malloc(sizeof(GSA_LOCATOR));

        memset(searchloc, 0, sizeof(GSA_LOCATOR));

        searchloc->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        searchloc->locator.locator_handle = loc_handle;

        test_data[l_index].type                         = GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData         = searchloc;
        test_data[l_index].data.aggr_data.data_len      = sizeof(GSA_LOCATOR);

        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    4); 

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        GCPL_test_free(searchloc);

        req_sources = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        if(SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status,SYSTEMSTRING_STATUS_OK);
        }

        if(SYSTEMLOCATOR_NULL_HANDLE != loc_handle)
        {
            sys_status = SYSTEMLOCATOR_Delete(loc_handle);
            CU_ASSERT_EQUAL(sys_status,SYSTEMLOCATOR_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_int_filter_sort_relevancy_invalid(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "P";
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_sort_relevancy_invalid");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_RELEVANCY;
        search_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 2U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_KEYWORD;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD|GSA_SEARCH_SOURCE_DVR);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_SEARCH_ORIGIN;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD|GSA_SEARCH_SOURCE_DVR);
        test_data[l_index].data.int_value               = GSA_SEARCH_ORIGIN_LIBRARY;

        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    3);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        req_sources = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD|GSA_SEARCH_SOURCE_DVR);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                             0,
                                             &start_user_ctxt->num_results,
                                             &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_set_int_filter_check_results(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        i, page_limit = 10U;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_set_int_filter_check_results");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 60U;
        search_config.time_out_limit                        = 10000U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.int_value               = 4U;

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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(400);

        for(i=0U; i < 60U; i+= page_limit)
        {
            GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                                 i,
                                                 &page_limit,
                                                 &output_result_list);

            GCPL_TEST_Process_DList(output_result_list);
        }

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_Start_Stop_SEARCH(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "Post";
    SYSTEMLANG_ISO639               language;
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint8_t                         lang_buf[] = { (uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    STOP_SEARCH_USER_CTX            *stop_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_Start_Stop_SEARCH");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        if(SYSTEMLANG_MapIso639(lang_buf, &language) != SYSTEMLANG_STATUS_OK)
        {
            GCPL_TEST_DBG_WARN(("SYSTEMLANG_MapIso639 failed"));
        }

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_RESULT_NAME;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;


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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        stop_user_ctxt = GCPL_test_malloc(sizeof(STOP_SEARCH_USER_CTX));

        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xStopSearchInterface(plugin_search_handle,
                                                                                              GCPL_TEST_StopSearchSession_Callback,
                                                                                              (GSA_PLUGIN_USER_CTX)stop_user_ctxt);

        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR(("Failure plugin_rep_ststus = %d",plugin_rep_ststus));
            CU_ASSERT(0);
            break;
        }

        status = TEST_WaitForResponse(200);

        CU_ASSERT_EQUAL(stop_user_ctxt->search_status, GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }
        if(stop_user_ctxt != NULL)
        {
            GCPL_test_free(stop_user_ctxt);
        }

        if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_negative_Start_complete_Stop_SEARCH(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "Post";
    SYSTEMLANG_ISO639               language;
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint8_t                         lang_buf[] = { (uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    STOP_SEARCH_USER_CTX            *stop_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    GSA_RESULT_SYSTEM_DLIST output_result_list;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_negative_Start_complete_Stop_SEARCH");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        l_index++;

        if(SYSTEMLANG_MapIso639(lang_buf, &language) != SYSTEMLANG_STATUS_OK)
        {
            GCPL_TEST_DBG_WARN(("SYSTEMLANG_MapIso639 failed"));
        }

        /* For Keyword */
        sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                    strlen(test_system_string_1),
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    language,
                                                    true,
                                                    &test_system_string_handle_1);

        test_data[l_index].type                         = GSA_PARAM_TYPE_RESULT_NAME;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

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

        req_sources = (GSA_SEARCH_SOURCE_SI);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        start_user_ctxt = GCPL_test_malloc(sizeof(START_SEARCH_USER_CTX));

        GCPL_TEST_start_search(parambag_handle,
                                         req_sources,
                                         &plugin_search_handle,
                                         GCPL_TEST_SearchSession_Callback,
                                         (GSA_PLUGIN_USER_CTX)start_user_ctxt);

        status = TEST_WaitForResponse(200);

        stop_user_ctxt = GCPL_test_malloc(sizeof(STOP_SEARCH_USER_CTX));

        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xStopSearchInterface(plugin_search_handle,
                                                                                              GCPL_TEST_StopSearchSession_Callback,
                                                                                              (GSA_PLUGIN_USER_CTX)stop_user_ctxt);

        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR(("Failure plugin_rep_ststus = %d",plugin_rep_ststus));
            CU_ASSERT(0);
            break;
        }

        status = TEST_WaitForResponse(200);

        /* To be uncommented: This assert should be checked against GSA_PLUGIN_SEARCH_STATUS_FAILED,
           because once the search is completed, there is no meaning in doing stop search */
        //CU_ASSERT_EQUAL(stop_user_ctxt->search_status, GSA_PLUGIN_SEARCH_STATUS_FAILED);

        GCPL_TEST_retrieve_results(start_user_ctxt->search_handle,
                                   0,
                                   &start_user_ctxt->num_results,
                                   &output_result_list);

        GCPL_TEST_Process_DList(output_result_list);

        /* Close the search */
        GCPL_TEST_close_search(plugin_search_handle);
        sleep(2);

        if(start_user_ctxt != NULL)
        {
            GCPL_test_free(start_user_ctxt);
        }
        if(stop_user_ctxt != NULL)
        {
            GCPL_test_free(stop_user_ctxt);
        }

        if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
        {
            sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
            CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
        }

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO((" Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_search_int_filter_check_availability_status(void)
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
    SYSTEMLANG_ISO639               language;
    SYSTEM_STATUS                   sys_status;
    GSA_SEARCH_SOURCE               req_sources;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_PLUGIN_SEARCH_HANDLE        plugin_search_handle;
    uint32_t                        num_nodes_plugin_list         = 0U;
    uint32_t                        node;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_ELEM                 *cmdc_data = NULL;
    uint8_t                         *sys_str_val = NULL;
    START_SEARCH_USER_CTX           *start_user_ctxt = NULL;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_search_int_filter_check_availability_status");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_DBG_INFO((" Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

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
        search_config.max_results_req                       = 10U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_ENCODING_UTF8;
        search_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
        search_config.is_collapse_disabled                  = true;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

        api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    1);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter failed"));
            CU_ASSERT(0);
            break;
        }
        GCPL_TEST_DBG_INFO((" MOCK_GSA_PARAMMGR_ParameterBagSetParameter passed"));
        CU_ASSERT(1);

        req_sources = (GSA_SEARCH_SOURCE_SI);

        CMDC_API_SetAvailability(CMDC_API_AVAILABLE);

        GCPL_TEST_validate_criteria(parambag_handle,
                                              &req_sources,
                                              GSA_VALIDATION_TYPE_SEARCH);

        usleep(100);

        CMDC_API_SetAvailability(CMDC_API_UNAVAILABLE);

        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCriteria_validationInterface(parambag_handle,
                                                                                              &req_sources,
                                                                                              GSA_VALIDATION_TYPE_SEARCH);
        CU_ASSERT_EQUAL(plugin_rep_ststus, GSA_PLUGIN_STATUS_NOT_OK);

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        GCPL_TEST_DBG_INFO(("Success GSA_PLUGIN_STATUS_OK"));
        CU_ASSERT(1);

        CMDC_API_SetAvailability(CMDC_API_AVAILABLE);
    }while(0);

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

