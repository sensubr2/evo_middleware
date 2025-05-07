/*********************************************************************
* Copyright (c) 2010   : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
**********************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : GSA(Global Search Aggregator)
*  File Name           : gsa_search_5c_testcase.c
*  Author              : Gururaj Kheni
*  Originated          : 18/07/2011
*
*  Description         : This file contains GSA test cases
*
*********************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"

/* Intermodule includes */
#include "gsa.h"
#include "gsa_api.h"
#include "coredbg.h"
#include "systemstring.h"
#include "stdint.h"
#include "content_util.h"

/* Intramodule includes */
#include "gsa_testcase.h"

/* Macro declarations */
/* none */

/* ENUMS DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
/* none */


/* GLOBAL VARIABLE DECLERATIONS */
extern bool g_test_gsa_search_start_flag;              /* used for TC validation flag for search start */
extern bool g_test_gsa_search_retrieve_result_flag;    /* used for TC validation flag for search retrieve results */
extern bool g_test_gsa_search_stop_flag;               /* used for TC validation flag for search stop */
extern bool g_test_gsa_search_close_flag;              /* used for TC validation flag for search close */
extern bool g_test_gsa_autocomp_create_sess_flag;      /* used for TC validation flag for autocomp create */
extern bool g_test_gsa_autocomp_start_flag;            /* used for TC validation flag for autocomp start */
extern bool g_test_gsa_autocomp_destroy_sess_flag;     /* used for TC validation flag for autocomp destroy */
extern bool g_test_gsa_autocomp_stop_flag;             /* used for TC validation flag for autocomp stop */
extern TEST_GSA_USER_CTX_DATA g_test_gsa_tc_user_ctx;

