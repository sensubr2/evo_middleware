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


/* Autocomplete test case */
CU_ErrorCode GCPL_TEST_Parameter_Create_Destroy_AC_cunit(void)
{
    GCPL_TEST_Parameter_Create_Destroy_AC();
}

CU_ErrorCode GCPL_TEST_AC_start_stop_cunit(void)
{
    GCPL_TEST_AC_start_stop();
}

CU_ErrorCode GCPL_TEST_AC_lang_start_stop_cunit(void)
{
    GCPL_TEST_AC_lang_start_stop();
}

CU_ErrorCode GCPL_TEST_AC_string_lang_start_stop_cunit(void)
{
    GCPL_TEST_AC_string_lang_start_stop();
}

CU_ErrorCode GCPL_TEST_set_AC_configuration_only_cunit(void)
{
    GCPL_TEST_set_AC_configuration_only();
}

CU_ErrorCode GCPL_TEST_AC_start_stop_multiple_AC_start_cunit(void)
{
    GCPL_TEST_AC_start_stop_multiple_AC_start();
}

CU_ErrorCode GCPL_TEST_input_full_word_next_char_support_cunit(void)
{
    GCPL_TEST_input_full_word_next_char_support();
}

CU_ErrorCode GCPL_TEST_next_char_support_cunit(void)
{
    GCPL_TEST_next_char_support();
}

CU_ErrorCode GCPL_TEST_next_char_support_empty_string_cunit(void)
{
    GCPL_TEST_next_char_support_empty_string();
}


/*=============================================================================================*/

/* Helper functions */

static void GCPL_TEST_create_AC_session(GSA_PLUGIN_AUTOCOMPLETE_HANDLE *pAutocomplete_handle,
                                                              GSA_PARAMETER_BAG pAutocomplete_criteria)
{
    GSA_PLUGIN_STATUS      plugin_rep_ststus;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_create_AC_session");

    if(NULL == my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCreateAutoCompleteSession)
    {
        GCPL_TEST_DBG_ERROR(("xCreateAutoCompleteSession->NULL"));
        CU_ASSERT(0);
    }
    else
    {
        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xCreateAutoCompleteSession(pAutocomplete_handle,
                                                                                    pAutocomplete_criteria);

        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR(("Failure plugin_rep_ststus = %d",plugin_rep_ststus));
            CU_ASSERT(0);
        }
    }

    GCPL_TEST_DBG_EXIT(0U);
}

static void GCPL_TEST_destroy_AC_session(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle)
{
    GSA_PLUGIN_STATUS      plugin_rep_ststus;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_destroy_AC_session");

    if(NULL == my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xDestroyAutoCompleteSession)
    {
        GCPL_TEST_DBG_ERROR(("xDestroyAutoCompleteSession->NULL"));
        CU_ASSERT(0);
    }
    else
    {
        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xDestroyAutoCompleteSession(autocomplete_handle);

        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR(("Failure plugin_rep_ststus = %d",plugin_rep_ststus));
            CU_ASSERT(0);
        }
    }

    GCPL_TEST_DBG_EXIT(0U);
}

static void GCPL_TEST_start_AC(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                  GSA_STRING_DATA *pAutocomplete_str,
                                                  uint32_t num_results_req,
                                                  GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb,
                                                  const GSA_PLUGIN_USER_CTX user_ctxt)
{
    GSA_PLUGIN_STATUS      plugin_rep_ststus;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_start_AC");

    if(NULL == my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xAutoCompleteStartInterface)
    {
        GCPL_TEST_DBG_ERROR(("xAutoCompleteStartInterface->NULL"));
        CU_ASSERT(0);
    }
    else
    {
        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xAutoCompleteStartInterface(autocomplete_handle,
                                                                                                    pAutocomplete_str,
                                                                                                    num_results_req,
                                                                                                    autocomplete_notify_result_cb,
                                                                                                    user_ctxt);

        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR(("Failure plugin_rep_ststus = %d",plugin_rep_ststus));
            CU_ASSERT(0);
        }
    }

    GCPL_TEST_DBG_EXIT(0U);
}

static void GCPL_TEST_stop_AC(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                  GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN ac_stop_notify_cb,
                                                  GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS      plugin_rep_ststus;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_stop_AC");

    if(NULL ==  my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xAutoCompleteStopInterface)
    {
        GCPL_TEST_DBG_ERROR(("xAutoCompleteStopInterface->NULL"));
        CU_ASSERT(0);
    }
    else
    {
        plugin_rep_ststus = my_f_gsa_pluginmgr_plugin_reg_info.test_register_plugin.xAutoCompleteStopInterface(autocomplete_handle,
                                                                                                    ac_stop_notify_cb,
                                                                                                    user_ctx);

        if(GSA_PLUGIN_STATUS_OK != plugin_rep_ststus)
        {
            GCPL_TEST_DBG_ERROR(("Failure plugin_rep_ststus = %d",plugin_rep_ststus));
            CU_ASSERT(0);
        }
    }

    GCPL_TEST_DBG_EXIT(0U);
}


