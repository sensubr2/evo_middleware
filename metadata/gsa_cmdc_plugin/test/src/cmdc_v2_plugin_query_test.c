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
*  Task/Module Name    : GSA CMDC V2 Plugin Autocomplete Test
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
#include "systemtime.h"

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

#include "cmdc_v2_plugin_test.h"

/*=============================================================================================*/

extern MEMMAN_API_MemoryPoolHandle *f_gsa_cmdc_plugin_mempoolhandle;


typedef struct
{
    GSA_PLUGIN_PARAM_QUERY_HANDLE   pPlugin_query_handle;
    GSA_PARAM_TYPE                  pParam_list[10];
    uint32_t                        nb_params;
    uint32_t                        max_results;
    GSA_PLUGIN_USER_CTX             user_ctx;
    GSA_PLUGIN_PARAM_VALUE_MAP      *pParam_value_map;
    uint32_t                        num_param_map;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_PLUGIN_SEARCH_STATUS        query_status;
    bool                            wait_for_completion;
}GCPL_TEST_PARAM_QUERY_INFO;


/* Static global variables */
static GCPL_TEST_PARAM_QUERY_INFO  f_test_cmdc_v2_plugin_param_query_info;


/*=============================================================================================*/

/* Advanced search test cases */
CU_ErrorCode GCPL_TEST_Parameter_Query_normal_cunit(void)
{
    GCPL_TEST_Parameter_Query_normal();
}

CU_ErrorCode GCPL_TEST_Parameter_Query_audio_lang_facet_cunit(void)
{
    GCPL_TEST_Parameter_Query_audio_lang_facet();
}

CU_ErrorCode GCPL_TEST_Parameter_Query_broadcast_date_time_facet_cunit(void)
{
    GCPL_TEST_Parameter_Query_broadcast_date_time_facet();
}

CU_ErrorCode GCPL_TEST_search_filter_test_multiple_requests_cunit(void)
{
    GCPL_TEST_search_filter_test_multiple_requests();
}