TEST_GSA_SEARCH_INPUT_PARAMS g_test_gsa_astro5c_search_input_params[] = 
        {
/* index */ /*-- test case id --|-- num params --|-- search str --|-- start callbck --|-- retrieve callbck --|-- close callbck --\-- stop callbck --*/

/* Astro 5C: This test case to add the assets to wishlist by passing the content id's */
/* 1 */ {GSA_TESTCASE_601, 4, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* Astro 5C: This test case to add the assets to wishlist by passing the content id's */
/* 2 */ {GSA_TESTCASE_602, 4, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
            /* Astro 5C: This test case to add the assets to wishlist by passing the content id's */
/* 3 */ {GSA_TESTCASE_603, 4, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Astro 5C: This test case to add the assets to wishlist by passing the content id's */
/* 4 */ {GSA_TESTCASE_604, 4, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Astro 5C: This test case to search assets based on audio or subtitle languages */
/* 5 */ {GSA_TESTCASE_605, 2, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* Astro 5C: This test case to search assets based on audio or subtitle languages */
/* 6 */ {GSA_TESTCASE_606, 2, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* Astro 5C: This test case to search assets based on audio or subtitle languages */
/* 7 */ {GSA_TESTCASE_607, 2, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
            /* Astro 5C: This test case to search assets based on audio or subtitle languages */
/* 8 */ {GSA_TESTCASE_608, 2, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
/* 9 */ {GSA_TESTCASE_609, 4, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
/* 10*/ {GSA_TESTCASE_610, 4, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_FAILED, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},
/* 11*/ {GSA_TESTCASE_611, 4, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
/* 12*/ {GSA_TESTCASE_612, 4, (uint8_t *)"!@#$%^&*",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},


/* 13 */{GSA_TESTCASE_613, 4, (uint8_t *)"",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
/* 14 */{GSA_TESTCASE_614, 4, (uint8_t *)"",          GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
/* Astro 5C: This test case to list all the entitled to view  purchased events  */
/* 15 */ {GSA_TESTCASE_615, 5, (uint8_t *)"",  GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
/* 16 */ {GSA_TESTCASE_616, 5, (uint8_t *)"",  GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
/* 17 */ {GSA_TESTCASE_617, 5, (uint8_t *)"",  GSA_SEARCH_STATUS_FAILED, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},
/* 18 */ {GSA_TESTCASE_618, 5, (uint8_t *)"",  GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}
};


TEST_GSA_AUTOCOMP_INPUT_PARAMS g_test_gsa_astro5c_autocomp_input_params[] = 
{
/* index */ /*-- test case id --|-- num params --|-- search str --|-- create sess callbck st --|-- autocomp start callbck --|-- destroy sess callbck -- | -- autocomp stop callback --*/

    {GSA_TESTCASE_619, 1, (uint8_t *)"to",      GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

    /* Astro 5C: :Autocomplete content suggestion for string available in CMDC server with RETRIEVAL_TYPE_INCRMENTAL  */
    {GSA_TESTCASE_620, 1, (uint8_t *)"the",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

    {GSA_TESTCASE_621, 1, (uint8_t *)"VOD",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
    
        /* Astro 5C: :Autocomplete content suggestion for string available in CMDC server with RETRIEVAL_TYPE_INCRMENTAL  */
    {GSA_TESTCASE_622, 1, (uint8_t *)"The",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS}

};


/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_GSA_SetSearchParamsForEntitlement(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_handle);

static STATUS Test_GSA_SetParamsForWishlist(
                                uint16_t indx,
                                uint32_t source,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                GSA_CONTENT_IDENTIFIER_LIST *content_identifier_list);

static STATUS Test_GSA_FormContentIdentifierList(
                                uint16_t indx,
                                GSA_CONTENT_IDENTIFIER_LIST *content_identifier_list);

static STATUS Test_GSA_CreateContentIdentifier(
								uint8_t *program_id, 
								uint8_t *content_identifier);


static STATUS Test_GSA_SetSearchEntitlmntPurchacedEvnts(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_handle);

static STATUS Test_GSA_SetSearchEntitlmntPurchacedEvntsSI(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_handle);
static STATUS Test_GSA_SetSearchEntitlmntPurchacedEvntsInvalidSrc(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_handle);
static STATUS Test_GSA_SetMaxTimeoutForEntitlmntPurchacedEvnts(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_handle);

static STATUS Test_GSA_SetSearchLogicalOrAudioSubtitLang(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);

static STATUS Test_GSA_SetSearchParamsForMySubscription(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle);


static STATUS Test_GSA_SetValidParamsForMySubscription(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle);

static STATUS Test_GSA_SetInvalidSrcForMySubscription(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetInvalidClassificationIDForMySubscription(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle);

static STATUS Test_GSA_SetZeroTimeoutForMySubscription(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle);



/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForEntitlement
 *
 * Description   : Wrapper function to switch to required entitlement scenario
 *                 based on the test case ID
 *
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *                 [in]SYSTEMSTRING_Handle client_handle
 * 
 * Return        :  STATUS, OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForEntitlement(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_handle)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForEntitlement", 
        "[indx][src][TC_id]::[%u][%u][%u], sys_str_handle:[0x%x], reg_handle:[0x%x]--Entry",
        indx,source, g_test_gsa_astro5c_search_input_params[indx].testcase_id,
        sys_str_handle, reg_handle));

    switch(g_test_gsa_astro5c_search_input_params[indx].testcase_id)
    {
        case GSA_TESTCASE_615:
        {
            status = Test_GSA_SetSearchEntitlmntPurchacedEvnts(indx,
				                                            source,
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            reg_handle,
                                                            client_handle);
        }
        break;
        
        case GSA_TESTCASE_616:
        {
            status = Test_GSA_SetSearchEntitlmntPurchacedEvntsSI(indx,
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            reg_handle,
                                                            client_handle);
        }   
        break;

        case GSA_TESTCASE_617:
        {
            status = Test_GSA_SetSearchEntitlmntPurchacedEvntsInvalidSrc(indx,
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            reg_handle,
                                                            client_handle);
        }   
        break;

        case GSA_TESTCASE_618:
        {
            status = Test_GSA_SetMaxTimeoutForEntitlmntPurchacedEvnts(indx,
				                                            source,
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            reg_handle,
                                                            client_handle);
        }   
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForEntitlement", "<<<<< default case >>>>>"));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForEntitlement", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForMySubscription
 *
 * Description   : Wrapper function to switch to required MySubscription scenario
 *                 based on the test case ID
 *
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        :  STATUS, OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForMySubscription(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMySubscription", 
        "[indx][src][TC_id]::[%u][%u][%u], sys_str_handle:[0x%x], reg_handle:[0x%x]--Entry",
        indx, source,g_test_gsa_astro5c_search_input_params[indx].testcase_id,
        sys_str_handle, reg_handle));

    switch(g_test_gsa_astro5c_search_input_params[indx].testcase_id)
    {
        case GSA_TESTCASE_609:
        {
            status = Test_GSA_SetValidParamsForMySubscription(indx,
				                                source,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle);
        }
        break;
        
        case GSA_TESTCASE_610:
        {
            status = Test_GSA_SetInvalidSrcForMySubscription(indx,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle);
        }   
        break;

        case GSA_TESTCASE_611:
        {
            status = Test_GSA_SetInvalidClassificationIDForMySubscription(indx,
				                                source,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle);

        }   
        break;

        case GSA_TESTCASE_612:
        {
            status = Test_GSA_SetZeroTimeoutForMySubscription(indx,
				                                source,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle);
        }   
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForMySubscription", "<<<<< default case >>>>>"));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMySubscription", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetParamsForWishlist
 *
 * Description   : configure the search type for adding assests to wishlist
 *
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *                 [in]GSA_CONTENT_IDENTIFIER_LIST *content_identifier_list
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetParamsForWishlist(
                                uint16_t indx,
                                uint32_t source,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                GSA_CONTENT_IDENTIFIER_LIST *content_identifier_list)
{
    STATUS               status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetParamsForWishlist", 
        "[indx][source][TC_id]::[%u][source][%u]--Entry",
        indx, source, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = source;
        search_cfg->max_results_req                     = TEST_GSA_MAX_NUM_OF_RESULTS_REQ;
        search_cfg->partial_threshold                   = TEST_GSA_PARTIAL_SEARCH_RESULTS;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_VOD;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                = GSA_SEARCH_SOURCE_VOD;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                = GSA_SEARCH_SOURCE_VOD;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle; 

        param_bag[3].type                   = GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST;
        param_bag[3].sources                = GSA_SEARCH_SOURCE_VOD;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;

        if(OK == (status = Test_GSA_FormContentIdentifierList(indx, content_identifier_list))) 
		{
            param_bag[3].data.aggr_data.data_len = sizeof(GSA_CONTENT_IDENTIFIER_LIST);
            param_bag[3].data.aggr_data.pData = content_identifier_list;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetParamsForWishlist", 
            "Return status of Test_GSA_FormContentIdentifierList: false"));
            status = NOT_OK;
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetParamsForWishlist", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetParamsForWishlist", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_CreateContentIdentifier
 *
 * Description   : create content identifier by calling content util api
 *
 * Param         : [in]uint8_t *program_id,
 *                 [out]uint8_t *content_identifier
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_CreateContentIdentifier(uint8_t *program_id, uint8_t *content_identifier)
{
	CU_CONTENT_REFERENCE content_ref;
	STATUS cu_status = NOT_OK;

	DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_CreateContentIdentifier", 
                "Entry"));

	memset(&content_ref, 0x0U, sizeof(CU_CONTENT_REFERENCE));

	content_ref.content_id = program_id;

	if(NULL != content_ref.content_id)
	{
		content_ref.content_instance_id = program_id;

		if(NULL != content_ref.content_instance_id)
		{
			cu_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
												 CU_CONTENT_TYPE_VOD,
												 (void *)&content_ref,
												 (uint8_t *)(content_identifier),
												 MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

			APIFree(content_ref.content_instance_id);
		}
		else
		{
			DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_CreateContentIdentifier", 
                "Failed to get Content instance id string"));
		}
		APIFree(content_ref.content_id);
	}
	else
	{
		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_CreateContentIdentifier", 
                "Failed to get Content id string"));
	}

	DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_CreateContentIdentifier", 
                "Exit return status - [%u]", cu_status));
	return cu_status;
}


/******************************************************************************
 * Function Name : Test_GSA_FormContentIdentifierList
 *
 * Description   : configure the search type for adding assests to wishlist
 *
 * Param         : [in]uint16_t indx,
 *                 [in]GSA_PLAIN_STRING *plain_string,
 *                 [in]uint8_t nb_identifier
 *                 [out]GSA_CONTENT_IDENTIFIER_LIST *content_identifier_list
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_FormContentIdentifierList(
                                uint16_t indx,
                                GSA_CONTENT_IDENTIFIER_LIST *content_identifier_list)
{
    STATUS               status = OK;
    uint8_t              loop_index = 0;
    uint8_t              *content_identifier[10] = {0};
    uint8_t              *temp_string = NULL;
    uint8_t              length = 0;
	GSA_PLAIN_STRING     *plain_string = NULL;
    uint8_t              nb_identifier = 2;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_FormContentIdentifierList", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

	do {
		/* Memory allocation for content identifiers */
		while(loop_index < 10)
		{
			if ((content_identifier[loop_index] = APIMalloc(sizeof(uint8_t) * GSA_MAX_CONTENT_IDENTIFIER_LEN)) == NULL)
			{
				DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	                "Test_GSA_FormContentIdentifierList", 
	                "Memory allocation for content_identifier FAILS"));
				status = NOT_OK;
				break;
			}
			loop_index++;
		}
		if(status != OK)
		{
			DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	                "Test_GSA_FormContentIdentifierList", 
	                "Memory allocation for content_identifier[%u] FAILS", loop_index));
			break;
		}
		else
		{
			DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	                "Test_GSA_FormContentIdentifierList", 
	                "Memory allocation is successful loop_index-[%u]", loop_index));
		}

	    /* Prepare plain string given number of assets */
	    if(g_test_gsa_astro5c_search_input_params[indx].testcase_id == GSA_TESTCASE_601)
	    {
	    	if(OK == Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_1_NOT_EXPIRED, content_identifier[0]))
	    	{
	    		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	                "Test_GSA_FormContentIdentifierList", 
	                "TEST_GSA_CONTENT_ID_1_NOT_EXPIRED got content_identifier- [%s]", content_identifier[0]));
			}
			else
			{
				status = NOT_OK;
				break;
			}
			if(OK == Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_2_NOT_EXPIRED, content_identifier[1]))
	    	{
	    		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	                "Test_GSA_FormContentIdentifierList", 
	                "TEST_GSA_CONTENT_ID_2_NOT_EXPIRED got content_identifier - [%s]", content_identifier[1]));
			}
			else
			{
				status = NOT_OK;
				break;
			}
	    }
	    else if(g_test_gsa_astro5c_search_input_params[indx].testcase_id == GSA_TESTCASE_602) 
	    {
	    	if(OK == Test_GSA_CreateContentIdentifier(CI_DROID_EXPIRED1, content_identifier[0]))
	    	{
	    		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	                "Test_GSA_FormContentIdentifierList", 
	                "CI_DROID_EXPIRED1 got content_identifier- [%s]", content_identifier[0]));
			}
			else
			{
				status = NOT_OK;
				break;
			}
			if(OK == Test_GSA_CreateContentIdentifier(CI_DROID_EXPIRED2, content_identifier[1]))
	    	{
	    		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	                "Test_GSA_FormContentIdentifierList", 
	                "CI_DROID_EXPIRED2 got content_identifier- [%s]", content_identifier[1]));
			}
			else
			{
				status = NOT_OK;
				break;
			}
	    }
	    else if(g_test_gsa_astro5c_search_input_params[indx].testcase_id == GSA_TESTCASE_603) 
	    {
	    	if(OK == Test_GSA_CreateContentIdentifier(CI_DROID_PURCHASED1, content_identifier[0]))
	    	{
	    		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	                "Test_GSA_FormContentIdentifierList", 
	                "TEST_GSA_CONTENT_ID_1_PURCHASED got content_identifier- [%s]", content_identifier[0]));
			}
			else
			{
				status = NOT_OK;
				break;
			}
			if(OK == Test_GSA_CreateContentIdentifier(CI_DROID_PURCHASED2, content_identifier[1]))
	    	{
	    		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	                "Test_GSA_FormContentIdentifierList", 
	                "TEST_GSA_CONTENT_ID_2_PURCHASED got content_identifier- [%s]", content_identifier[1]));
			}
			else
			{
				status = NOT_OK;
				break;
			}
	    }
	    else if(g_test_gsa_astro5c_search_input_params[indx].testcase_id == GSA_TESTCASE_604) 
	    {
		    /* 
		     * There is a requirement to test for adding 30 assets but, right now 30 assets 
		     * are not supported so disabled but enable once supported 
		     */
	        #if 0 
	        content_identifier[0] = TEST_GSA_CONTENT_ID_1_NOT_EXPIRED;
	        content_identifier[1] = TEST_GSA_CONTENT_ID_2_NOT_EXPIRED;
	        content_identifier[2] = TEST_GSA_CONTENT_ID_3_NOT_EXPIRED;
	        content_identifier[3] = TEST_GSA_CONTENT_ID_4_NOT_EXPIRED;
	        content_identifier[4] = TEST_GSA_CONTENT_ID_5_NOT_EXPIRED;
	        content_identifier[5] = TEST_GSA_CONTENT_ID_6_NOT_EXPIRED;
	        content_identifier[6] = TEST_GSA_CONTENT_ID_7_NOT_EXPIRED;
	        content_identifier[7] = TEST_GSA_CONTENT_ID_8_NOT_EXPIRED;
	        content_identifier[8] = TEST_GSA_CONTENT_ID_9_NOT_EXPIRED;
	        content_identifier[9] = TEST_GSA_CONTENT_ID_10_NOT_EXPIRED;
	        content_identifier[10] = TEST_GSA_CONTENT_ID_11_NOT_EXPIRED;
	        content_identifier[11] = TEST_GSA_CONTENT_ID_12_NOT_EXPIRED;
	        content_identifier[12] = TEST_GSA_CONTENT_ID_13_NOT_EXPIRED;
	        content_identifier[13] = TEST_GSA_CONTENT_ID_14_NOT_EXPIRED;
	        content_identifier[14] = TEST_GSA_CONTENT_ID_15_NOT_EXPIRED;
	        content_identifier[15] = TEST_GSA_CONTENT_ID_16_NOT_EXPIRED;
	        content_identifier[16] = TEST_GSA_CONTENT_ID_17_NOT_EXPIRED;
	        content_identifier[17] = TEST_GSA_CONTENT_ID_18_NOT_EXPIRED;
	        content_identifier[18] = TEST_GSA_CONTENT_ID_19_NOT_EXPIRED;
	        content_identifier[19] = TEST_GSA_CONTENT_ID_20_NOT_EXPIRED;
	        content_identifier[20] = TEST_GSA_CONTENT_ID_21_NOT_EXPIRED;
	        content_identifier[21] = TEST_GSA_CONTENT_ID_22_NOT_EXPIRED;
	        content_identifier[22] = TEST_GSA_CONTENT_ID_23_NOT_EXPIRED;
	        content_identifier[23] = TEST_GSA_CONTENT_ID_24_NOT_EXPIRED;
	        content_identifier[24] = TEST_GSA_CONTENT_ID_25_NOT_EXPIRED;
	        content_identifier[25] = TEST_GSA_CONTENT_ID_26_NOT_EXPIRED;
	        content_identifier[26] = TEST_GSA_CONTENT_ID_27_NOT_EXPIRED;
	        content_identifier[27] = TEST_GSA_CONTENT_ID_28_NOT_EXPIRED;
	        content_identifier[28] = TEST_GSA_CONTENT_ID_29_NOT_EXPIRED;
	        content_identifier[29] = TEST_GSA_CONTENT_ID_30_NOT_EXPIRED;
	      #endif
	        nb_identifier = 10;
	        /* Add maximum number of assets supported for wishList */
			if(OK != Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_9_NOT_EXPIRED, content_identifier[0]))
	    	{
	        	status = NOT_OK;
				break;
			}
			if(OK != Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_10_NOT_EXPIRED, content_identifier[1]))
	    	{
	        	status = NOT_OK;
				break;
			}
			if(OK != Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_11_NOT_EXPIRED, content_identifier[2]))
	    	{
	        	status = NOT_OK;
				break;
			}
			if(OK != Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_12_NOT_EXPIRED, content_identifier[3]))
	    	{
	        	status = NOT_OK;
				break;
			}
			if(OK != Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_5_NOT_EXPIRED, content_identifier[4]))
	    	{
	        	status = NOT_OK;
				break;
			}
			if(OK != Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_6_NOT_EXPIRED, content_identifier[5]))
	    	{
	        	status = NOT_OK;
				break;
			}
			if(OK != Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_7_NOT_EXPIRED, content_identifier[6]))
	    	{
	        	status = NOT_OK;
				break;
			}
			if(OK != Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_8_NOT_EXPIRED, content_identifier[7]))
	    	{
	        	status = NOT_OK;
				break;
			}
			if(OK != Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_1_NOT_EXPIRED, content_identifier[8]))
	    	{
	        	status = NOT_OK;
				break;
			}
			if(OK != Test_GSA_CreateContentIdentifier(TEST_GSA_CONTENT_ID_4_NOT_EXPIRED, content_identifier[9]))
	    	{
	        	status = NOT_OK;
				break;
			}
	    }
	        
	    if ((plain_string = APIMalloc(sizeof(GSA_PLAIN_STRING) * nb_identifier)) != NULL )
	    {
	        memset(plain_string,0x0U,(sizeof(GSA_PLAIN_STRING)* nb_identifier));

	        for(loop_index = 0U; loop_index < nb_identifier; ++loop_index)
	        {
	            length = strlen(content_identifier[loop_index]) + 1;

	            if( NULL == (temp_string = APIMalloc(length)))
	            {
	                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	                    "Test_GSA_FormContentIdentifierList", 
	                    "Memory allocation for temp_string FAILED size: %u", length));
					status = NOT_OK;
	                break;
	            }

	            memset(temp_string,0x00,length);
	            memcpy(temp_string,content_identifier[loop_index],length);

	            plain_string[loop_index].pString = temp_string;
	            plain_string[loop_index].string_len = length - 1;
	        }
	        content_identifier_list->nb_identifiers = nb_identifier;
	        content_identifier_list->content_identifier = plain_string;
	    }
	    else
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
		        "Test_GSA_FormContentIdentifierList", 
	            "Memory allocation for plain_string FAILED size: %u", 
	            sizeof(GSA_PLAIN_STRING) * nb_identifier));
	        status = NOT_OK;
	    }
	}while(0);

	loop_index = 0;
	while(loop_index < 10)
	{
		APIFree(content_identifier[loop_index]);
		loop_index++;
	}
	APIFree(plain_string);
	APIFree(temp_string);
	
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_FormContentIdentifierList", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchEntitlmntPurchacedEvnts
 *
 * Description   : configure the search type for enititled to view purchased 
 *                 events
 *
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *                 [in]SYSTEMSTRING_Handle client_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchEntitlmntPurchacedEvnts(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchEntitlmntPurchacedEvnts", 
        "[indx][src][TC_id]::[%u][%u][%u]--Entry",
        indx,source, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = source;
        search_cfg->max_results_req                     = TEST_GSA_MAX_NUM_OF_RESULTS_REQ;
        search_cfg->partial_threshold                   = TEST_GSA_PARTIAL_SEARCH_RESULTS;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = TEST_GSA_DISABLE_STRING_FIELDS;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = source;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle; 

        param_bag[3].type                   = GSA_PARAM_TYPE_CLIENT_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = client_handle;
        
        param_bag[4].type                   = GSA_PARAM_TYPE_MY_ENTITLEMENTS;
        param_bag[4].sources                = source;
        param_bag[4].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[4].validity               = GSA_PARAMETER_VALID;
        param_bag[4].data.int_value         = (uint32_t *)TRUE;
      
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchEntitlmntPurchacedEvnts", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchEntitlmntPurchacedEvnts", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchEntitlmntPurchacedEvntsSI
 *
 * Description   : configure the search type for enititled to view purchased 
 *                 events
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchEntitlmntPurchacedEvntsSI(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchEntitlmntPurchacedEvntsSI", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->max_results_req                     = TEST_GSA_MAX_NUM_OF_RESULTS_REQ;
        search_cfg->partial_threshold                   = TEST_GSA_PARTIAL_SEARCH_RESULTS;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = TEST_GSA_DISABLE_STRING_FIELDS;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_SI;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                = GSA_SEARCH_SOURCE_SI;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                = GSA_SEARCH_SOURCE_SI;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle; 

        param_bag[3].type                   = GSA_PARAM_TYPE_CLIENT_ID;
        param_bag[3].sources                = GSA_SEARCH_SOURCE_SI;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = client_handle;
        
        param_bag[4].type                   = GSA_PARAM_TYPE_MY_ENTITLEMENTS;
        param_bag[4].sources                = GSA_SEARCH_SOURCE_SI;
        param_bag[4].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[4].validity               = GSA_PARAMETER_VALID;
        param_bag[4].data.int_value         = (uint32_t *)TRUE;
      
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchEntitlmntPurchacedEvntsSI", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchEntitlmntPurchacedEvntsSI", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchEntitlmntPurchacedEvntsInvalidSrc
 *
 * Description   : configure the search type for enititled to view purchased 
 *                 events
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchEntitlmntPurchacedEvntsInvalidSrc(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchEntitlmntPurchacedEvntsInvalidSrc", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_INVALID;
        search_cfg->max_results_req                     = TEST_GSA_MAX_NUM_OF_RESULTS_REQ;
        search_cfg->partial_threshold                   = TEST_GSA_PARTIAL_SEARCH_RESULTS;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = TEST_GSA_DISABLE_STRING_FIELDS;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_INVALID;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                = GSA_SEARCH_SOURCE_INVALID;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                = GSA_SEARCH_SOURCE_INVALID;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle; 

        param_bag[3].type                   = GSA_PARAM_TYPE_CLIENT_ID;
        param_bag[3].sources                = GSA_SEARCH_SOURCE_INVALID;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = client_handle;
        
        param_bag[4].type                   = GSA_PARAM_TYPE_MY_ENTITLEMENTS;
        param_bag[4].sources                = GSA_SEARCH_SOURCE_INVALID;
        param_bag[4].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[4].validity               = GSA_PARAMETER_VALID;
        param_bag[4].data.int_value         = (uint32_t *)TRUE;
      
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchEntitlmntPurchacedEvntsSI", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchEntitlmntPurchacedEvntsInvalidSrc", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetMaxTimeoutForEntitlmntPurchacedEvnts
 *
 * Description   : configure the search type for enititled to view purchased 
 *                 events
 *
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetMaxTimeoutForEntitlmntPurchacedEvnts(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetMaxTimeoutForEntitlmntPurchacedEvnts", 
        "[indx][src][TC_id]::[%u][%u][%u]--Entry",
        indx, source,g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = source;
        search_cfg->max_results_req                     = 2;
        search_cfg->partial_threshold                   = 0;
        search_cfg->time_out_limit                      = TEST_GSA_NO_TIME_OUT_LIMIT_0;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = TEST_GSA_DISABLE_STRING_FIELDS;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = source;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle; 

        param_bag[3].type                   = GSA_PARAM_TYPE_CLIENT_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = client_handle;
        
        param_bag[4].type                   = GSA_PARAM_TYPE_MY_ENTITLEMENTS;
        param_bag[4].sources                = source;
        param_bag[4].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[4].validity               = GSA_PARAMETER_VALID;
        param_bag[4].data.int_value         = (uint32_t *)TRUE;
      
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetMaxTimeoutForEntitlmntPurchacedEvnts", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetMaxTimeoutForEntitlmntPurchacedEvnts", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchLogicalOrAudioSubtitLang
 *
 * Description   : configure the search type to logical OR language search for 
 *                 audio and subtitle.
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchLogicalOrAudioSubtitLang(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchLogicalOrAudioSubtitLang", 
        "[indx][src][TC_id]::[%u][%y][%u]--Entry",
        indx, source, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = source;
        search_cfg->max_results_req                     = TEST_GSA_MAX_NUM_OF_RESULTS_REQ;
        search_cfg->partial_threshold                   = TEST_GSA_PARTIAL_SEARCH_RESULTS;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = source;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        /* Configure 3 assets in CDMC server */
        /* 1. Asset1 with audio lang English and subtitle lang English */
        /* 2. Asset2 with audio lang English and subtitle lang French  */
        /* 3. Asset3 with audio lang german and subtitle lang English  */
        /* 4. No Assets with Audio and subtitle language as Hebrew */

        param_bag[1].type                   = GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        if(g_test_gsa_astro5c_search_input_params[indx].testcase_id == GSA_TESTCASE_605)
        {
            /* As per above configuration assets 1, 2 and 3 are listed with english
            as either audio or subtitle language */
            param_bag[1].data.aggr_data.pData   = SYSTEMLANG_ISO639_ENGLISH;
        }
        else if(g_test_gsa_astro5c_search_input_params[indx].testcase_id == GSA_TESTCASE_606)
        {
            /* As per above configuration asset 2 with french as subtitle lang is listed */
            param_bag[1].data.aggr_data.pData   = SYSTEMLANG_ISO639_FRENCH;
        }
        else if(g_test_gsa_astro5c_search_input_params[indx].testcase_id == GSA_TESTCASE_607)
        {
            /* As per above configuration asset 3 with german as Audio lang is listed */
            param_bag[1].data.aggr_data.pData   = SYSTEMLANG_ISO639_GERMAN;
        }
        else if(g_test_gsa_astro5c_search_input_params[indx].testcase_id == GSA_TESTCASE_608)
        {
            /* As per above configuration, no assets are listed with hebrew as either audio
            or subtitle language */
            param_bag[1].data.aggr_data.pData   = SYSTEMLANG_ISO639_HEBREW;
        }
        param_bag[1].data.aggr_data.data_len  = sizeof(SYSTEMLANG_ISO639);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchLogicalOrAudioSubtitLang", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchLogicalOrAudioSubtitLang", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetValidParamsForMySubscription
 *
 * Description   : configure the search type for enititled to view purchased 
 *                 events
 *
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetValidParamsForMySubscription(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetValidParamsForMySubscription", 
        "[indx][source][TC_id]::[%u][%u][%u]--Entry",
        indx,source, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = source;
        search_cfg->max_results_req                     = TEST_GSA_MAX_NUM_OF_RESULTS_REQ;
        search_cfg->partial_threshold                   = TEST_GSA_PARTIAL_SEARCH_RESULTS;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = TEST_GSA_DISABLE_STRING_FIELDS;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = source;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle; 

        param_bag[3].type                   = GSA_PARAM_TYPE_CLASSIFICATION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value         = TEST_GSA_CLASSIFICATION_ID_1;
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetValidParamsForMySubscription", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetValidParamsForMySubscription", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetInvalidSrcForMySubscription
 *
 * Description   : configure the search type for enititled to view purchased 
 *                 events
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetInvalidSrcForMySubscription(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetInvalidSrcForMySubscription", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_INVALID;
        search_cfg->max_results_req                     = TEST_GSA_MAX_NUM_OF_RESULTS_REQ;
        search_cfg->partial_threshold                   = TEST_GSA_PARTIAL_SEARCH_RESULTS;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = TEST_GSA_DISABLE_STRING_FIELDS;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_INVALID;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                = GSA_SEARCH_SOURCE_INVALID;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                = GSA_SEARCH_SOURCE_INVALID;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle; 

        param_bag[3].type                   = GSA_PARAM_TYPE_CLASSIFICATION_ID;
        param_bag[3].sources                = GSA_SEARCH_SOURCE_INVALID;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value         = TEST_GSA_CLASSIFICATION_ID_1;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetInvalidSrcForMySubscription", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetInvalidSrcForMySubscription", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetInvalidClassificationIDForMySubscription
 *
 * Description   : configure the search type for enititled to view purchased 
 *                 events
 *
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetInvalidClassificationIDForMySubscription(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetInvalidClassificationIDForMySubscription", 
        "[indx][src][TC_id]::[%u][%u][%u]--Entry",
        indx,source, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = source;
        search_cfg->max_results_req                     = TEST_GSA_MAX_NUM_OF_RESULTS_REQ;
        search_cfg->partial_threshold                   = TEST_GSA_PARTIAL_SEARCH_RESULTS;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = TEST_GSA_DISABLE_STRING_FIELDS;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = source;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle; 

        param_bag[3].type                   = GSA_PARAM_TYPE_CLASSIFICATION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value         = TEST_GSA_INVALID_CLASSIFICATION_ID;
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetInvalidClassificationIDForMySubscription", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetInvalidClassificationIDForMySubscription", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetZeroTimeoutForMySubscription
 *
 * Description   : configure the search type for enititled to view purchased 
 *                 events
 *
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetZeroTimeoutForMySubscription(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetZeroTimeoutForMySubscription", 
        "[indx][source][TC_id]::[%u][%u][%u]--Entry",
        indx,source, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = source;
        search_cfg->max_results_req                     = TEST_GSA_MAX_NUM_OF_RESULTS_REQ;
        search_cfg->partial_threshold                   = TEST_GSA_PARTIAL_SEARCH_RESULTS;
        search_cfg->time_out_limit                      = TEST_GSA_NO_TIME_OUT_LIMIT_0;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = TEST_GSA_DISABLE_STRING_FIELDS;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = source;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle; 

        param_bag[3].type                   = GSA_PARAM_TYPE_CLASSIFICATION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value         = TEST_GSA_CLASSIFICATION_ID_1;

    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetZeroTimeoutForMySubscription", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetZeroTimeoutForMySubscription", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForSequentialSorting
 *
 * Description   : configure the search paramters to perfrom 
 *                 sequential sorting.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForSequentialSorting(
                                uint16_t indx,
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForSequentialSorting", 
        "[indx][src][TC_id]::[%u][%u][%u]--Entry",
        indx,source, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_SEQUENCE;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = TEST_GSA_NUM_OF_SORT_CRITERION;
        search_cfg->source_list.num_sources             = TEST_GSA_NUM_OF_SOURCES_1;
        search_cfg->source_list.source[0]               = source;
        search_cfg->max_results_req                     = 5;
        search_cfg->partial_threshold                   = 1;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = TEST_GSA_DISABLE_STRING_FIELDS;
        search_cfg->is_collapse_disabled                = false;
		search_cfg->lang_handle 						= *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = source;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle;

        param_bag[3].type                   = GSA_PARAM_TYPE_CLASSIFICATION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        if(g_test_gsa_astro5c_search_input_params[indx].testcase_id == GSA_TESTCASE_613)
        {
            param_bag[3].data.int_value         = TEST_GSA_CLASSIFICATION_ID_1;
        }
        else
        {
            param_bag[3].data.int_value         = TEST_GSA_INVALID_CLASSIFICATION_ID;
        }   
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForSequentialSorting", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForSequentialSorting", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetAutoCompParamsForIncremContSugestion
 *
 * Description   : configure the autocomp paramters to perfrom 
 *                 search operation for event title.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]uint32_t source,
 *                 [in]GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetAutoCompParamsForIncremContSugestion(
                                uint16_t indx,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutoCompParamsForIncremContSugestion", 
        "[indx][src][TC_id]::[%u][%u][%u]--Entry",
        indx,source, g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id));

    if((autocomp_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        autocomp_cfg->sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        autocomp_cfg->sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomp_cfg->sort_criteria.num_sort_criterion      = 1;
        autocomp_cfg->next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
        autocomp_cfg->available_keywords_display            = GSA_DISPLAY_AVAILABLE_KEYWORDS_ENBALE;
        autocomp_cfg->time_out_limit                        = 1000* 50; //TEST_GSA_TIME_OUT_LIMIT;
        autocomp_cfg->max_results                           = TEST_GSA_MAX_RESULTS_25;
        autocomp_cfg->search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        autocomp_cfg->char_encoding                         = GSA_ENCODING_UTF8;
        autocomp_cfg->string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_cfg->search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;
        if(g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id == GSA_TESTCASE_619)
            autocomp_cfg->string_fields                         = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        else if(g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id == GSA_TESTCASE_620)
            autocomp_cfg->string_fields                         = GSA_SEARCH_STRING_FIELD_CREDIT;
        else if(g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id == GSA_TESTCASE_621)
            autocomp_cfg->string_fields                         = GSA_SEARCH_STRING_FIELD_KEYWORD;
        else if(g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id == GSA_TESTCASE_622)
            autocomp_cfg->string_fields                         = GSA_SEARCH_STRING_FIELD_SYNOPSIS;
        /* Autocomplete retieval type incremental for Astro phase 5C */
        autocomp_cfg->autocomplete_type                     = GSA_AUTOCOMPLETE_TYPE_INCREMENTAL;
        
        param_bag->type                     = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        param_bag->sources                  = source;
        param_bag->operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag->validity                 = GSA_PARAMETER_VALID;
        param_bag->data.aggr_data.pData     = autocomp_cfg;
        param_bag->data.aggr_data.data_len  = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetAutoCompParamsForIncremContSugestion", 
            "<<<<< invalid params for autocomp_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutoCompParamsForIncremContSugestion", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_CloseAndDestroyHandles
 *
 * Description   : close and destroy search handles for system string, region handle,
 *                  search handle and parambag handle
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle,
 *                 [in]SYSTEMSTRING_Handle reg_handle,
 *                 [in]GSA_OPERATION_HANDLE search_handle,
 *                 [in]GSA_PARAMETER_BAG param_bag_handle,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_CloseAndDestroyHandles(uint16_t indx,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        SYSTEMSTRING_Handle reg_handle,
                                        GSA_OPERATION_HANDLE search_handle,
                                        GSA_PARAMETER_BAG param_bag_handle)
{
    STATUS                  status = OK;
    GSA_API_STATUS          gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    SYSTEM_STATUS           sys_status;
    GSA_USER_COOKIE         user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_CloseAndDestroyHandles", 
        "[indx][TC_id]::[%u][%u]--Entry\nsys_str_handle:[0x%x]\nreg_handle:[0x%x]\nsearch_handle:[0x%x]\nparam_bag_handle:[0x%x]",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id,
        sys_str_handle, reg_handle, search_handle, param_bag_handle));

    /* destroy system string for sys_str_handle */
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {            
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, sys_str_handle:[0x%x], sys_status:[%u]",
                sys_str_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* destroy system string for reg_handle */
    if(reg_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(reg_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, reg_handle:[0x%x], sys_status:[%u]",
                reg_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* close search */
    if(search_handle != TEST_GSA_OPERATION_INVALID_HANDLE)
    {
        /* user ctx for search close */
        g_test_gsa_tc_user_ctx.testcase_id = 
                g_test_gsa_astro5c_search_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandles", "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(
                        search_handle, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSA_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandles", 
                "<<<<< search close FAILED >>>>>, search_handle:[0x%x], gsa_status:[%u]", 
                search_handle,
                gsa_status));
            status = NOT_OK;
        }
        
        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandles", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
    }

    /* destroy param bag */
    if(param_bag_handle != TEST_GSA_OPERATION_INVALID_HANDLE)
    {        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandles", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandles", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:[%u]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_CloseAndDestroyHandles", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return(status);
}


/******************************************************************************
 * Function Name : Test_GSA_CloseAndDestroyHandlesForLogicalOr
 *
 * Description   : close and destroy search handles for system string,
 *                  search handle and parambag handle
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle,
 *                 [in]GSA_OPERATION_HANDLE search_handle
 *                 [in]GSA_PARAMETER_BAG param_bag_handle,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_CloseAndDestroyHandlesForLogicalOr(uint16_t indx,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_OPERATION_HANDLE search_handle,
                                        GSA_PARAMETER_BAG param_bag_handle)
{
    STATUS                  status = OK;
    GSA_API_STATUS          gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    SYSTEM_STATUS           sys_status;
    GSA_USER_COOKIE         user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_CloseAndDestroyHandles", 
        "[indx][TC_id]::[%u][%u]--Entry\nsys_str_handle:[0x%x]\n search_handle:[0x%x]\nparam_bag_handle:[0x%x]",
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id,
        sys_str_handle, search_handle, param_bag_handle));

    /* destroy system string for sys_str_handle */
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {            
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, sys_str_handle:[0x%x], sys_status:[%u]",
                sys_str_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* close search */
    if(search_handle != TEST_GSA_OPERATION_INVALID_HANDLE)
    {
        /* user ctx for search close */
        g_test_gsa_tc_user_ctx.testcase_id = 
                g_test_gsa_astro5c_search_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandles", "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(
                        search_handle, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSA_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandles", 
                "<<<<< search close FAILED >>>>>, search_handle:[0x%x], gsa_status:[%u]", 
                search_handle,
                gsa_status));
            status = NOT_OK;
        }
        
        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandles", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
    }

    /* destroy param bag */
    if(param_bag_handle != TEST_GSA_OPERATION_INVALID_HANDLE)
    {        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandles", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandles", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:[%u]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_CloseAndDestroyHandles", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return(status);
}


/******************************************************************************
 * Function Name : Test_GSA_DestroySessionsAndHandles
 *
 * Description   : Autocomplete destroy session and handles for sys_str_handle,
 *                 autocomplete_handle and param_bag_handle.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/

static STATUS Test_GSA_DestroySessionsAndHandles(uint16_t indx,
                                    SYSTEMSTRING_Handle sys_str_handle,
                                    GSA_OPERATION_HANDLE autocomplete_handle,
                                    GSA_PARAMETER_BAG param_bag_handle)
{
    STATUS status = OK;
    SYSTEM_STATUS sys_status; 
    GSA_USER_COOKIE user_ctx;
    GSA_API_STATUS gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_DestroySessionsAndHandles", 
        "[indx][TC_id]::[%u][%u]--Entry\nsys_str_handle:[0x%x]\nautocomplete_handle:[0x%x]\nparam_bag_handle:[0x%x]",
        indx, g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id,
        sys_str_handle, autocomplete_handle, param_bag_handle));

    /* destroy system string */
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_DestroySessionsAndHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, sys_str_handle:[0x%x], sys_status:[%u]",
                sys_str_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* destroy the resources associated with search session */
    if(autocomplete_handle != TEST_GSA_OPERATION_INVALID_HANDLE)
    {
        g_test_gsa_tc_user_ctx.testcase_id = 
            g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_astro5c_autocomp_input_params[indx].expctd_destroy_sess_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* destroy the resources associated with search session */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_DestroySessionsAndHandles", 
            "GSA_API_AutocompleteDestroySession called"));
        gsa_status = GSA_API_AutocompleteDestroySession(
                        autocomplete_handle, 
                        (GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK_FN)Test_GSA_AutocompDestroySessionCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_DestroySessionsAndHandles", 
                "<<<<< autocomp destroy session FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;
        }
        
        /* pend till destroy session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_DestroySessionsAndHandles", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
    }

    /* destroy param bag */
    if(param_bag_handle != TEST_GSA_PARAMETER_BAG_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_DestroySessionsAndHandles", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_DestroySessionsAndHandles", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:%u", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_DestroySessionsAndHandles", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id, status));
    
    return(status);
}


/******************************************************************************
 * Function Name : GSA_601_SearchAddAssetsToWishlist  
 *
 * Description   : This test case to add asstes to wish list based on the content list passed.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_astro5c_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_601_SearchAddAssetsToWishlist(uint16_t indx, ULONG testcase_id, uint32_t source)
{
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_CONTENT_IDENTIFIER_LIST content_identifier_list = {0};
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx = 0;
    STATUS                      status = NOT_OK;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_601_SearchAddAssetsToWishlist", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_601", "I/P params [indx][source][TC_id][search str]::[%u][%u][%u][%s]",
        indx, source, testcase_id,
        g_test_gsa_astro5c_search_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;

    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_601", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            break;  
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate((uint8_t *)TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%u]", 
                status));

            break;
        }
        
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_astro5c_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        
        if((NULL == search_cfg) || (NULL == param_bag))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", "<<<<< APIMalloc for search_cfg/param_cfg/content_id_nd_instance_list FAILED >>>>>, [search_cfg][param_bag][content_id_nd_instance_list] - sizeof[%d][%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS), sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_astro5c_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        
        status = Test_GSA_SetParamsForWishlist(indx,
										source,
                                        search_cfg,
                                        param_bag,
                                        reg_handle,
                                        &content_identifier_list);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_601", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));

        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_astro5c_search_input_params[indx].num_of_params);

        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                g_test_gsa_astro5c_search_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_601", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", 
                "<<<<< search start FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_601", "GSA_API_SearchStart, search_handle:[0x%x]", search_handle));
        

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_601", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

		/* Check search start status */
		if(!g_test_gsa_search_start_flag)
		{
		    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", 
                "g_test_gsa_search_start_flag is false: Exiting..."));
            status = NOT_OK;

            break;
		}
        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_601", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_601", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    g_test_gsa_astro5c_search_input_params[indx].testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_601", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

			if(!g_test_gsa_search_retrieve_result_flag)
			{
			   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", 
                "g_test_gsa_search_retrieve_result_flag is false: Exiting..."));
	            status = NOT_OK;

	            break;
			}
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_601", "Test_GSA_CloseAndDestroyHandles called"));        
        status = Test_GSA_CloseAndDestroyHandles(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            reg_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_601", "Test_GSA_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
       if(OK != Test_GSA_CloseAndDestroyHandles(indx,
                                           sys_str_handle,
                                           reg_handle,
                                           search_handle,
                                           param_bag_handle))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_601", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>"));
        } 
    }

    /* free allocated memory */
    if(search_cfg != NULL)
    {
        APIFree(search_cfg);
    }
    if(param_bag != NULL)
    {
        APIFree(param_bag);
    }

	/* result count validation */
    if((testcase_id == GSA_TESTCASE_601) &&(result_count != 2))
	{
		DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_601", "GSA_TESTCASE_601, result_count is nt matching"));

		status = NOT_OK;
	}
	else if((testcase_id == GSA_TESTCASE_602) &&(result_count != 0))
	{
		DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_601", "GSA_TESTCASE_602, result_count is nt matching"));

		status = NOT_OK;
	}
	else if((testcase_id == GSA_TESTCASE_603) &&(result_count != 0))
	{
		DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_601", "GSA_TESTCASE_603, result_count is nt matching"));

		status = NOT_OK;
	}
	else if((testcase_id == GSA_TESTCASE_604) &&(result_count != 10))
	{
		DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_601", "GSA_TESTCASE_604, result_count is nt matching"));

		status = NOT_OK;
	}
	
    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_601", 
        "[indx][TC_id]:[%d][%d], [start-retrieve-close]flags:[%u-%u-%u], status:[%u]",
        indx,
        g_test_gsa_astro5c_search_input_params[indx].testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status));

    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
    	DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_601", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));
    }
    else
    {
		DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_601_SearchAddAssetsToWishlist", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));

        status = NOT_OK;
    }    

	DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
			"GSA_601_SearchAddAssetsToWishlist", 
			"[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
			indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : GSA_605_SearchLogicalOrAudioSubtitleLang  
 *
 * Description   : This test case to provide search operation for logical OR 
 *                 Audio subtitle language
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_605_SearchLogicalOrAudioSubtitleLang(uint16_t indx, ULONG testcase_id, uint32_t source)
{
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    STATUS                      status = NOT_OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_605_SearchLogicalOrAudioSubtitleLang", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_605", "I/P params [indx][source][TC_id][search str]::[%u][%u][%u][%s]",
        indx, source, testcase_id,
        g_test_gsa_astro5c_search_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_astro5c_search_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%u]", 
                status));

            break;
        }
        
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_astro5c_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%u][%u], addr_of[0x%x][0x%x]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER),
                search_cfg,
                param_bag));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_astro5c_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchLogicalOrAudioSubtitLang(indx,
			                                                source,
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_astro5c_search_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                g_test_gsa_astro5c_search_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", 
                "<<<<< search start FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "GSA_API_SearchStart, search_handle:[0x%x]", search_handle));
        

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

		/* Check search Start status */
		if(!g_test_gsa_search_start_flag)
		{
		    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", 
                "g_test_gsa_search_start_flag is false: Exiting..."));
            status = NOT_OK;

            break;
		}
		
        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    g_test_gsa_astro5c_search_input_params[indx].testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_605", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);      

			if(!g_test_gsa_search_retrieve_result_flag)
			{
			   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", 
                "g_test_gsa_search_retrieve_result_flag is false: Exiting..."));
	            status = NOT_OK;

	            break;
			}
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "Test_GSA_CloseAndDestroyHandlesForLogicalOr called"));        
        status = Test_GSA_CloseAndDestroyHandlesForLogicalOr(indx,
                                                sys_str_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesForLogicalOr FAILED >>>>>, status:[%u]", 
                status));
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "Test_GSA_CloseAndDestroyHandlesForLogicalOr called - becoz of incorrect behaviour"));        
        
        if(OK != Test_GSA_CloseAndDestroyHandlesForLogicalOr(indx,
                                                sys_str_handle,
                                                search_handle,
                                                param_bag_handle))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_605", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesForLogicalOr FAILED >>>>>"));
        } 
    }

    /* free allocated memory */
    if(search_cfg != NULL)
    {
        APIFree(search_cfg);
    }
    if(param_bag != NULL)
    {
        APIFree(param_bag);
    }
    
    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_605", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%u-%u-%u], status:[%u]",
        indx,
        g_test_gsa_astro5c_search_input_params[indx].testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status));

    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_605", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_605_SearchLogicalOrAudioSubtitleLang", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_609_SearchForMySubscription  
 *
 * Description   : This test case to provide different group IDs available in a 
 *                 classification for My Subscription
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_609_SearchForMySubscription(uint16_t indx, ULONG testcase_id, uint32_t source)
{
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    STATUS                      status = NOT_OK;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_609_SearchForMySubscription", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_609_SearchForMySubscription", 
        "I/P params [indx][source][TC_id][search str]::[%u][%u][%u][%s]",
        indx, source, testcase_id,
        g_test_gsa_astro5c_search_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_astro5c_search_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%u]", 
                status));

            break;
        }
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_astro5c_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%u][%u], addr_of[0x%x][0x%x]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER),
                search_cfg,
                param_bag));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_astro5c_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForMySubscription(indx,
			                            source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_astro5c_search_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                g_test_gsa_astro5c_search_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", 
                "<<<<< search start FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", "GSA_API_SearchStart, search_handle:[0x%x]", search_handle));
        

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* Check search Start status */
		if(!g_test_gsa_search_start_flag)
		{
		    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_209", 
                "g_test_gsa_search_start_flag is false: Exiting..."));
            status = NOT_OK;

            break;
		}
		
        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    g_test_gsa_astro5c_search_input_params[indx].testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_609_SearchForMySubscription", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

			/* Check search retreive result status */
			if(!g_test_gsa_search_retrieve_result_flag)
			{
			    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	                "GSA_209", 
	                "g_test_gsa_search_retrieve_result_flag is false: Exiting..."));
	            status = NOT_OK;

	            break;
			}
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", "Test_GSA_CloseAndDestroyHandles called"));        
        status = Test_GSA_CloseAndDestroyHandles(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));

            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            reg_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", 
            "Test_GSA_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        

        if(OK != Test_GSA_CloseAndDestroyHandles(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_609_SearchForMySubscription", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>, "));
        } 
    }

    /* free allocated memory */
    if(search_cfg != NULL)
    {
        APIFree(search_cfg);
    }
    if(param_bag != NULL)
    {
        APIFree(param_bag);
    }
    
    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_609_SearchForMySubscription", 
        "[indx][TC_id]:[%d][%d], [start-retrieve-close]flags:[%u-%u-%u], status:[%u]",
        indx,
        g_test_gsa_astro5c_search_input_params[indx].testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status));

    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_609_SearchForMySubscription", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_609_SearchForMySubscription", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : GSA_613_SearchVodWithSequentialSorting
 *
 * Description   : This test case to provide search operation with different 
 *                 search strings in all srcs from
 *                 g_test_gsa_astro5c_search_input_params.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_613_SearchVodWithSequentialSorting(uint16_t indx, ULONG testcase_id, uint32_t source)
{
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    STATUS                      status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_613_SearchVodWithSequentialSorting", "--Entry"));
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_613", "I/P params [indx][source][TC_id][search str]::[%u][%u][%u][%s]",
        indx, source, testcase_id,
        g_test_gsa_astro5c_search_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_astro5c_search_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%u]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%u]", 
                status));

            break;
        }
        
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_astro5c_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%u][%u],", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_astro5c_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForSequentialSorting(indx,
			                            source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_astro5c_search_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                g_test_gsa_astro5c_search_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "<<<<< search start FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "GSA_API_SearchStart, search_handle:[0x%x]", search_handle));
        

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

		/* Check search Start status */
		if(!g_test_gsa_search_start_flag)
		{
		    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "g_test_gsa_search_start_flag is false: Exiting..."));
            status = NOT_OK;

            break;
		}

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    g_test_gsa_astro5c_search_input_params[indx].testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_613", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

			/* Check search retreive result status */
			if(!g_test_gsa_search_retrieve_result_flag)
			{
			    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	                "GSA_613", 
	                "g_test_gsa_search_retrieve_result_flag is false: Exiting..."));
	            status = NOT_OK;

	            break;
			}
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "Test_GSA_CloseAndDestroyHandles called"));        
        status = Test_GSA_CloseAndDestroyHandles(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));

            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            reg_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "Test_GSA_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        if(OK != Test_GSA_CloseAndDestroyHandles(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_613", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>, "));
        }   
    }

    /* free allocated memory */
    if(search_cfg != NULL)
    {
        APIFree(search_cfg);
    }
    if(param_bag != NULL)
    {
        APIFree(param_bag);
    }
    
    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_613", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%u-%u-%u], status:[%u]",
        indx,
        g_test_gsa_astro5c_search_input_params[indx].testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status));

    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_613", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_613_SearchVodWithSequentialSorting", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_615_SearchEntlmntPurchacedEvents 
 *
 * Description   : This test case to provide search for entitled to view purchased events.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_astro5c_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_615_SearchEntlmntPurchacedEvents(uint16_t indx, ULONG testcase_id, uint32_t source)
{
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         client_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    SYSTEM_STATUS               sys_status = NOT_OK;
    STATUS                      status = NOT_OK;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_615_SearchEntlmntPurchacedEvents", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_615", "I/P params [indx][source][TC_id][search str]::[%u][%u][%u][%s]",
        indx, source, testcase_id,
        g_test_gsa_astro5c_search_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            
            break;  
        }
        
        /* create system string for client ID*/
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "Test_GSA_SysStrCreate for client ID called")); 
        status = Test_GSA_SysStrCreate(
                                TEST_GSA_CLIENT_ID,
                                &client_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", 
                "<<<<< Test sys str create FAILED for client_handle>>>>>, status:[%u]", 
                status));

            break;
        }

        /* create system string for region_id */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "Test_GSA_SysStrCreate for region ID called")); 
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%u]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_astro5c_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%u][%u], addr_of[0x%x][0x%x]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER),
                search_cfg,
                param_bag));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_astro5c_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForEntitlement(indx,
			                            source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle,
                                        client_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_astro5c_search_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                g_test_gsa_astro5c_search_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", 
                "<<<<< search start FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "GSA_API_SearchStart, search_handle:[0x%x]", search_handle));
        

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

		/* Check search Start status */
		if(!g_test_gsa_search_start_flag)
		{
		    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", 
                "g_test_gsa_search_start_flag is false: Exiting..."));
            status = NOT_OK;

            break;
		}

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    g_test_gsa_astro5c_search_input_params[indx].testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_astro5c_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_615", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);      

			/* Check search retreive result status */
			if(!g_test_gsa_search_retrieve_result_flag)
			{
			    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	                "GSA_615", 
	                "g_test_gsa_search_retreive_result_flag is false: Exiting..."));
	            status = NOT_OK;

	            break;
			}
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        
        /* destroy system string for client_handle */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "SYSTEMSTRING_Destroy called for client_handle"));
        if(client_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(client_handle);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "SYSTEMSTRING_Destroy", 
                    "<<<<< SYSTEMSTRING_Destroy failed for client_handle >>>>>, client_handle:[0x%x], sys_status:[%u]",
                    client_handle, sys_status));
                status = NOT_OK;
            }
        }
        else
        {
            client_handle = SYSTEMSTRING_NULL_HANDLE;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "Test_GSA_CloseAndDestroyHandles called"));        
        status = Test_GSA_CloseAndDestroyHandles(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>,status:[%u]", 
                status));

            break;
        }           
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            reg_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {

        /* destroy system string for client_handle */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "SYSTEMSTRING_Destroy called for client_handle"));
        if(client_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(client_handle);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "SYSTEMSTRING_Destroy", 
                    "<<<<< SYSTEMSTRING_Destroy failed for client_handle >>>>>, client_handle:[0x%x], sys_status:[%u]",
                    client_handle, sys_status));
            }
        }
        
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "Test_GSA_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
         
        if(OK != Test_GSA_CloseAndDestroyHandles(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle)) 
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_615", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>, "));
        } 
    }

    /* free allocated memory */
    if(search_cfg != NULL)
    {
        APIFree(search_cfg);
    }
    if(param_bag != NULL)
    {
        APIFree(param_bag);
    }
    
    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_615", 
        "[indx][TC_id]:[%d][%d], [start-retrieve-close]flags:[%u-%u-%u], status:[%u]",
        indx,
        g_test_gsa_astro5c_search_input_params[indx].testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status));

    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_615", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_615_SearchEntlmntPurchacedEvents", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_astro5c_search_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : GSA_619_AutoCompContentIncrementalSuggestion  
 *
 * Description   : This test case to provide auto-complete operation with different
 *                 search strings in DVR source for event title from
 *                 g_test_gsa_astro5c_autocomp_input_params
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for autocomplete configuration,
 *                   3) create autocomp search session using the parameters set in the parameter bag
 *                      by calling GSA_API_AutocompleteCreateSession(), 
 *                      handle to created session will be created.
 *                   4) initiate Auto complete search on the sources set by calling
 *                      GSA_API_AutocompleteStart()
 *                   5) destroy created session frm step 3 by calling GSA_API_AutocompleteDestroySession()
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_astro5c_autocomp_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_619_AutoCompContentIncrementalSuggestion(uint16_t indx, ULONG testcase_id, uint32_t source)
{
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    SYSTEMSTRING_Handle                 sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    GSA_USER_COOKIE                     user_ctx;
    STATUS                              status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_619_AutoCompContentIncrementalSuggestion", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_619", "I/P params [Indx][source][TC_id][search str]::[%u][%u][%u][%s]",
        indx, source, testcase_id,
        g_test_gsa_astro5c_autocomp_input_params[indx].search_str));

    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_619", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_619", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_astro5c_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_619", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_astro5c_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutoCompParamsForIncremContSugestion(indx,
			                                source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_619", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_619", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_astro5c_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_619", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_astro5c_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_619", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_619", 
                "<<<<< create session FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_619", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_astro5c_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_619", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_astro5c_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_619", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_619", 
                "<<<<< autocomp start FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till autocomp start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_619", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_619", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_619", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, status:[%u]", 
                status));

            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
        }

        status = OK;        

    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        /* destroy all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_619", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        

        if(OK != Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_619", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>"));
        }
    }

    /* free allocated memory */
    if(autocomp_cfg != NULL)
    {
        APIFree(autocomp_cfg);
    }
    if(param_bag != NULL)
    {
        APIFree(param_bag);
    }
    
    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_619", "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id,
        g_test_gsa_autocomp_create_sess_flag,
        g_test_gsa_autocomp_start_flag,
        g_test_gsa_autocomp_destroy_sess_flag,
        status));
    
    if( (g_test_gsa_autocomp_create_sess_flag == true) &&
        (g_test_gsa_autocomp_start_flag == true) &&
        (g_test_gsa_autocomp_destroy_sess_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_619", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_619", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_619_AutoCompContentIncrementalSuggestion", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_astro5c_autocomp_input_params[indx].testcase_id, status));

    return (status);
}