/*CMDC V2 plugin autocomplete test cases callbacks */
/*====================================================================================*/

GSA_PLUGIN_STATUS MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN (GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                                           GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                                                                           GSA_RESULT_SYSTEM_DLIST result_list,
                                                                           uint32_t num_ac_result_elements,
                                                                           GSA_SYSTEM_STRING next_char_set,
                                                                           uint32_t max_available_results,
                                                                           GSA_PLUGIN_USER_CTX user_ctx)
{

    SYSTEMUTIL_DLIST_ListNode_t                     p_result_node;
    SYSTEM_STATUS                                   sys_status;
    uint32_t                                        number_of_nodes;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT                 *dlist_result_elem = NULL;
    uint32_t                                        l_index = 0U;
    uint32_t                                        buffer_len, string_buffer_length = 0U;
    uint8_t                                         *sys_str = NULL;
    uint8_t string_buffer[30];

    memset(string_buffer, 0, 30);

    GCPL_TEST_DBG_ENTER("MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN");
    GCPL_TEST_DBG_INFO(("From the CB autocomplete_status = %d",autocomplete_status));
    GCPL_TEST_DBG_INFO(("From the CB autocomplete_handle = %d",autocomplete_handle));
    GCPL_TEST_DBG_INFO(("num_ac_result_elements= ox%X",num_ac_result_elements));
    GCPL_TEST_DBG_INFO(("max_available_results= %d",max_available_results));

    if(GSA_PLUGIN_SEARCH_STATUS_COMPLETED == autocomplete_status)
    {
        GCPL_TEST_DBG_INFO(("GSA_PLUGIN_SEARCH_STATUS_COMPLETED : Now print the results from result_list"));

        if(SYSTEMSTRING_NULL_HANDLE != next_char_set)
        {

            sys_status = SYSTEMSTRING_GetBytes(next_char_set,
                                              SYSTEMSTRING_ENCODING_UNCHANGED,
                                              max_available_results,
                                              &string_buffer_length,
                                              string_buffer);

            CU_ASSERT_EQUAL(sys_status,SYSTEMSTRING_STATUS_OK);
        }

        GCPL_TEST_DBG_INFO(("string_buffer = %s, next_char_set handle = 0x%X",string_buffer,next_char_set));

        /* Break if we have any failure and make sure ERROR is reported.. Proper testing ;)*/
        do
        {
            sys_status = SYSTEMUTIL_DLIST_Count(result_list,
                                                        &number_of_nodes);
            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                GCPL_TEST_DBG_ERROR(("failed to get the list count system_Status = 0x%x ",sys_status));
                CU_FAIL("failed to get the list count");
                break;
            }
            GCPL_TEST_DBG_INFO(("%d nodes are avalibale in the list ",number_of_nodes));

            if( num_ac_result_elements != number_of_nodes)
            {
                GCPL_TEST_DBG_ERROR(("ERROR This should not happen.. DEBUG the GSA CMDC PLUGIN.."));
                GCPL_TEST_DBG_INFO(("num_ac_result_elements : %d",num_ac_result_elements));
                GCPL_TEST_DBG_INFO(("number_of_nodes : %d",number_of_nodes));
                CU_ASSERT(0);
                //break;
            }
            else
            {
                GCPL_TEST_DBG_INFO((" Good going Now extracting the results to see the content"));
            }
            for(l_index = 0U;l_index < number_of_nodes;l_index++)
            {
                GCPL_TEST_DBG_INFO(("Value of l_index : %d",l_index));
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)result_list,
                                                                            &p_result_node);
                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    GCPL_TEST_DBG_ERROR(("SYSTEMUTIL_DLIST_RemoveFirst failed sys_status = 0x%x",sys_status));
                    CU_ASSERT(0);
                    break;
                }
                GCPL_TEST_DBG_INFO(("Got the 0x%x node from the list node ",p_result_node));
                dlist_result_elem = (GSA_AUTOCOMPLETE_RESULT_ELEMENT*)SYSTEMUTIL_DLIST_NodeGet(p_result_node);
                if(!dlist_result_elem)
                {
                    GCPL_TEST_DBG_ERROR(("ERROR dlist_result_elem is NULL"));
                    CU_ASSERT(0);
                    break;
                }

                if(dlist_result_elem->result_name.string_type== GSA_STRING_TYPE_PLAIN_STRING)
                {
                    GCPL_TEST_DBG_WARN(("Use of plain string prohibited"));
                }
                else if(dlist_result_elem->result_name.string_type== GSA_STRING_TYPE_SYSTEM_STRING)
                {
                    GCPL_TEST_DBG_INFO(("system string handle = 0x%x",dlist_result_elem->result_name.string.system_string));
                    sys_status = SYSTEMSTRING_GetByteLength(dlist_result_elem->result_name.string.system_string,
                                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                                    &buffer_len);
                    if(SYSTEMSTRING_STATUS_OK != sys_status)
                    {
                        GCPL_TEST_DBG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                        CU_ASSERT(0);
                        break;
                    }
                    else
                    {
                        GCPL_TEST_DBG_INFO(("SYSTEMSTRING_GetByteLength Success"));
                        GCPL_TEST_DBG_INFO(("buffer_len : %d",buffer_len));
                    }

                    sys_str = GCPL_test_malloc(buffer_len * sizeof(uint8_t));
                    sys_status = SYSTEMSTRING_GetBytes(dlist_result_elem->result_name.string.system_string,
                                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                                    buffer_len,
                                                                    &buffer_len,
                                                                    sys_str);
                    if(SYSTEMSTRING_STATUS_OK != sys_status)
                    {
                        GCPL_TEST_DBG_ERROR(("SYSTEMSTRING_get bytes failed"));
                        CU_ASSERT(0);
                        break;
                    }
                    else
                    {
                        GCPL_TEST_DBG_INFO(("buffer_len = %d\n",buffer_len));
                        GCPL_TEST_DBG_INFO(("String from DLIST = %s\n",sys_str));
                    }

                    /* Free the malloc done above*/
                    GCPL_test_free(sys_str);
                }

                /* last part JUST delete the data.. Proper mockd not ready.. PLease adjust*/
                MOCK_GSA_API_DestroyResultElement(dlist_result_elem,GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);

                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(p_result_node);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    GCPL_TEST_DBG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed status = %d", sys_status));
                    CU_ASSERT(0);
                    break;
                }
            }

            sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                GCPL_TEST_DBG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed status = %d", sys_status));
                CU_ASSERT(0);
                break;
            }
        }while(0);
    }
    else
    {
            GCPL_TEST_DBG_ERROR(("ERROR IN CB :autocomplete_status= %d",autocomplete_status));
    }

    GCPL_TEST_DBG_INFO(("MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN is over,now posting the sem"));
    sem_post(&f_cmdc_plugin_v2_sem);

    GCPL_TEST_DBG_EXIT(0U);
}

MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN (GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                                        GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                                                                        GSA_PLUGIN_USER_CTX user_ctx)
{
    GCPL_TEST_DBG_ENTER("MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN");
    GCPL_TEST_DBG_INFO(("From the CB autocomplete_status = %d",autocomplete_status));
    GCPL_TEST_DBG_INFO(("From the CB autocomplete_handle = %d",autocomplete_handle));

    /*This is supposed to WORk... but i feel we should have a different ENUm for stop.. and give success*/
    if(GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED == autocomplete_status)
    {
        GCPL_TEST_DBG_INFO(("GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED"));
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("Please Debug the ISSUE, Reporting ERROR"));
        CU_ASSERT(0);
    }
    GCPL_TEST_DBG_INFO(("MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN is over,now posting the sem"));
    sem_post(&f_cmdc_plugin_v2_sem);

    GCPL_TEST_DBG_EXIT(0U);
}


/* Autocomplete tests */
void GCPL_TEST_Parameter_Create_Destroy_AC(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_AUTOCOMPLETE_CONFIGURATIONS autocomplete_config;
    uint32_t                        AC_plugin_search_handle;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_Parameter_Create_Destroy_AC");

    poolfree = GCPL_TEST_check_memleak();

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
        GCPL_TEST_DBG_INFO(("Wait over now create a parameter bag"));
        api_status = MOCK_API_GSA_PARAMMGR_ParameterBagCreate(&parambag_handle);

        if(GSA_API_STATUS_OK != api_status)
        {
            GCPL_TEST_DBG_ERROR(("GSA_PARAMMGR_API_ParameterBagCreate failed"));
            CU_ASSERT(0);
        }
        else
        {
            /* Fill the data for setting parambag */
            /* For SERACH configuration */
            autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
            autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
            autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
            autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
            autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
            autocomplete_config.max_results                           = 5U;
            autocomplete_config.time_out_limit                        = 5000U;
            autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
            autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
            autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
            autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;
            autocomplete_config.lang_handle                           = SYSTEMLANG_ANY;

            test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
            test_data[l_index].validity                     = GSA_PARAMETER_VALID;
            test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.int_value               = 22U;

            l_index++;

            test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
            test_data[l_index].validity                   = GSA_PARAMETER_VALID;
            test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
            test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);

            api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                        parambag_handle,
                                                        test_data,
                                                        2);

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

            /*Hope the mocks have doen s good job ;) of Param bag create and set
                                Now let us start the Auto complete test cases*/

            GCPL_TEST_create_AC_session(&AC_plugin_search_handle, parambag_handle);

            GCPL_TEST_destroy_AC_session(AC_plugin_search_handle);

            api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);
            if(GSA_API_STATUS_OK != api_status)
            {
                GCPL_TEST_DBG_ERROR(("\MOCK_GSA_PARAMMGR_ParameterBagDestroy failed api_status = 0x%X",api_status));
                CU_ASSERT(0);
            }
            else
            {
                GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagDestroy passed"));
                CU_ASSERT(1);
            }
        }

        sleep(10);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_CMDC_Plugin_Init failed"));
        GCPL_TEST_DBG_INFO(("To help you Debug Status = %d",status));
        CU_ASSERT(0);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_AC_start_stop(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "a";
    SYSTEMLANG_ISO639               language = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_AUTOCOMPLETE_CONFIGURATIONS autocomplete_config;
    uint32_t                        AC_plugin_search_handle;
    GSA_STRING_DATA                 ac_str;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_AC_start_stop");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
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
            /* Fill the data for setting parambag */
            /* For SERACH configuration */
            autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
            autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
            autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
            autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
            autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
            autocomplete_config.max_results                           = 5U;
            autocomplete_config.time_out_limit                        = 5000U;
            autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
            autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
            autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
            autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;
            autocomplete_config.lang_handle                           = SYSTEMLANG_ANY;

            /* For Keyword ---> dont forget to DELETE the system string */
            sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                        strlen(test_system_string_1),
                                                        SYSTEMSTRING_ENCODING_UTF8,
                                                        language,
                                                        true,
                                                        &test_system_string_handle_1);

            test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
            test_data[l_index].validity                     = GSA_PARAMETER_VALID;
            test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.int_value               = 22U;

            l_index++;

            test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
            test_data[l_index].validity                   = GSA_PARAMETER_VALID;
            test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
            test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);



            api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                        parambag_handle,
                                                        test_data,
                                                        2);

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

            /*Hope the mocks have doen s good job ;) of Param bag create and set
                                Now let us start the Auto complete test cases*/


            do
            {
                    /*Create AC session
                            1) Get the handle store it for start stop AC
                            2)pass the param bag
                            NOTE: Synchrnous call */

                    GCPL_TEST_create_AC_session(&AC_plugin_search_handle, parambag_handle);

                    /*
                                        Start Auto complete
                                        1)Create the required string STRING = "a" */

                    /*Create first system_string*/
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

                    ac_str.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                    ac_str.string.system_string = test_system_string_handle_1;

                    GCPL_TEST_start_AC(AC_plugin_search_handle,
                                                 &ac_str,
                                                 10,
                                                 MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN,
                                                 1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_stop_AC(AC_plugin_search_handle,
                                                MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN,
                                                1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_destroy_AC_session(AC_plugin_search_handle);
            }while(0);

            if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
            {
                sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
                CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
            }

            api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);

            if(GSA_API_STATUS_OK != api_status)
            {
                GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_ParameterBagDestroy failed api_status = ox%X",api_status));
                CU_ASSERT(0);
            }
            else
            {
                GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagDestroy passed"));
                CU_ASSERT(1);
            }
        }

        sleep(10);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_CMDC_Plugin_Init failed"));
        GCPL_TEST_DBG_INFO(("To help you Debug Status = %d",status));
        CU_ASSERT(0);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_AC_lang_start_stop(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "a";
    SYSTEMLANG_ISO639               language = SYSTEMLANG_ANY;
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_AUTOCOMPLETE_CONFIGURATIONS autocomplete_config;
    uint32_t                        AC_plugin_search_handle;
    GSA_STRING_DATA                 ac_str;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_AC_lang_start_stop");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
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
            memset(&autocomplete_config, 0, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

            /* Fill the data for setting parambag */
            /* For SERACH configuration */
            autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
            autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
            autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
            autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
            autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
            autocomplete_config.max_results                           = 5U;
            autocomplete_config.time_out_limit                        = 5000U;
            autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
            autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
            autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
            autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;
            autocomplete_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
            GCPL_TEST_DBG_INFO(("Inside test case autocomplete_config.lang_handle = 0X%x",autocomplete_config.lang_handle));

            memset(test_data, 0, (32 * sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            /* For Keyword ---> dont forget to DELETE the system string */
            sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                        strlen(test_system_string_1),
                                                        SYSTEMSTRING_ENCODING_UTF8,
                                                        language,
                                                        true,
                                                        &test_system_string_handle_1);

            test_data[l_index].type                         = GSA_PARAM_TYPE_PERSON_TITLE;
            test_data[l_index].validity                     = GSA_PARAMETER_VALID;
            test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

            l_index++;

            test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
            test_data[l_index].validity                   = GSA_PARAMETER_VALID;
            test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
            test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);


            api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                        parambag_handle,
                                                        test_data,
                                                        2);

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

            /*Hope the mocks have doen s good job ;) of Param bag create and set
                                Now let us start the Auto complete test cases*/


            do
            {
                    /*Create AC session
                            1) Get the handle store it for start stop AC
                            2)pass the param bag
                            NOTE: Synchrnous call */
                    GCPL_TEST_create_AC_session(&AC_plugin_search_handle, parambag_handle);

                    /*
                                        Start Auto complete
                                        1)Create the required string STRING = "a" */

                    /*Create first system_string*/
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

                    ac_str.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                    ac_str.string.system_string = test_system_string_handle_1;

                    GCPL_TEST_start_AC(AC_plugin_search_handle,
                                                 &ac_str,
                                                 10,
                                                 MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN,
                                                 1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_stop_AC(AC_plugin_search_handle,
                                                MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN,
                                                1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_destroy_AC_session(AC_plugin_search_handle);
            }while(0);

            if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
            {
                sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
                CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
            }

            api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);

            if(GSA_API_STATUS_OK != api_status)
            {
                GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_ParameterBagDestroy failed api_status = ox%X",api_status));
                CU_ASSERT(0);
            }
            else
            {
                GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagDestroy passed"));
                CU_ASSERT(1);
            }
        }

        sleep(10);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_CMDC_Plugin_Init failed"));
        GCPL_TEST_DBG_INFO(("To help you Debug Status = %d",status));
        CU_ASSERT(0);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_AC_string_lang_start_stop(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "a";
    SYSTEMLANG_ISO639               language = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_AUTOCOMPLETE_CONFIGURATIONS autocomplete_config;
    uint32_t                        AC_plugin_search_handle;
    GSA_STRING_DATA                 ac_str;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_AC_string_lang_start_stop");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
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
            memset(&autocomplete_config, 0, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

            /* Fill the data for setting parambag */
            /* For SERACH configuration */
            autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
            autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
            autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
            autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
            autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
            autocomplete_config.max_results                           = 5U;
            autocomplete_config.time_out_limit                        = 5000U;
            autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
            autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
            autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
            autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;
            autocomplete_config.lang_handle                           = SYSTEMLANG_ANY;

            GCPL_TEST_DBG_INFO(("Inside test case autocomplete_config.lang_handle = 0X%x",autocomplete_config.lang_handle));

            memset(test_data, 0, (32 * sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            /* For Keyword ---> dont forget to DELETE the system string */
            sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                        strlen(test_system_string_1),
                                                        SYSTEMSTRING_ENCODING_UTF8,
                                                        language,
                                                        true,
                                                        &test_system_string_handle_1);

            test_data[l_index].type                         = GSA_PARAM_TYPE_PERSON_TITLE;
            test_data[l_index].validity                     = GSA_PARAMETER_VALID;
            test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            test_data[l_index].data.string_data.string.system_string = test_system_string_handle_1;

            l_index++;

            test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
            test_data[l_index].validity                   = GSA_PARAMETER_VALID;
            test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
            test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);


            api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                        parambag_handle,
                                                        test_data,
                                                        2);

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

            /*Hope the mocks have doen s good job ;) of Param bag create and set
                                Now let us start the Auto complete test cases*/


            do
            {
                    /*Create AC session
                            1) Get the handle store it for start stop AC
                            2)pass the param bag
                            NOTE: Synchrnous call */
                    GCPL_TEST_create_AC_session(&AC_plugin_search_handle, parambag_handle);

                    /*
                                        Start Auto complete
                                        1)Create the required string STRING = "a" */

                    /*Create first system_string*/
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

                    ac_str.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                    ac_str.string.system_string = test_system_string_handle_1;

                    GCPL_TEST_start_AC(AC_plugin_search_handle,
                                                 &ac_str,
                                                 10,
                                                 MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN,
                                                 1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_stop_AC(AC_plugin_search_handle,
                                                MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN,
                                                1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_destroy_AC_session(AC_plugin_search_handle);
            }while(0);

            if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
            {
                sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
                CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
            }

            api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);

            if(GSA_API_STATUS_OK != api_status)
            {
                GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_ParameterBagDestroy failed api_status = ox%X",api_status));
                CU_ASSERT(0);
            }
            else
            {
                GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagDestroy passed"));
                CU_ASSERT(1);
            }
        }

        sleep(10);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_CMDC_Plugin_Init failed"));
        GCPL_TEST_DBG_INFO(("To help you Debug Status = %d",status));
        CU_ASSERT(0);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

void GCPL_TEST_set_AC_configuration_only(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "a";
    SYSTEMLANG_ISO639               language = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_AUTOCOMPLETE_CONFIGURATIONS autocomplete_config;
    uint32_t                        AC_plugin_search_handle;
    GSA_STRING_DATA                 ac_str;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_set_AC_configuration_only");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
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
            /* Fill the data for setting parambag */
            /* For SERACH configuration */
            autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
            autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
            autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
            autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
            autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
            autocomplete_config.max_results                           = 5U;
            autocomplete_config.time_out_limit                        = 5000U;
            autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
            autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
            autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
            autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;
            autocomplete_config.lang_handle                           = SYSTEMLANG_ANY;

            test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
            test_data[l_index].validity                   = GSA_PARAMETER_VALID;
            test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
            test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);

            api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                        parambag_handle,
                                                        test_data,
                                                        1);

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

            /*Hope the mocks have doen s good job ;) of Param bag create and set
                                Now let us start the Auto complete test cases*/


            do
            {
                    /*Create AC session
                            1) Get the handle store it for start stop AC
                            2)pass the param bag
                            NOTE: Synchrnous call */
                    GCPL_TEST_create_AC_session(&AC_plugin_search_handle, parambag_handle);

                    /*
                                        Start Auto complete
                                        1)Create the required string STRING = "a" */

                    /*Create first system_string*/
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

                    ac_str.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                    ac_str.string.system_string = test_system_string_handle_1;

                    GCPL_TEST_start_AC(AC_plugin_search_handle,
                                                 &ac_str,
                                                 10,
                                                 MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN,
                                                 1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_stop_AC(AC_plugin_search_handle,
                                                MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN,
                                                1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_destroy_AC_session(AC_plugin_search_handle);
            }while(0);

            if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
            {
                sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
                CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
            }

            api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);

            if(GSA_API_STATUS_OK != api_status)
            {
                GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_ParameterBagDestroy failed api_status = ox%X",api_status));
                CU_ASSERT(0);
            }
            else
            {
                GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagDestroy passed"));
                CU_ASSERT(1);
            }
        }

        sleep(10);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_CMDC_Plugin_Init failed"));
        GCPL_TEST_DBG_INFO(("To help you Debug Status = %d",status));
        CU_ASSERT(0);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_AC_start_stop_multiple_AC_start(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string[3][GSA_MAX_RESULT_NAME_LENGTH] = {"a","an","and"};
    SYSTEMLANG_ISO639               language = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    GSA_SYSTEM_STRING               test_system_string_handle[3];
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_AUTOCOMPLETE_CONFIGURATIONS autocomplete_config;
    uint32_t                        AC_plugin_search_handle;
    GSA_STRING_DATA                 ac_str;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_AC_start_stop_multiple_AC_start");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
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
            /* Fill the data for setting parambag */
            /* For SERACH configuration */
            autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
            autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
            autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
            autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
            autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
            autocomplete_config.max_results                           = 5U;
            autocomplete_config.time_out_limit                        = 5000U;
            autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
            autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
            autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
            autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;
            autocomplete_config.lang_handle                           = SYSTEMLANG_ANY;

            test_data[l_index].type                         = GSA_PARAM_TYPE_GENRE;
            test_data[l_index].validity                     = GSA_PARAMETER_VALID;
            test_data[l_index].sources                      = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.int_value               = 22U;

            l_index++;

            test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
            test_data[l_index].validity                   = GSA_PARAMETER_VALID;
            test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
            test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);

            api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                        parambag_handle,
                                                        test_data,
                                                        2);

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

            /*Hope the mocks have doen s good job ;) of Param bag create and set
                                Now let us start the Auto complete test cases*/


            do
            {
                    /*Create AC session
                            1) Get the handle store it for start stop AC
                            2)pass the param bag
                            NOTE: Synchrnous call */
                    GCPL_TEST_create_AC_session(&AC_plugin_search_handle, parambag_handle);

                    for(l_index = 0U; l_index < 3U; l_index++)
                    {
                        /*
                                            Start Auto complete
                                            1)Create the required string STRING = "a" */

                        /*Create first system_string*/

                        test_system_string_handle[l_index] = SYSTEMSTRING_NULL_HANDLE;

                        sys_status = SYSTEMSTRING_Create((uint8_t *)&test_system_string[l_index][0],
                                                                strlen(&test_system_string[l_index][0]),
                                                                SYSTEMSTRING_ENCODING_UTF8,
                                                                language,
                                                                true,
                                                                &test_system_string_handle[l_index]);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            GCPL_TEST_DBG_ERROR(("SYSTEMSTRING_Create failed"));
                        }
                        else
                        {
                            GCPL_TEST_DBG_INFO(("test_system_string_handle %d systemstring handle created... handle = 0x%X",l_index, test_system_string_handle[l_index]));
                        }

                        ac_str.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                        ac_str.string.system_string = test_system_string_handle[l_index];

                        GCPL_TEST_start_AC(AC_plugin_search_handle,
                                                 &ac_str,
                                                 10,
                                                 MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN,
                                                 1);

                        /* waiting for semaphore from CB*/
                        (void) sem_wait(&f_cmdc_plugin_v2_sem);

                        GCPL_TEST_stop_AC(AC_plugin_search_handle,
                                                MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN,
                                                1);

                        /* waiting for semaphore from CB*/
                        (void) sem_wait(&f_cmdc_plugin_v2_sem);
                    }

                    GCPL_TEST_destroy_AC_session(AC_plugin_search_handle);
            }while(0);

            for(l_index = 0U; l_index < 3U; l_index++)
            {
                if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle[l_index])
                {
                    sys_status = SYSTEMSTRING_Destroy(test_system_string_handle[l_index]);
                    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
                }
            }

            api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);

            if(GSA_API_STATUS_OK != api_status)
            {
                GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_ParameterBagDestroy failed api_status = ox%X",api_status));
                CU_ASSERT(0);
            }
            else
            {
                GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagDestroy passed"));
                CU_ASSERT(1);
            }
        }

        sleep(10);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_CMDC_Plugin_Init failed"));
        GCPL_TEST_DBG_INFO(("To help you Debug Status = %d",status));
        CU_ASSERT(0);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_input_full_word_next_char_support(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "B";
    SYSTEMLANG_ISO639               language = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_AUTOCOMPLETE_CONFIGURATIONS autocomplete_config;
    uint32_t                        AC_plugin_search_handle;
    GSA_STRING_DATA                 ac_str;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_input_full_word_next_char_support");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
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
            memset(&autocomplete_config, 0, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

            /* Fill the data for setting parambag */
            /* For SEARCH configuration */
            autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
            autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
            autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
            autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
            autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
            autocomplete_config.max_results                           = 5U;
            autocomplete_config.time_out_limit                        = 5000U;
            autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
            autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
            autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
            autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;
            autocomplete_config.lang_handle                           = SYSTEMLANG_ANY;

            /* For Keyword ---> dont forget to DELETE the system string */
            sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                        strlen(test_system_string_1),
                                                        SYSTEMSTRING_ENCODING_UTF8,
                                                        language,
                                                        true,
                                                        &test_system_string_handle_1);

            test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
            test_data[l_index].validity                   = GSA_PARAMETER_VALID;
            test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
            test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);

            api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                        parambag_handle,
                                                        test_data,
                                                        1);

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

            /*Hope the mocks have doen s good job ;) of Param bag create and set
                                Now let us start the Auto complete test cases*/


            do
            {
                    /*Create AC session
                            1) Get the handle store it for start stop AC
                            2)pass the param bag
                            NOTE: Synchrnous call */
                    GCPL_TEST_create_AC_session(&AC_plugin_search_handle, parambag_handle);

                    /*
                                        Start Auto complete
                                        1)Create the required string STRING = "a" */

                    /*Create first system_string*/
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

                    ac_str.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                    ac_str.string.system_string = test_system_string_handle_1;

                    GCPL_TEST_start_AC(AC_plugin_search_handle,
                                                 &ac_str,
                                                 10,
                                                 MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN,
                                                 1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_stop_AC(AC_plugin_search_handle,
                                                MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN,
                                                1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_destroy_AC_session(AC_plugin_search_handle);
            }while(0);

            if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
            {
                sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
                CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
            }

            api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);

            if(GSA_API_STATUS_OK != api_status)
            {
                GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_ParameterBagDestroy failed api_status = ox%X",api_status));
                CU_ASSERT(0);
            }
            else
            {
                GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagDestroy passed"));
                CU_ASSERT(1);
            }
        }

        sleep(10);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_CMDC_Plugin_Init failed"));
        GCPL_TEST_DBG_INFO(("To help you Debug Status = %d",status));
        CU_ASSERT(0);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_next_char_support(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "a";
    SYSTEMLANG_ISO639               language = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_AUTOCOMPLETE_CONFIGURATIONS autocomplete_config;
    uint32_t                        AC_plugin_search_handle;
    GSA_STRING_DATA                 ac_str;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_next_char_support");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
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
            /* Fill the data for setting parambag */
            /* For SERACH configuration */
            autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
            autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
            autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
            autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
            autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
            autocomplete_config.max_results                           = 5U;
            autocomplete_config.time_out_limit                        = 5000U;
            autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
            autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
            autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
            autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;
            autocomplete_config.lang_handle                           = SYSTEMLANG_ANY;

            /* For Keyword ---> dont forget to DELETE the system string */
            sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                        strlen(test_system_string_1),
                                                        SYSTEMSTRING_ENCODING_UTF8,
                                                        language,
                                                        true,
                                                        &test_system_string_handle_1);

            test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
            test_data[l_index].validity                   = GSA_PARAMETER_VALID;
            test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
            test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);

            api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                        parambag_handle,
                                                        test_data,
                                                        1);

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

            /*Hope the mocks have doen s good job ;) of Param bag create and set
                                Now let us start the Auto complete test cases*/


            do
            {
                    /*Create AC session
                            1) Get the handle store it for start stop AC
                            2)pass the param bag
                            NOTE: Synchrnous call */
                    GCPL_TEST_create_AC_session(&AC_plugin_search_handle, parambag_handle);

                    /*
                                        Start Auto complete
                                        1)Create the required string STRING = "a" */

                    /*Create first system_string*/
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

                    ac_str.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                    ac_str.string.system_string = test_system_string_handle_1;

                    GCPL_TEST_start_AC(AC_plugin_search_handle,
                                                 &ac_str,
                                                 10,
                                                 MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN,
                                                 1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_stop_AC(AC_plugin_search_handle,
                                                MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN,
                                                1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_destroy_AC_session(AC_plugin_search_handle);
            }while(0);

            if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
            {
                sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
                CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
            }

            api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);

            if(GSA_API_STATUS_OK != api_status)
            {
                GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_ParameterBagDestroy failed api_status = ox%X",api_status));
                CU_ASSERT(0);
            }
            else
            {
                GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagDestroy passed"));
                CU_ASSERT(1);
            }
        }

        sleep(10);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_CMDC_Plugin_Init failed"));
        GCPL_TEST_DBG_INFO(("To help you Debug Status = %d",status));
        CU_ASSERT(0);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}