/* ------------------------------------ */
/* Parameter query callback */
/* ------------------------------------ */
static GSA_PLUGIN_STATUS GCPL_TEST_Param_Query_Calback (GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle,
                                   GSA_PLUGIN_SEARCH_STATUS query_status,
                                   GSA_PLUGIN_PARAM_VALUE_MAP *pParam_value_map,
                                   uint32_t nb_params,
                                   GSA_PLUGIN_USER_CTX user_ctx)
{
    GCPL_TEST_DBG_ENTER("GCPL_TEST_Param_Query_Calback");

    f_test_cmdc_v2_plugin_param_query_info.wait_for_completion =  false;

    if (query_handle != f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle)
    {
        GCPL_TEST_DBG_INFO(("QUery handle not matching query_handle = 0x%X, pPlugin_query_handle = 0x%X",query_handle,f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle));
        CU_ASSERT(0);
    }
    else if ((query_status == GSA_PLUGIN_SEARCH_STATUS_INITIATED) ||
        (query_status == GSA_PLUGIN_SEARCH_STATUS_PARTIAL))
    {
        f_test_cmdc_v2_plugin_param_query_info.wait_for_completion =  true;
    }
    else if (query_status == GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
    {
        /* If query status is complete get  the param_value_map */
        f_test_cmdc_v2_plugin_param_query_info.pParam_value_map =
                (GSA_PLUGIN_PARAM_VALUE_MAP*)GCPL_test_malloc(nb_params * sizeof(GSA_PLUGIN_PARAM_VALUE_MAP));

        memcpy(f_test_cmdc_v2_plugin_param_query_info.pParam_value_map,
                pParam_value_map,
                (nb_params *sizeof(GSA_PLUGIN_PARAM_VALUE_MAP)));

        f_test_cmdc_v2_plugin_param_query_info.num_param_map = nb_params;
    }
    else
    {

    }
    GCPL_TEST_DBG_INFO(("Query status is 0x%x",query_status));
    f_test_cmdc_v2_plugin_param_query_info.query_status = query_status;

    GCPL_TEST_DBG_INFO(("GCPL_TEST_Param_Query_Calback acknowledged,now posting the sem"));
    sem_post(&f_cmdc_plugin_v2_sem);

    GCPL_TEST_DBG_EXIT(0U);
}


/* Advanced Search test cases */
void GCPL_TEST_Parameter_Query_normal(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    CMDC_API_Client_Handle client_handle;
    SYSTEMLANG_ISO639   default_lang;
    GSA_RESULT_SYSTEM_DLIST pResult_list;
    uint32_t        pNum_values = 10U;;
    GSA_SORT_ORDER  pSort_order =  GSA_SORT_ORDER_UNDEF;
    uint32_t        nb_nodes_plugin_list         = 0U;
    uint32_t        node_index = 0U;
    SYSTEMUTIL_DLIST_ListNode_t temp_node;
    GSA_RESULT_PARAM_VALUE *pResult  = NULL;
    uint32_t poolfree = 0U, poolfree_1 = 0U;

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    GCPL_TEST_DBG_ENTER("GCPL_TEST_Parameter_Query_normal");

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO(("Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_ERROR(("GSA_PARAMMGR_API_ParameterBagCreate failed"));
        CU_ASSERT(0);
    }
    else
    {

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
        search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
        search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');

        test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
        test_data[l_index].validity                     = GSA_PARAMETER_VALID;
        test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.int_value               = 10U;


        l_index++;

        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);



        api_status = MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    3);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);
        sleep(1);
        GCPL_TEST_DBG_INFO(("Invoking xStartParameterQuery"));
        if(NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xStartParameterQuery)
        {
            memset(&f_test_cmdc_v2_plugin_param_query_info,0,sizeof(GCPL_TEST_PARAM_QUERY_INFO));
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[0] = GSA_PARAM_TYPE_GENRE;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[1] = GSA_PARAM_TYPE_SEARCH_CRITERIA_VIDEO_FORMAT;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[2] = GSA_PARAM_TYPE_PRICE;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[3] = GSA_PARAM_TYPE_PARAM_QUERY_SOURCE;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[4] = GSA_PARAM_TYPE_AUDIO_LANG;
            f_test_cmdc_v2_plugin_param_query_info.parambag_handle = parambag_handle;
            f_test_cmdc_v2_plugin_param_query_info.nb_params = 5;
            f_test_cmdc_v2_plugin_param_query_info.max_results = 10;

            plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xStartParameterQuery
                                                                    (&f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle,
                                                                     parambag_handle,
                                                                     f_test_cmdc_v2_plugin_param_query_info.pParam_list,
                                                                     f_test_cmdc_v2_plugin_param_query_info.nb_params,
                                                                     f_test_cmdc_v2_plugin_param_query_info.max_results,
                                                                     GCPL_TEST_Param_Query_Calback,
                                                                     f_test_cmdc_v2_plugin_param_query_info.user_ctx);

            CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
            do
            {
                GCPL_TEST_DBG_INFO(("Now waiting for start param query notification"));
                (void) sem_wait(&f_cmdc_plugin_v2_sem);
            }while(f_test_cmdc_v2_plugin_param_query_info.wait_for_completion);

            if (f_test_cmdc_v2_plugin_param_query_info.query_status == GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
            {
                for (l_index =0;l_index<f_test_cmdc_v2_plugin_param_query_info.num_param_map;l_index++)
                {
                    GCPL_TEST_DBG_INFO(("param_value_map 0x%x,nb_params 0x%x",
                        f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].param,
                        f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].nb_values));
                    /* If query is completed,we can go for retrieve query */
                    if (NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetreiveParamValue)
                    {
                        GCPL_TEST_DBG_INFO(("Retrieve Param"));
                        plugin_rep_ststus =
                            my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetreiveParamValue
                            (f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle,
                             f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].param,
                            &pNum_values,
                            &pResult_list,
                            &pSort_order);

                        sys_status = SYSTEMUTIL_DLIST_Count(
                                    (SYSTEMUTIL_DLIST_List_t)pResult_list,
                                                                    &nb_nodes_plugin_list );

                        GCPL_TEST_DBG_INFO(("pNum_values 0x%x",pNum_values));
                        GCPL_TEST_DBG_INFO(("nb_nodes_plugin_list 0x%x",nb_nodes_plugin_list));

                        for(node_index = 0U;node_index<nb_nodes_plugin_list;node_index++)
                        {
                            sys_status = SYSTEMUTIL_DLIST_RemoveFirst(
                                    (SYSTEMUTIL_DLIST_List_t)pResult_list,
                                                                 &temp_node);
                            pResult = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)temp_node);
                            if(pResult)
                            {
                                GCPL_TEST_DBG_INFO(("nb_results 0x%x",pResult->nb_results));
                                if( (pResult->param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                                    (pResult->param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
                                {
                                    if(GSA_STRING_TYPE_SYSTEM_STRING ==
                                            pResult->data.string_data.string_type)
                                    {
                                        GCPL_TEST_DBG_INFO(("The system string from the node data = 0x%x",
                                            pResult->data.string_data.string.system_string));
                                    }
                                }
                                else if( (pResult->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
                                       (pResult->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
                                {
                                     GCPL_TEST_DBG_INFO(("The integer data from the node = %d",
                                            pResult->data.int_value));
                                }
                                else if( (pResult->param > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                                        (pResult->param < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) )
                                {
                                     GCPL_TEST_DBG_INFO(("Data is agregate data"));
                                }
                                else
                                {
                                }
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
                    }
                }
                GCPL_test_free(f_test_cmdc_v2_plugin_param_query_info.pParam_value_map);
            }

            /* Now its time to close the query */
            if (NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseParamQuery)
            {
                usleep(1000);
                GCPL_TEST_DBG_INFO(("Close param query"));
                plugin_rep_ststus =
                    my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseParamQuery(f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle);
                CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
            }
        }
        else
        {
            GCPL_TEST_DBG_ERROR(("xStartParameterQuery is not registered"));
        }
        CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
        sleep(2);

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_Parameter_Query_audio_lang_facet(void)
{
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    CMDC_API_Client_Handle client_handle;
    SYSTEMLANG_ISO639   default_lang;
    GSA_RESULT_SYSTEM_DLIST pResult_list;
    uint32_t        pNum_values = 10U;;
    GSA_SORT_ORDER  pSort_order =  GSA_SORT_ORDER_UNDEF;
    uint32_t        nb_nodes_plugin_list         = 0U;
    uint32_t        node_index = 0U;
    SYSTEMUTIL_DLIST_ListNode_t temp_node;
    GSA_RESULT_PARAM_VALUE *pResult  = NULL;
    SYSTEMLANG_ISO639_CODE audio_lang;
    SYSTEMLANG_ISO639 *audio_lang_handle = NULL;
    uint32_t poolfree = 0U, poolfree_1 = 0U;

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    GCPL_TEST_DBG_ENTER("GCPL_TEST_Parameter_Query_audio_lang_facet");

    poolfree = GCPL_TEST_check_memleak();

    GCPL_TEST_DBG_INFO(("Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_ERROR(("GSA_PARAMMGR_API_ParameterBagCreate failed"));
        CU_ASSERT(0);
    }
    else
    {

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
        search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
        search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');


        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD|GSA_SEARCH_SOURCE_DVR);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);


        api_status = MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    1);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);
        sleep(1);
        GCPL_TEST_DBG_INFO(("Invoking xStartParameterQuery"));
        if(NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xStartParameterQuery)
        {
            memset(&f_test_cmdc_v2_plugin_param_query_info,0,sizeof(GCPL_TEST_PARAM_QUERY_INFO));
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[0] = GSA_PARAM_TYPE_GENRE;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[1] = GSA_PARAM_TYPE_SEARCH_CRITERIA_VIDEO_FORMAT;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[2] = GSA_PARAM_TYPE_PRICE;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[3] = GSA_PARAM_TYPE_PARAM_QUERY_SOURCE;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[4] = GSA_PARAM_TYPE_AUDIO_LANG;
            f_test_cmdc_v2_plugin_param_query_info.parambag_handle = parambag_handle;
            f_test_cmdc_v2_plugin_param_query_info.nb_params = 5;
            f_test_cmdc_v2_plugin_param_query_info.max_results = 10;

            plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xStartParameterQuery
                                                                    (&f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle,
                                                                     parambag_handle,
                                                                     f_test_cmdc_v2_plugin_param_query_info.pParam_list,
                                                                     f_test_cmdc_v2_plugin_param_query_info.nb_params,
                                                                     f_test_cmdc_v2_plugin_param_query_info.max_results,
                                                                     GCPL_TEST_Param_Query_Calback,
                                                                     f_test_cmdc_v2_plugin_param_query_info.user_ctx);

            CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
            do
            {
                GCPL_TEST_DBG_INFO(("Now waiting for start param query notification"));
                (void) sem_wait(&f_cmdc_plugin_v2_sem);
            }while(f_test_cmdc_v2_plugin_param_query_info.wait_for_completion);

            if (f_test_cmdc_v2_plugin_param_query_info.query_status == GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
            {
                for (l_index =0;l_index<f_test_cmdc_v2_plugin_param_query_info.num_param_map;l_index++)
                {
                    GCPL_TEST_DBG_INFO(("param_value_map 0x%x,nb_params 0x%x",
                        f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].param,
                        f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].nb_values));
                    /* If query is completed,we can go for retrieve query */
                    if (NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetreiveParamValue)
                    {
                        GCPL_TEST_DBG_INFO(("Retrieve Param"));
                        plugin_rep_ststus =
                            my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetreiveParamValue
                            (f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle,
                             f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].param,
                            &pNum_values,
                            &pResult_list,
                            &pSort_order);

                        sys_status = SYSTEMUTIL_DLIST_Count(
                                    (SYSTEMUTIL_DLIST_List_t)pResult_list,
                                                                    &nb_nodes_plugin_list );

                        GCPL_TEST_DBG_INFO(("pNum_values 0x%x",pNum_values));
                        GCPL_TEST_DBG_INFO(("nb_nodes_plugin_list 0x%x",nb_nodes_plugin_list));

                        for(node_index = 0U;node_index<nb_nodes_plugin_list;node_index++)
                        {
                            sys_status = SYSTEMUTIL_DLIST_RemoveFirst(
                                    (SYSTEMUTIL_DLIST_List_t)pResult_list,
                                                                 &temp_node);
                            pResult = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)temp_node);
                            if(pResult)
                            {
                                GCPL_TEST_DBG_INFO(("nb_results 0x%x",pResult->nb_results));
                                if( (pResult->param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                                    (pResult->param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
                                {
                                    if(GSA_STRING_TYPE_SYSTEM_STRING ==
                                            pResult->data.string_data.string_type)
                                    {
                                        GCPL_TEST_DBG_INFO(("The system string from the node data = 0x%x",
                                            pResult->data.string_data.string.system_string));
                                    }
                                }
                                else if( (pResult->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
                                       (pResult->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
                                {
                                     GCPL_TEST_DBG_INFO(("The integer data from the node = %d",
                                            pResult->data.int_value));
                                }
                                else if( (pResult->param > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                                        (pResult->param < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) )
                                {
                                     GCPL_TEST_DBG_INFO(("Data is agregate data"));

                                     if(pResult->param == GSA_PARAM_TYPE_AUDIO_LANG)
                                     {
                                         memset((char *)&audio_lang,0,sizeof(SYSTEMLANG_ISO639_CODE));

                                         if(pResult->data.aggr_data.pData != NULL)
                                         {
                                             audio_lang_handle = (SYSTEMLANG_ISO639 *)pResult->data.aggr_data.pData;
                                         }

                                         if(SYSTEMLANG_STATUS_OK != SYSTEMLANG_GetIso639Code(*audio_lang_handle, &audio_lang))
                                         {
                                             GCPL_TEST_DBG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
                                         }
                                         else
                                         {
                                             GCPL_TEST_DBG_INFO(("Audio language = %c%c%c",audio_lang.code[0],audio_lang.code[1],audio_lang.code[2]));
                                         }
                                     }
                                }
                                else
                                {
                                }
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
                    }
                }
                GCPL_test_free(f_test_cmdc_v2_plugin_param_query_info.pParam_value_map);
            }

            /* Now its time to close the query */
            if (NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseParamQuery)
            {
                usleep(1000);
                GCPL_TEST_DBG_INFO(("Close param query"));
                plugin_rep_ststus =
                    my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseParamQuery(f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle);
                CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
            }
        }
        else
        {
            GCPL_TEST_DBG_ERROR(("xStartParameterQuery is not registered"));
        }
        CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
        sleep(2);

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_Parameter_Query_broadcast_date_time_facet(void)
{
    SYSTEMLANG_ISO639               default_lang;

    uint32_t                        l_index = 0U;
    uint32_t                        pNum_values = 25U;;
    uint32_t                        nb_nodes_plugin_list         = 0U;
    uint32_t                        node_index = 0U;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;
    CMDC_API_Client_Handle          client_handle;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    SYSTEMTIME_TIMEDATE             range_start_time;
    SYSTEMTIME_TIMEDATE             range_end_time;
    SYSTEMTIME_TIMEDATE             start_time;
    SYSTEMTIME_TIMEDATE             end_time;

    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_SORT_ORDER                  pSort_order =  GSA_SORT_ORDER_UNDEF;

    SYSTEMTIME_CLOCK_CALENDAR       mytimeclockcalender;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    GSA_RESULT_SYSTEM_DLIST         pResult_list;
    SYSTEMUTIL_DLIST_ListNode_t     temp_node;
    GSA_RESULT_PARAM_VALUE          *pResult  = NULL;

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    GCPL_TEST_DBG_ENTER("GCPL_TEST_Parameter_Query_broadcast_date_time_facet");

    poolfree = GCPL_TEST_check_memleak();

    /* set time */
    SYSTEMTIME_Init();

    mytimeclockcalender.year        = 2013U;
    mytimeclockcalender.month       = 10U;
    mytimeclockcalender.day         = 01U;
    mytimeclockcalender.hour        = 12U;
    mytimeclockcalender.minute      = 22U;
    mytimeclockcalender.second      = 44U;
    mytimeclockcalender.day_of_week = 1U;

    if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_SetFutureOffset((const SYSTEMTIME_CLOCK_CALENDAR *)&mytimeclockcalender, 0) )
    {
        GCPL_TEST_DBG_ERROR(("SYSTEMTIME_SetFutureOffset failed"));
    }
    else if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_SetTime(&mytimeclockcalender, 0) )
    {
        GCPL_TEST_DBG_ERROR(("SYSTEMTIME_SetTime failed"));
    }
    else
    {
        GCPL_TEST_DBG_INFO(("SYSTEMTIME set successfully"));
    }

    GCPL_TEST_DBG_INFO(("Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_ERROR(("GSA_PARAMMGR_API_ParameterBagCreate failed"));
        CU_ASSERT(0);
    }
    else
    {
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
        search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
        search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');

        /* Hardcoded Time Values */
        start_time       = 1381399810;
        end_time         = 1381760054;
        range_start_time = 1381579932;
        range_end_time   = 1381616542;

        test_data[l_index].type                    = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                = GSA_PARAMETER_VALID;
        test_data[l_index].sources                 = GSA_SEARCH_SOURCE_ALL;
        test_data[l_index].data.aggr_data.pData    = &search_config;
        test_data[l_index].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
        l_index++;

        test_data[l_index].type                    = GSA_PARAM_TYPE_START_TIME;
        test_data[l_index].validity                = GSA_PARAMETER_VALID;
        test_data[l_index].sources                 = GSA_SEARCH_SOURCE_ALL;
        test_data[l_index].data.int_value          = start_time;
        l_index++;

        test_data[l_index].type                    = GSA_PARAM_TYPE_END_TIME;
        test_data[l_index].validity                = GSA_PARAMETER_VALID;
        test_data[l_index].sources                 = GSA_SEARCH_SOURCE_ALL;
        test_data[l_index].data.int_value          = end_time;
        l_index++;

        test_data[l_index].type                    = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
        test_data[l_index].validity                = GSA_PARAMETER_VALID;
        test_data[l_index].sources                 = GSA_SEARCH_SOURCE_ALL;
        test_data[l_index].data.int_value          = range_start_time;
        l_index++;

        test_data[l_index].type                    = GSA_PARAM_TYPE_TIME_RANGE_END_TIME;
        test_data[l_index].validity                = GSA_PARAMETER_VALID;
        test_data[l_index].sources                 = GSA_SEARCH_SOURCE_ALL;
        test_data[l_index].data.int_value          = range_end_time;
        l_index++;

        api_status = MOCK_GSA_PARAMMGR_ParameterBagSetParameter(parambag_handle,
                                                                test_data,
                                                                l_index);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);

        sleep(1);

        GCPL_TEST_DBG_INFO(("Invoking xStartParameterQuery"));

        if(NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xStartParameterQuery)
        {
            memset(&f_test_cmdc_v2_plugin_param_query_info,0,sizeof(GCPL_TEST_PARAM_QUERY_INFO));

            f_test_cmdc_v2_plugin_param_query_info.pParam_list[0]  = GSA_PARAM_TYPE_START_TIME;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[1]  = GSA_PARAM_TYPE_END_TIME;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[2]  = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[3]  = GSA_PARAM_TYPE_TIME_RANGE_END_TIME;
            f_test_cmdc_v2_plugin_param_query_info.parambag_handle = parambag_handle;
            f_test_cmdc_v2_plugin_param_query_info.nb_params       = 4;
            f_test_cmdc_v2_plugin_param_query_info.max_results     = 25;

            plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xStartParameterQuery
                                                                    (&f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle,
                                                                     parambag_handle,
                                                                     f_test_cmdc_v2_plugin_param_query_info.pParam_list,
                                                                     f_test_cmdc_v2_plugin_param_query_info.nb_params,
                                                                     f_test_cmdc_v2_plugin_param_query_info.max_results,
                                                                     GCPL_TEST_Param_Query_Calback,
                                                                     f_test_cmdc_v2_plugin_param_query_info.user_ctx);

            CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);

            do
            {
                GCPL_TEST_DBG_INFO(("Now waiting for start param query notification"));
                (void) sem_wait(&f_cmdc_plugin_v2_sem);
            }while(f_test_cmdc_v2_plugin_param_query_info.wait_for_completion);

            if (f_test_cmdc_v2_plugin_param_query_info.query_status == GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
            {
                for (l_index =0;l_index<f_test_cmdc_v2_plugin_param_query_info.num_param_map;l_index++)
                {
                    GCPL_TEST_DBG_INFO(("param_value_map 0x%x,nb_params 0x%x",
                        f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].param,
                        f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].nb_values));

                    /* If query is completed,we can go for retrieve query */
                    if (NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetreiveParamValue)
                    {
                        GCPL_TEST_DBG_INFO(("Retrieve Param"));

                        plugin_rep_ststus =
                            my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetreiveParamValue
                            (f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle,
                             f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].param,
                             &pNum_values,
                             &pResult_list,
                             &pSort_order);

                        sys_status = SYSTEMUTIL_DLIST_Count( (SYSTEMUTIL_DLIST_List_t)pResult_list,
                                                             &nb_nodes_plugin_list );

                        GCPL_TEST_DBG_INFO(("pNum_values 0x%x",pNum_values));
                        GCPL_TEST_DBG_INFO(("nb_nodes_plugin_list 0x%x",nb_nodes_plugin_list));

                        for(node_index = 0U;node_index<nb_nodes_plugin_list;node_index++)
                        {
                            sys_status = SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)pResult_list, &temp_node);
                            pResult    = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)temp_node);

                            if(pResult)
                            {
                                if( (pResult->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) && (pResult->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
                                {
                                     GCPL_TEST_DBG_INFO(("nb_results [0x%X] for property [%u]",pResult->nb_results, pResult->data.int_value));
                                }
                                else
                                {
                                    /* do nothing */
                                }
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
                    }
                }

                GCPL_test_free(f_test_cmdc_v2_plugin_param_query_info.pParam_value_map);
            }

            /* Now its time to close the query */
            if (NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseParamQuery)
            {
                usleep(1000);
                GCPL_TEST_DBG_INFO(("Close param query"));

                plugin_rep_ststus =
                    my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseParamQuery(f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle);

                CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
            }
        }
        else
        {
            GCPL_TEST_DBG_ERROR(("xStartParameterQuery is not registered"));
        }

        CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
        sleep(2);

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_search_filter_test_multiple_requests(void)
{
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_SEARCH_CONFIGURATIONS       search_config;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    CMDC_API_Client_Handle client_handle;
    SYSTEMLANG_ISO639   default_lang;
    GSA_RESULT_SYSTEM_DLIST pResult_list;
    uint32_t        pNum_values = 10U;;
    GSA_SORT_ORDER  pSort_order =  GSA_SORT_ORDER_UNDEF;
    uint32_t        nb_nodes_plugin_list         = 0U;
    uint32_t        node_index = 0U;
    SYSTEMUTIL_DLIST_ListNode_t temp_node;
    GSA_RESULT_PARAM_VALUE *pResult  = NULL;
    SYSTEMLANG_ISO639_CODE audio_lang;
    SYSTEMLANG_ISO639 *audio_lang_handle = NULL;
    SYSTEM_STATUS status;
    uint32_t poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("test_search_filter_test_multiple_requests");

    poolfree = GCPL_TEST_check_memleak();

    cmdc_pb_server_set(0);

    GCPL_TEST_Set_RegionID();

    GCPL_TEST_DBG_INFO(("Wait over now create a parameter bag"));
    api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

    if(GSA_API_STATUS_OK != api_status)
    {
        GCPL_TEST_DBG_ERROR(("GSA_PARAMMGR_API_ParameterBagCreate failed"));
        CU_ASSERT(0);
    }
    else
    {

        memset(&search_config, 0, sizeof(GSA_SEARCH_CONFIGURATIONS));

        /* Fill the data for setting parambag */
        /* For SERACH configuration */
        search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        search_config.sort_criteria.num_sort_criterion      = 1U;
        search_config.source_list.num_sources               = 0;
        search_config.max_results_req                       = 20U;
        search_config.time_out_limit                        = 0U;
        search_config.partial_threshold                     = 10U;
        search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
        search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
        search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        search_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');


        test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD|GSA_SEARCH_SOURCE_DVR);
        test_data[l_index].data.aggr_data.pData       = &search_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);


        api_status = MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                    parambag_handle,
                                                    test_data,
                                                    1);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);
        sleep(1);
        GCPL_TEST_DBG_INFO(("Invoking xStartParameterQuery"));
        if(NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xStartParameterQuery)
        {
            memset(&f_test_cmdc_v2_plugin_param_query_info,0,sizeof(GCPL_TEST_PARAM_QUERY_INFO));
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[0] = GSA_PARAM_TYPE_GENRE;
            f_test_cmdc_v2_plugin_param_query_info.pParam_list[1] = GSA_PARAM_TYPE_SEARCH_CRITERIA_VIDEO_FORMAT;
            f_test_cmdc_v2_plugin_param_query_info.parambag_handle = parambag_handle;
            f_test_cmdc_v2_plugin_param_query_info.nb_params = 2;
            f_test_cmdc_v2_plugin_param_query_info.max_results = 20;

            plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xStartParameterQuery
                                                                    (&f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle,
                                                                     parambag_handle,
                                                                     f_test_cmdc_v2_plugin_param_query_info.pParam_list,
                                                                     f_test_cmdc_v2_plugin_param_query_info.nb_params,
                                                                     f_test_cmdc_v2_plugin_param_query_info.max_results,
                                                                     GCPL_TEST_Param_Query_Calback,
                                                                     f_test_cmdc_v2_plugin_param_query_info.user_ctx);

            CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);

            do
            {
                GCPL_TEST_DBG_INFO(("Now waiting for start param query notification"));
                (void) sem_wait(&f_cmdc_plugin_v2_sem);
            }while(f_test_cmdc_v2_plugin_param_query_info.wait_for_completion);

            if (f_test_cmdc_v2_plugin_param_query_info.query_status == GSA_PLUGIN_SEARCH_STATUS_COMPLETED)
            {
                for (l_index =0;l_index<f_test_cmdc_v2_plugin_param_query_info.num_param_map;l_index++)
                {
                    GCPL_TEST_DBG_INFO(("param_value_map 0x%x,nb_params 0x%x",
                        f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].param,
                        f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].nb_values));
                    /* If query is completed,we can go for retrieve query */
                    if (NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetreiveParamValue)
                    {
                        GCPL_TEST_DBG_INFO(("Retrieve Param"));
                        plugin_rep_ststus =
                            my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xRetreiveParamValue
                            (f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle,
                             f_test_cmdc_v2_plugin_param_query_info.pParam_value_map[l_index].param,
                            &pNum_values,
                            &pResult_list,
                            &pSort_order);

                        sys_status = SYSTEMUTIL_DLIST_Count(
                                    (SYSTEMUTIL_DLIST_List_t)pResult_list,
                                                                    &nb_nodes_plugin_list );

                        GCPL_TEST_DBG_INFO(("pNum_values 0x%x",pNum_values));
                        GCPL_TEST_DBG_INFO(("nb_nodes_plugin_list 0x%x",nb_nodes_plugin_list));

                        for(node_index = 0U;node_index<nb_nodes_plugin_list;node_index++)
                        {
                            sys_status = SYSTEMUTIL_DLIST_RemoveFirst(
                                    (SYSTEMUTIL_DLIST_List_t)pResult_list,
                                                                 &temp_node);
                            pResult = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)temp_node);
                            if(pResult)
                            {
                                GCPL_TEST_DBG_INFO(("nb_results 0x%x",pResult->nb_results));
                                if( (pResult->param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                                    (pResult->param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
                                {
                                    if(GSA_STRING_TYPE_SYSTEM_STRING ==
                                            pResult->data.string_data.string_type)
                                    {
                                        GCPL_TEST_DBG_INFO(("The system string from the node data = 0x%x",
                                            pResult->data.string_data.string.system_string));
                                    }
                                }
                                else if( (pResult->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
                                       (pResult->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
                                {
                                     GCPL_TEST_DBG_INFO(("The integer data from the node = %d",
                                            pResult->data.int_value));
                                }
                                else if( (pResult->param > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                                        (pResult->param < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) )
                                {
                                     GCPL_TEST_DBG_INFO(("Data is agregate data"));

                                     if(pResult->param == GSA_PARAM_TYPE_AUDIO_LANG)
                                     {
                                         memset((char *)&audio_lang,0,sizeof(SYSTEMLANG_ISO639_CODE));

                                         if(pResult->data.aggr_data.pData != NULL)
                                         {
                                             audio_lang_handle = (SYSTEMLANG_ISO639 *)pResult->data.aggr_data.pData;
                                         }

                                         if(SYSTEMLANG_STATUS_OK != SYSTEMLANG_GetIso639Code(*audio_lang_handle, &audio_lang))
                                         {
                                             GCPL_TEST_DBG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
                                         }
                                         else
                                         {
                                             GCPL_TEST_DBG_INFO(("Audio language = %c%c%c",audio_lang.code[0],audio_lang.code[1],audio_lang.code[2]));
                                         }
                                     }
                                }
                                else
                                {
                                }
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
                    }
                }
                //GCPL_test_free(f_test_cmdc_v2_plugin_param_query_info.pParam_value_map);
            }

            /* Now its time to close the query */
            if (NULL != my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseParamQuery)
            {
                usleep(1000);
                GCPL_TEST_DBG_INFO(("Close param query"));
                plugin_rep_ststus =
                    my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCloseParamQuery(f_test_cmdc_v2_plugin_param_query_info.pPlugin_query_handle);
                CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
            }
        }
        else
        {
            GCPL_TEST_DBG_ERROR(("xStartParameterQuery is not registered"));
        }
        CU_ASSERT_EQUAL(plugin_rep_ststus,GSA_PLUGIN_STATUS_OK);
        sleep(2);

        api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
        CU_ASSERT_EQUAL(api_status,GSA_API_STATUS_OK);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