void GCPL_TEST_next_char_support_empty_string(void)
{
    GSA_CMDC_PLUGIN_API_STATUS      status = GSA_CMDC_PLUGIN_API_STATUS_OK;
    GSA_PARAMETER_BAG               parambag_handle;
    GSA_API_STATUS                  api_status;
    GSA_PARAMETER_BAG_PARAMETER     test_data[32];
    uint32_t                        l_index = 0U;
    uint8_t                         test_system_string_1[GSA_MAX_RESULT_NAME_LENGTH] = "";
    SYSTEMLANG_ISO639               language = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    GSA_SYSTEM_STRING               test_system_string_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS                   sys_status;
    GSA_PLUGIN_STATUS               plugin_rep_ststus;
    GSA_AUTOCOMPLETE_CONFIGURATIONS autocomplete_config;
    uint32_t                        AC_plugin_search_handle;
    GSA_STRING_DATA                 ac_str;
    uint32_t                        poolfree = 0U, poolfree_1 = 0U;

    GCPL_TEST_DBG_ENTER("GCPL_TEST_next_char_support_empty_string");

    cmdc_pb_server_set(0);

    poolfree = GCPL_TEST_check_memleak();

    if(GSA_CMDC_PLUGIN_API_STATUS_OK == status)
    {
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
            memset(&autocomplete_config, 0, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
            /* Fill the data for setting parambag */
            /* For SERACH configuration */
            autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
            autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
            autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
            autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
            autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
            autocomplete_config.max_results                           = 5U;
            autocomplete_config.time_out_limit                        = 5000U;
            autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
            autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
            autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
            autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;
            autocomplete_config.lang_handle                           = SYSTEMLANG_ANY;

            test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
            test_data[l_index].validity                   = GSA_PARAMETER_VALID;
            test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_VOD);
            test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
            test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);

            api_status =    MOCK_GSA_PARAMMGR_ParameterBagSetParameter(
                                                        parambag_handle,
                                                        test_data,
                                                        1);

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

            /*Hope the mocks have doen s good job ;) of Param bag create and set
                                Now let us start the Auto complete test cases*/


            do
            {
                    /*Create AC session
                            1) Get the handle store it for start stop AC
                            2)pass the param bag
                            NOTE: Synchrnous call */
                    GCPL_TEST_create_AC_session(&AC_plugin_search_handle, parambag_handle);

                    /*
                                        Start Auto complete
                                        1)Create the required empty string STRING = "" */

                    /*Create first system_string*/
                    sys_status = SYSTEMSTRING_Create((uint8_t *)test_system_string_1,
                                                            0U,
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

                    ac_str.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                    ac_str.string.system_string = test_system_string_handle_1;

                    GCPL_TEST_start_AC(AC_plugin_search_handle,
                                                 &ac_str,
                                                 10,
                                                 MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN,
                                                 1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_stop_AC(AC_plugin_search_handle,
                                                MOCK_GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN,
                                                1);

                    /* waiting for semaphore from CB*/
                    (void) sem_wait(&f_cmdc_plugin_v2_sem);

                    GCPL_TEST_destroy_AC_session(AC_plugin_search_handle);
            }while(0);

            if( SYSTEMSTRING_NULL_HANDLE != test_system_string_handle_1)
            {
                sys_status = SYSTEMSTRING_Destroy(test_system_string_handle_1);
                CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
            }

            api_status = MOCK_GSA_PARAMMGR_ParameterBagDestroy(parambag_handle);

            if(GSA_API_STATUS_OK != api_status)
            {
                GCPL_TEST_DBG_ERROR(("MOCK_GSA_PARAMMGR_ParameterBagDestroy failed api_status = ox%X",api_status));
                CU_ASSERT(0);
            }
            else
            {
                GCPL_TEST_DBG_INFO(("MOCK_GSA_PARAMMGR_ParameterBagDestroy passed"));
                CU_ASSERT(1);
            }
        }

        sleep(10);
    }
    else
    {
        GCPL_TEST_DBG_ERROR(("GSA_CMDC_Plugin_Init failed"));
        GCPL_TEST_DBG_INFO(("To help you Debug Status = %d",status));
        CU_ASSERT(0);
    }

    poolfree_1 = GCPL_TEST_check_memleak();

    if(poolfree != poolfree_1)
    CU_ASSERT(0);

    GCPL_TEST_DBG_EXIT(0U);
}

