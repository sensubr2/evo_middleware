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
*  File Name           : gsa_autocomp_testcase.c
*  Author              : Basawaraj Beli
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
#include "unistd.h"
#include "ucos.h"

/* Intramodule includes */
#include "gsa_testcase.h"

/* MACRO DECLERATIONS */
/* none */


/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
/* none */

/* GLOBAL VARIABLE DECLERATIONS */
bool g_test_gsa_autocomp_create_sess_flag = false;      /* used for TC validation flag for autocomp create */
bool g_test_gsa_autocomp_start_flag = false;            /* used for TC validation flag for autocomp start */
bool g_test_gsa_autocomp_destroy_sess_flag = false;     /* used for TC validation flag for autocomp destroy */
bool g_test_gsa_autocomp_stop_flag = false;             /* used for TC validation flag for autocomp stop */
extern TEST_GSA_USER_CTX_DATA g_test_gsa_tc_user_ctx;


TEST_GSA_AUTOCOMP_INPUT_PARAMS g_test_gsa_autocomp_input_params[] = 
    {
/* index */ /*-- test case id --|-- num params --|-- search str --|-- create sess callbck st --|-- autocomp start callbck --|-- destroy sess callbck -- | -- autocomp stop callback --*/

            /* autocomp operation with different string field as event title for DVR source */
/* 0 */     {GSA_TESTCASE_301, 1, (uint8_t *)"cifta",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 1 */     {GSA_TESTCASE_302, 1, (uint8_t *)"CIFTA",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 2 */     {GSA_TESTCASE_303, 1, (uint8_t *)" Cifta",        GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 3 */     {GSA_TESTCASE_304, 1, (uint8_t *)"Cifta ",        GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 4 */     {GSA_TESTCASE_305, 1, (uint8_t *)" Cifta ",       GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 5 */     {GSA_TESTCASE_306, 1, (uint8_t *)"C",           GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 6 */     {GSA_TESTCASE_307, 1, (uint8_t *)"_Cifta",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 7 */     {GSA_TESTCASE_308, 1, (uint8_t *)"1",           GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 8 */     {GSA_TESTCASE_309, 1, (uint8_t *)"2a2b",        GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 9 */     {GSA_TESTCASE_310, 1, (uint8_t *)"_ Cifta",        GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 10 */    {GSA_TESTCASE_311, 1, (uint8_t *)"!@#$%^&*",    GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 11 */    {GSA_TESTCASE_312, 1, (uint8_t *)"The",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 12 */    {GSA_TESTCASE_313, 1, (uint8_t *)"The Cifta",    GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 13 */    {GSA_TESTCASE_314, 1, (uint8_t *)"Lord Of The Rings God Must Be Crazy Priates Of Carebian Harry Potter", GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 14 */    {GSA_TESTCASE_315, 1, (uint8_t *)"    ",        GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
/* 15 */    {GSA_TESTCASE_316, 1, (uint8_t *)"",            GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* autocomp operation for string_field=(event_title | synopsis) and time_out_limit=0 for VOD source */
/* 16 */    {GSA_TESTCASE_317, 1, (uint8_t *)"cifta",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* autocomp operation with string_field=ALL and time_out_limit=0 for VOD source */
/* 17 */    {GSA_TESTCASE_318, 1, (uint8_t *)"cifta",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* autocomp operation with less time_out_limit=1 value and only one source(VOD) */
/* 18 */    {GSA_TESTCASE_319, 1, (uint8_t *)"cifta",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_TIME_OUT, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* autocomp operation without setting param bag */
/* 19 */    {GSA_TESTCASE_320, 1, (uint8_t *)"cifta",         GSA_AUTOCOMPLETE_CREATE_FAILED, TEST_GSA_DUMMY_VALUE, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* autocomplete start operation with NULL as callback function for event title in VOD src */
/* 20 */    {GSA_TESTCASE_321, 1, (uint8_t *)"cifta",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, TEST_GSA_DUMMY_VALUE, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* autocomplete operation to destroy session before autocomplete start notifying the notifications for event title in VOD src */
/* 21 */    {GSA_TESTCASE_322, 1, (uint8_t *)"cifta",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* autocomplete operation were auto comp start called twice for event title in VOD src */
/* 22 */    {GSA_TESTCASE_323, 1, (uint8_t *)"cifta",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* Auto complete stop called after start complete notification*/
/* 23 */    {GSA_TESTCASE_324, 1, (uint8_t *)"cifta",       GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* Auto complete stop called when search in  progress */
/* 24 */    {GSA_TESTCASE_325, 1, (uint8_t *)"cifta",       GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* Auto complete start with invalid for system string handle */
/* 25 */    {GSA_TESTCASE_326, 1, (uint8_t *)"dummy",       GSA_AUTOCOMPLETE_CREATE_SUCCCESS, TEST_GSA_DUMMY_VALUE, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* Auto complete start for two valid string("cifta" and "b") one after the other */
/* 26 */    {GSA_TESTCASE_327, 1, (uint8_t *)"cifta",       GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},
    
            /* Autocomplete start for first invalid string and second valid string */
/* 27 */    {GSA_TESTCASE_328, 1, (uint8_t *)"***",         GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* GSA_API_AutocompleteCreateSession() with operation handle passed as NULL*/
/* 28 */    {GSA_TESTCASE_329, 1, (uint8_t *)"dummy",       TEST_GSA_DUMMY_VALUE, TEST_GSA_DUMMY_VALUE, TEST_GSA_DUMMY_VALUE},

            /* GSA_API_AutocompleteCreateSession() with callback func passed as NULL*/
/* 29 */    {GSA_TESTCASE_330, 1, (uint8_t *)"dummy",       TEST_GSA_DUMMY_VALUE, TEST_GSA_DUMMY_VALUE, TEST_GSA_DUMMY_VALUE},

            /* GSA_API_AutocompleteStart() with callback function as NULL */
/* 30 */    {GSA_TESTCASE_331, 1, (uint8_t *)"cifta",       GSA_AUTOCOMPLETE_CREATE_SUCCCESS, TEST_GSA_DUMMY_VALUE, GSA_AUTOCOMPLETE_DESTROY_SUCCESS},

            /* GSA_API_AutocompleteDestroySession() with callback function as NULL */
/* 31 */    {GSA_TESTCASE_332, 1, (uint8_t *)"cifta",       GSA_AUTOCOMPLETE_CREATE_SUCCCESS, GSA_AUTOCOMPLETE_START_SUCCCESS, TEST_GSA_DUMMY_VALUE}

    };


/* STATIC FUNCTION DECLERATIONS */

static STATUS Test_GSA_SetAutocompParams(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *auto_comp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);
static STATUS Test_GSA_SetAutoCompParamsForLessTimeOutValue(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);
static STATUS Test_GSA_SetAutoCompParamsForEventTitles(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);    
static STATUS Test_GSA_SetAutoCompParamsForBothEvtTitleAndSynop(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);
static STATUS Test_GSA_SetAutoCompParamsForAllFields(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);
static STATUS Test_GSA_DestroySessionsAndHandles(uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_OPERATION_HANDLE autocomplete_handle,
                                GSA_PARAMETER_BAG param_bag_handle);
                            
/******************************************************************************
 * Function Name : Test_GSA_SetAutocompParams
 *
 * Description   : configure the search and autocomplete paramters to perfrom 
 *                 search and autocomplete operation with indx.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetAutocompParams(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *auto_comp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)                             
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutocompParams", 
        "[indx][TC_id]::[%u][%u] --Entry",
        indx, testcase_id));

    switch(testcase_id)
    {
        /* for diff event title */
        case GSA_TESTCASE_301:
        case GSA_TESTCASE_302:
        case GSA_TESTCASE_303:
        case GSA_TESTCASE_304:
        case GSA_TESTCASE_305:
        case GSA_TESTCASE_306:
        case GSA_TESTCASE_307:
        case GSA_TESTCASE_308:
        case GSA_TESTCASE_309:
        case GSA_TESTCASE_310:
        case GSA_TESTCASE_311:
        case GSA_TESTCASE_312:
        case GSA_TESTCASE_313:
        case GSA_TESTCASE_314:
        case GSA_TESTCASE_315:
        case GSA_TESTCASE_316:
        {
            status = Test_GSA_SetAutoCompParamsForEventTitles(
                                                indx,
                                                testcase_id,
                                                source,
                                                auto_comp_cfg,
                                                param_bag);
        }
        break;

        /* for diff event synopsis */
        case GSA_TESTCASE_317:
        {
            status = Test_GSA_SetAutoCompParamsForBothEvtTitleAndSynop(
                                                indx,
                                                testcase_id,
                                                source,
                                                auto_comp_cfg,
                                                param_bag);
        }
        break;

        case GSA_TESTCASE_318:
        {
            status = Test_GSA_SetAutoCompParamsForAllFields(
                                                indx,
                                                testcase_id,
                                                source,
                                                auto_comp_cfg,
                                                param_bag);
        }
        break;

        case GSA_TESTCASE_319:
        {
            status = Test_GSA_SetAutoCompParamsForLessTimeOutValue(
                                                indx,
                                                testcase_id,
                                                source,
                                                auto_comp_cfg,
                                                param_bag);
        }
        break;
        
        /* without setting params */
        case GSA_TESTCASE_320:
        case GSA_TESTCASE_321:
        case GSA_TESTCASE_322:
        case GSA_TESTCASE_323:
        case GSA_TESTCASE_324:
        case GSA_TESTCASE_325:
        case GSA_TESTCASE_326:
        case GSA_TESTCASE_327:
        case GSA_TESTCASE_328:
        case GSA_TESTCASE_329:
        case GSA_TESTCASE_330:
        case GSA_TESTCASE_331:
        case GSA_TESTCASE_332:  
        {
            status = Test_GSA_SetAutoCompParamsForEventTitles(
                                                indx,
                                                testcase_id,
                                                source,
                                                auto_comp_cfg,
                                                param_bag);
        }
        break;
    
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetAutocompParams", 
                "<<<<< default case >>>>>"));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutocompParams", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetAutoCompParamsForLessTimeOutValue
 *
 * Description   : configure the autocomp paramters to perfrom 
 *                 search operation for less time out value.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *                 [in]GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetAutoCompParamsForLessTimeOutValue(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutoCompParamsForLessTimeOutValue", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((autocomp_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        autocomp_cfg->sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        autocomp_cfg->sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomp_cfg->sort_criteria.num_sort_criterion      = 1;
        autocomp_cfg->next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
        autocomp_cfg->available_keywords_display            = GSA_DISPLAY_AVAILABLE_KEYWORDS_ENBALE;
        autocomp_cfg->time_out_limit                        = TEST_GSA_LESS_TIME_OUT; /* less time out value */
        autocomp_cfg->max_results                           = TEST_GSA_MAX_RESULTS_25;
        autocomp_cfg->search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        autocomp_cfg->char_encoding                         = GSA_ENCODING_UTF8;
        autocomp_cfg->string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_cfg->search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;
        autocomp_cfg->string_fields                         = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        /* autocomp_cfg->autocomplete_type */
        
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
            "Test_GSA_SetAutoCompParamsForLessTimeOutValue", 
            "<<<<< invalid params for autocomp_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutoCompParamsForLessTimeOutValue", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetAutoCompParamsForEventTitles
 *
 * Description   : configure the autocomp paramters to perfrom 
 *                 search operation for event title.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *                 [in]GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetAutoCompParamsForEventTitles(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutoCompParamsForEventTitles", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((autocomp_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        autocomp_cfg->sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        autocomp_cfg->sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomp_cfg->sort_criteria.num_sort_criterion      = 1;
        autocomp_cfg->next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
        autocomp_cfg->available_keywords_display            = GSA_DISPLAY_AVAILABLE_KEYWORDS_ENBALE;
        autocomp_cfg->time_out_limit                        = TEST_GSA_TIME_OUT_LIMIT;
        autocomp_cfg->max_results                           = TEST_GSA_MAX_RESULTS_25;
        autocomp_cfg->search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        autocomp_cfg->char_encoding                         = GSA_ENCODING_UTF8;
        autocomp_cfg->string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_cfg->search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;
        autocomp_cfg->string_fields                         = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        /* autocomp_cfg->autocomplete_type */
        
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
            "Test_GSA_SetAutoCompParamsForEventTitles", 
            "<<<<< invalid params for autocomp_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutoCompParamsForEventTitles", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetAutoCompParamsForBothEvtTitleAndSynop
 *
 * Description   : configure the autocomp paramters to perfrom 
 *                 search operation for event title and synopsis.
 *
 * Param         : [in]uint16_t indx,
  *                [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *                 [in]GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetAutoCompParamsForBothEvtTitleAndSynop(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutoCompParamsForBothEvtTitleAndSynop", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((autocomp_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        autocomp_cfg->sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        autocomp_cfg->sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomp_cfg->sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        autocomp_cfg->sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomp_cfg->sort_criteria.criteria[2].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
        autocomp_cfg->sort_criteria.criteria[2].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomp_cfg->sort_criteria.num_sort_criterion      = 3;
        autocomp_cfg->next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
        autocomp_cfg->available_keywords_display            = GSA_DISPLAY_AVAILABLE_KEYWORDS_ENBALE;
        autocomp_cfg->time_out_limit                        = TEST_GSA_TIME_OUT_LIMIT;
        autocomp_cfg->max_results                           = TEST_GSA_MAX_RESULTS_25;
        autocomp_cfg->search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        autocomp_cfg->char_encoding                         = GSA_ENCODING_UTF8;
        autocomp_cfg->string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_cfg->search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;
        autocomp_cfg->string_fields                         = (GSA_SEARCH_STRING_FIELD_RESULT_NAME | 
                                                                GSA_SEARCH_STRING_FIELD_SYNOPSIS);
        /* autocomp_cfg->autocomplete_type */
        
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
            "Test_GSA_SetAutoCompParamsForBothEvtTitleAndSynop", 
            "<<<<< invalid params for autocomp_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutoCompParamsForBothEvtTitleAndSynop", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetAutoCompParamsForAllFields
 *
 * Description   : configure the autocomp paramters to perfrom 
 *                 search operation for all string fields.
 *
 * Param         : [in]uint16_t indx,
  *                [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *                 [in]GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetAutoCompParamsForAllFields(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,
                                GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomp_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutoCompParamsForAllFields", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((autocomp_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        autocomp_cfg->sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        autocomp_cfg->sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomp_cfg->sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
        autocomp_cfg->sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomp_cfg->sort_criteria.criteria[2].field_type  = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        autocomp_cfg->sort_criteria.criteria[2].order_type  = GSA_SORT_ORDER_DESCENDING;        
        autocomp_cfg->sort_criteria.num_sort_criterion      = 3;
        autocomp_cfg->next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
        autocomp_cfg->available_keywords_display            = GSA_DISPLAY_AVAILABLE_KEYWORDS_ENBALE;
        autocomp_cfg->time_out_limit                        = TEST_GSA_TIME_OUT_LIMIT;
        autocomp_cfg->max_results                           = TEST_GSA_MAX_RESULTS_25;
        autocomp_cfg->search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        autocomp_cfg->char_encoding                         = GSA_ENCODING_UTF8;
        autocomp_cfg->string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_cfg->search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;
        autocomp_cfg->string_fields                         = GSA_SEARCH_STRING_FIELD_ALL;
        /* autocomp_cfg->autocomplete_type */
        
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
            "Test_GSA_SetAutoCompParamsForAllFields", 
            "<<<<< invalid params for autocomp_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetAutoCompParamsForAllFields", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_DestroySessionsAndHandles
 *
 * Description   : Destrou session and handle for autocomplete testcases
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle
 *                 [in]GSA_OPERATION_HANDLE autocomplete_handle,
 *                 [in]GSA_PARAMETER_BAG param_bag_handle,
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
        indx, g_test_gsa_autocomp_input_params[indx].testcase_id,
        sys_str_handle, autocomplete_handle, param_bag_handle));

    /* destroy system string */
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_DestroySessionsAndHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, sys_str_handle:[0x%x], sys_status:[0x%x]",
                sys_str_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* destroy the resources associated with search session */
    if(autocomplete_handle != TEST_GSA_OPERATION_INVALID_HANDLE)
    {
        g_test_gsa_tc_user_ctx.testcase_id = 
            g_test_gsa_autocomp_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_destroy_sess_callbk_st;
        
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
                "<<<<< autocomp destroy session FAILED >>>>>, gsa_status:[0x%x]", 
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
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:[0x%x]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_DestroySessionsAndHandles", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_autocomp_input_params[indx].testcase_id, status));
    
    return(status);
}



/******************************************************************************
 * Function Name : GSA_301_AutoCompOperWithDiffStr  
 *
 * Description   : This test case to provide auto-complete operation with different
 *                 search strings in DVR source for event title from
 *                 g_test_gsa_autocomp_input_params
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_301_AutoCompOperWithDiffStr(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    STATUS                              destroy_status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    SYSTEMSTRING_Handle                 sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    GSA_USER_COOKIE                     user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_301_AutoCompOperWithDiffStr", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_301", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_301", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_301", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_301", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_301", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_301", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_301", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_301", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_301", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_301", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }
        
/* BB: hare we are not doing flag check as done for search test cases */
        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_301", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_301", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_301", 
                "<<<<< autocomp start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;
        }

        /* pend till autocomp start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_301", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_301", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_301", 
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
            "GSA_301", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_301", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_301", "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        testcase_id,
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
            "GSA_301", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_301", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_301_AutoCompOperWithDiffStr", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}




/******************************************************************************
 * Function Name : GSA_319_AutoCompWthLessTimeOutLimit  
 *
 * Description   : This test case to provide auto-complete operation with less
 *                 time_out_limit value on only one source(DVR).    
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
  *                [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_319_AutoCompWthLessTimeOutLimit(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    STATUS                              destroy_status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    SYSTEMSTRING_Handle                 sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    GSA_USER_COOKIE                     user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_319_AutoCompWthLessTimeOutLimit", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_319", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_319", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_319", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_319", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_319", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_319", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_319", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_319", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_319", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_319", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_319", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_319", 
                "<<<<< autocomp start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till autocomp start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_319", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_319", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_319", 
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
            "GSA_319", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_319", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_319", 
        "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        testcase_id,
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
            "GSA_319", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_319", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_319_AutoCompWthLessTimeOutLimit", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_320_AutoCompWthOutParamBagSet  
 *
 * Description   : This test case to provide auto-complete operation  
 *                 without setting the search params. 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) create autocomp search session using the parameters set in the parameter bag
 *                      by calling GSA_API_AutocompleteCreateSession(), 
 *                      handle to created session will be created.
 *                   3) initiate Auto complete search on the sources set by calling
 *                      GSA_API_AutocompleteStart()
 *                   4) destroy created session frm step 2 by calling GSA_API_AutocompleteDestroySession()
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_320_AutoCompWthOutParamBagSet(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    STATUS                              destroy_status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    SYSTEMSTRING_Handle                 sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    GSA_USER_COOKIE                     user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_320_AutoCompWthOutParamBagSet", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_320", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_320", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_320", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_320", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_320", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_320", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_320", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_320", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_320", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_ILLEGAL_OPERATION)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_320", 
                "autocomp start returned ILLEGAL_OPERATION as expected, gsa_status:[0x%x]", 
                gsa_status));

            g_test_gsa_autocomp_start_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_320", 
                "<<<<< autocomp start returned other than ILLEGAL_OPERATION >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;
            
            break;
        }
        
        /* no need to wait for callbck status here as api returns illegal oper */

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_320", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_320", 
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
            "GSA_320", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_320", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_320", "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        testcase_id,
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
            "GSA_320", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_320", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_320_AutoCompWthOutParamBagSet", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_321_AutoCompStartWithCallbckFuncAsNull  
 *
 * Description   : This test case to provide auto-complete operation  
 *                 with NULL as callback function.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source, 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_321_AutoCompStartWithCallbckFuncAsNull(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    STATUS                              destroy_status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    SYSTEMSTRING_Handle                 sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    GSA_USER_COOKIE                     user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_321_AutoCompStartWithCallbckFuncAsNull", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_321", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_321", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_321", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_321", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_321", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_321", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_321", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_321", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_321", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_321", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_321", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        NULL,
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            g_test_gsa_autocomp_start_flag = true;
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_321", 
                "autocomp start returned INVALID_PARAM as expected, gsa_status:[0x%x]", 
                gsa_status));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_321", 
                "<<<<< autocomp start returned other than INVALID_PARAM, FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* no need to pend for auto comp start callback becoz api return
         * GSA_STATUS_INVALID_PARAM and callbck won't be called
         */
#if 0 
        /* pend till autocomp start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_321", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC); /* BB: check this sem pend should be commented once GSA baseline done */
#endif

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_321", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_321", 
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
            "GSA_321", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_321", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_321", 
        "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        testcase_id,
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
            "GSA_321", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_321", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_321_AutoCompStartWithCallbckFuncAsNull", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_322_AutoCompDestroyBeforeStartCallbckNotify  
 *
 * Description   : This test case to provide auto-complete operation to
 *                 destroy session before autocomplete start notifying the
 *                 notifications.  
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_322_AutoCompDestroyBeforeStartCallbckNotify(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    STATUS                              destroy_status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    SYSTEMSTRING_Handle                 sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    GSA_USER_COOKIE                     user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_322_AutoCompDestroyBeforeStartCallbckNotify", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_322", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_322", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_322", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_322", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_322", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_322", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_322", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_322", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_322", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_322", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_322", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_322", 
                "<<<<< autocomp start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* for this test case no need to wait for callback notifications, 
         * becasue destroy session should be called before notification
         */
        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_destroy_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* destroy the resources associated with search session */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_322", "GSA_API_AutocompleteDestroySession called for first time"));
        gsa_status = GSA_API_AutocompleteDestroySession(
                        autocomp_handle, 
                        (GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK_FN)Test_GSA_AutocompDestroySessionCallbck, 
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_ILLEGAL_OPERATION)
        {
            g_test_gsa_autocomp_destroy_sess_flag = true;
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_322", 
                "received expected st GSA_API_STATUS_ILLEGAL_OPERATION, gsa_status:[0x%x]", 
                gsa_status));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_322", 
                "<<<<< autocomp destroy session returned other than ILLEGAL_OPERATION, FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;      
        }

        /* pend till auto complete start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_322", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_322", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_322", 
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
            "GSA_322", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_322", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_322", 
        "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        testcase_id,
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
            "GSA_322", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_322", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_322_AutoCompDestroyBeforeStartCallbckNotify", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_323_AutoCompStartCalledTwice  
 *
 * Description   : This test case to provide auto-complete operation 
 *                 were auto comp start called twice 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for autocomplete configuration,
 *                   3) create autocomp search session using the parameters set in the parameter bag
 *                      by calling GSA_API_AutocompleteCreateSession(), 
 *                      handle to created session will be created.
 *                   4) initiate first Auto complete search on the sources set by calling
 *                      GSA_API_AutocompleteStart()
 *                   5) initiate second Auto complete search on the sources set by calling
 *                      GSA_API_AutocompleteStart() immedietly without waiting for first 
 *                      autocomp stat callback.
 *                   6) destroy created session frm step 3 by calling GSA_API_AutocompleteDestroySession()
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_323_AutoCompStartCalledTwice(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    STATUS                              destroy_status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    SYSTEMSTRING_Handle                 sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    GSA_USER_COOKIE                     user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_323_AutoCompStartCalledTwice", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_323", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_323", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_323", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_323", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_323", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_323", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_323", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                                        param_bag_handle,
                                        &autocomp_handle,
                                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_323", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_323", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_323", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_323", "GSA_API_AutocompleteStart called for 1st time"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_323", 
                "<<<<< autocomp start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_323", "GSA_API_AutocompleteStart called for 2nd time"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_ILLEGAL_OPERATION)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_323", 
                "on 2nd time autocomp start call, returned expected st ILLEGAL_OPERATION, gsa_status:[0x%x]", 
                gsa_status));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_323", 
                "<<<<< autocomp start FAILED on 2nd call, returned other than ILLEGAL_OPERATION >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till autocomp start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_323", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_323", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_323", 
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
            "GSA_323", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_323", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_323", "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        testcase_id,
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
            "GSA_323", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_323", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_323_AutoCompStartCalledTwice", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_324_AutoCompStopAfterStartStatusComplete  
 *
 * Description   : This test case to provide auto-complete operation with different
 *                 search strings in DVR source for event title from
 *                 g_test_gsa_autocomp_input_params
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 ******************************************************************************/
STATUS GSA_324_AutoCompStopAfterStartStatusComplete(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                          status = NOT_OK;
    STATUS                          destroy_status = NOT_OK;
    GSA_API_STATUS                  gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG               param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER     * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS * autocomp_cfg = NULL;
    //SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE            autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                 autocomp_str_data;
    //SYSTEM_STATUS                   sys_status; 
    GSA_USER_COOKIE                 user_ctx;
    //TEST_GSA_USER_CTX_DATA          testcase_user_ctx = {0};


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_324_AutoCompStopAfterStartStatusComplete", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_324", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_324", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", 
                "<<<<< APIMalloc for auto_comp_cfg & param_cfg FAILED >>>>>, [autocomp_cfg][param_bag] - sizeof[%u][%u], addr_of[0x%x][0x%x]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER),
                autocomp_cfg,
                param_bag));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_324", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_324", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_324", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_324", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", 
                "<<<<< autocomp start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till autocomp start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_324", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_start_flag == false)
        {
            status = NOT_OK;
            break;
        }
#if 0 /* BB: no need to fill user_ctx */
         g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = GSA_AUTOCOMPLETE_STOP_SUCCESS;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
#endif
        /* stop search after search success notification */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_324", "GSA_API_AutocompleteStop called"));
        gsa_status = GSA_API_AutocompleteStop(
                        autocomp_handle, 
                        (GSA_AUTOCOMPLETE_STOP_CALLBACK_FN)Test_GSA_AutoCompStopCallbck, 
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_ILLEGAL_OPERATION)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", 
                "<<<<< Auto Complete stop API returned expected status ILLEGAL_OPERATION >>>>>, stop_handle:[0x%x], gsa_status:[0x%x]", 
                autocomp_handle,
                gsa_status));

            g_test_gsa_autocomp_stop_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", 
                "<<<<< Auto Complete stop FAILED returned other than ILLEGAL_OPERATION >>>>>, stop_handle:[0x%x], gsa_status:[0x%x]", 
                autocomp_handle,
                gsa_status));

            /* pend till create session callback is called OR till set timeout value */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
        
            status = NOT_OK;
        
            break;
        }

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_324", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", 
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
            "GSA_324", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_324", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_324", "[Indx][TC_id]:[%u][%u], [create-start-destroy-stop]flags:[%u-%u-%u -%u], status:[%u]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_create_sess_flag,
        g_test_gsa_autocomp_start_flag,
        g_test_gsa_autocomp_destroy_sess_flag,
        g_test_gsa_autocomp_stop_flag,
        status));
    
    if( (g_test_gsa_autocomp_create_sess_flag == true) &&
        (g_test_gsa_autocomp_start_flag == true) &&
        (g_test_gsa_autocomp_destroy_sess_flag == true) &&
        (g_test_gsa_autocomp_stop_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_324", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_324", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_324_AutoCompStopAfterStartStatusComplete", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_325_AutoCompStopWhnSearchInProgress  
 *
 * Description   : This test case to provide auto-complete operation with different
 *                 search strings in DVR source for event title from
 *                 g_test_gsa_autocomp_input_params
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 ******************************************************************************/
STATUS GSA_325_AutoCompStopWhnSearchInProgress(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                          status = NOT_OK;
    STATUS                          destroy_status = NOT_OK;
    GSA_API_STATUS                  gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG               param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER     * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS * autocomp_cfg = NULL;
    //SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE            autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                 autocomp_str_data;
    //SYSTEM_STATUS                   sys_status; 
    GSA_USER_COOKIE                 user_ctx;
    //TEST_GSA_USER_CTX_DATA          testcase_user_ctx = {0};


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_325_AutoCompStopWhnSearchInProgress", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_325", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;
    g_test_gsa_autocomp_stop_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_325", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_325", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_325", 
                "<<<<< APIMalloc for auto_comp_cfg & param_cfg FAILED >>>>>, [autocomp_cfg][param_bag] - sizeof[%u][%u], addr_of[0x%x][0x%x]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER),
                autocomp_cfg,
                param_bag));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_325", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_325", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_325", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_325", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_325", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_325", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_325", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_325", 
                "<<<<< autocomp start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* stop search */
        g_test_gsa_tc_user_ctx.testcase_id = 
                            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = GSA_AUTOCOMPLETE_STOP_SUCCESS;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_325", "GSA_API_AutocompleteStop called"));
        gsa_status = GSA_API_AutocompleteStop(
                        autocomp_handle, 
                        (GSA_AUTOCOMPLETE_STOP_CALLBACK_FN)Test_GSA_AutoCompStopCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_325", 
                "<<<<< Auto Complete stop API FAILED >>>>>, autocomp_handle:[0x%x], gsa_status:[0x%x]", 
                autocomp_handle,
                gsa_status));
        }
            

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_325", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_325", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_325", 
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
            "GSA_325", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_325", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_325", "[Indx][TC_id]:[%u][%u], [create-start-destroy-stop]flags:[%u-%u-%u -%u], status:[%u]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_create_sess_flag,
        g_test_gsa_autocomp_start_flag,
        g_test_gsa_autocomp_destroy_sess_flag,
        g_test_gsa_autocomp_stop_flag,
        status));
    
    if( (g_test_gsa_autocomp_create_sess_flag == true) &&
        //(g_test_gsa_autocomp_start_flag == true) && /* Not reqd as stop was called */
        (g_test_gsa_autocomp_destroy_sess_flag == true) &&
        (g_test_gsa_autocomp_stop_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_325", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_325", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_325_AutoCompStopWhnSearchInProgress", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_326_AutoCompStartWthInvalidSysStr 
 *
 * Description   : This test case to provide auto-complete operation with invalid
 *                  sytem string
 *                 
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 ******************************************************************************/ 
STATUS GSA_326_AutoCompStartWthInvalidSysStr(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    STATUS                              destroy_status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    //SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    //SYSTEM_STATUS                       sys_status; 
    GSA_USER_COOKIE                     user_ctx;
    //TEST_GSA_USER_CTX_DATA              testcase_user_ctx = {0};


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_326_AutoCompStartWthInvalidSysStr", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_326", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_326", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_326", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_326", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, [autocomp_cfg][param_bag] - sizeof[%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_326", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_326", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_326", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_326", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_326", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_326", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_326", 
                "<<<<< Auto complete start returned INVALID_PARAM as expected >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            g_test_gsa_autocomp_start_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_326", 
                "<<<<< Auto complete start FAILED as API returned wrong status >>>>>, gsa_status:[0x%x]",
                gsa_status));

            status = NOT_OK;

            break;  
        }

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_326", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_326", 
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
            "GSA_326", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_326", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_326", "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        testcase_id,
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
            "GSA_326", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_326", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_326_AutoCompStartWthInvalidSysStr", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_327_AutoCompStartForTwoDiffStrings
 *
 * Description   : This test case to provide auto-complete operation with different
 *                 search strings in DVR source for event title from
 *                 g_test_gsa_autocomp_input_params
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 ******************************************************************************/
STATUS GSA_327_AutoCompStartForTwoDiffStrings(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    STATUS                              destroy_status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    //SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 sys_str_handle1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle                 sys_str_handle2 = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    SYSTEM_STATUS                       sys_status; 
    GSA_USER_COOKIE                     user_ctx;
    //TEST_GSA_USER_CTX_DATA              testcase_user_ctx = {0};


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_327_AutoCompStartForTwoDiffStrings", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_327", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string for first search string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle1);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< Test sys str create FAILED for first search string >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle1;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "GSA_API_AutocompleteStart called for first search string"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< autocomp start FAILED for first search string >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till autocomp start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string for second search string */
        status = Test_GSA_SysStrCreate("b", &sys_str_handle2);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< Test sys str create FAILED for second search string >>>>>, status:[%u]", 
                status));

            break;
        }

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle2;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_327", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< autocomp start FAILED for second search string >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till autocomp start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_start_flag == false)
        {
            status = NOT_OK;
            break;
        }
        

        /* destroy system string for first search string */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "SYSTEMSTRING_Destroy called"));
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle1);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< SYSTEMSTRING_Destroy failed for first search string >>>>>, sys_str_handle1:[0x%x], sys_status:[0x%x]",
                sys_str_handle1,
                sys_status));
            status = NOT_OK;

            break;          
        }
        /* making sys str handle to NULL after destroy */
        sys_str_handle1 = SYSTEMSTRING_NULL_HANDLE; 

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle2,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, status:[%u]", 
                status));

            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle2 = SYSTEMSTRING_NULL_HANDLE;
            autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
        }

        status = OK;        

    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        if(sys_str_handle1 != SYSTEMSTRING_NULL_HANDLE)
        {
            sys_status = SYSTEMSTRING_Destroy(sys_str_handle1);
        }       
                
        /* destroy all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle2,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_327", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_327", "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        testcase_id,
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
            "GSA_327", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_327", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_327_AutoCompStartForTwoDiffStrings", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);

}


/******************************************************************************
 * Function Name : GSA_329_AutoCompCreateSessWthOperationHandleAsNull  
 *
 * Description   : This test case to check GSA_API_AutocompleteCreateSession()
 *                 with autocomplete handle passed as NULL  
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for autocomplete configuration,
 *                   3) create autocomp search session using the parameters set in the parameter bag
 *                      by calling GSA_API_AutocompleteCreateSession()with autocomplete handle passed as NULL
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_329_AutoCompCreateSessWthOperationHandleAsNull(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    GSA_USER_COOKIE                     user_ctx;
    //TEST_GSA_USER_CTX_DATA              testcase_user_ctx = {0};


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_329_AutoCompCreateSessWthOperationHandleAsNull", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_329", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    g_test_gsa_autocomp_create_sess_flag = false;
  
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_329", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_329", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_329", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_329", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_329", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_329", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        NULL,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_329", 
                "<<<<< Auto complete create session API returned INVALID_PARAM as expected >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            g_test_gsa_autocomp_create_sess_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_329", 
                "<<<<< Auto complete create session API FAILED, returned other than INVALID_PARAM >>>>>, gsa_status:[0x%x]",
                gsa_status));

            status = NOT_OK;

            break;      
        }
        
        /* destroy param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_329", "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_329", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:[0x%x]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        
            break;
        }
        /* making param_bag_handle to invalid after destroy */
        param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;

        status = OK;        

    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {         
        if(param_bag_handle != TEST_GSA_PARAMETER_BAG_INVALID_HANDLE)
        {
            gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;           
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
        "GSA_329", "[Indx][TC_id]:[%u][%u], [create]flag:[%u], status:[%u]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_create_sess_flag,
        status));
    
    if( (g_test_gsa_autocomp_create_sess_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_329", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_329", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_329_AutoCompCreateSessWthOperationHandleAsNull", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_330_AutoCompCreateSessWthCallbkFuncAsNull  
 *
 * Description   : This test case to check GSA_API_AutocompleteCreateSession()
 *                 with autocomplete handle passed as NULL  
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for autocomplete configuration,
 *                   3) create autocomp search session using the parameters set in the parameter bag
 *                      by calling GSA_API_AutocompleteCreateSession()with autocomplete handle passed as NULL
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_330_AutoCompCreateSessWthCallbkFuncAsNull(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    GSA_USER_COOKIE                     user_ctx;
    //TEST_GSA_USER_CTX_DATA              testcase_user_ctx = {0};


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_330_AutoCompCreateSessWthCallbkFuncAsNull", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_330", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    g_test_gsa_autocomp_create_sess_flag = false;
  
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_330", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_330", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_330", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_330", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_330", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_330", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        NULL,
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_330", 
                "<<<<< Auto complete create session API returned INVALID_PARAM as expected >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            g_test_gsa_autocomp_create_sess_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_330", 
                "<<<<< Auto complete create session API FAILED, returned other than INVALID_PARAM >>>>>, gsa_status:[0x%x]",
                gsa_status));

            status = NOT_OK;

            break;      
        }
        
        /* destroy param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_330", "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_330", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:[0x%x]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        
            break;
        }
        /* making param_bag_handle to invalid after destroy */
        param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;

        status = OK;        

    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {         
        if(param_bag_handle != TEST_GSA_PARAMETER_BAG_INVALID_HANDLE)
        {
            gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;           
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
        "GSA_330", "[Indx][TC_id]:[%u][%u], [create]flag:[%u], status:[%u]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_create_sess_flag,
        status));
    
    if( (g_test_gsa_autocomp_create_sess_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_330", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_330", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_330_AutoCompCreateSessWthCallbkFuncAsNull", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_331_AutoCompStartWthCallbkFuncAsNull  
 *
 * Description   : This test case to check with GSA_API_AutocompleteStart() with callback function as NULL.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for autocomplete configuration,
 *                   3) create autocomp search session using the parameters set in the parameter bag
 *                      by calling GSA_API_AutocompleteCreateSession(), 
 *                      handle to created session will be created.
 *                   4) initiate Auto complete search on the sources set by calling
 *                      GSA_API_AutocompleteStart() with callback function as NULL.
 *                   5) destroy created session frm step 3 by calling GSA_API_AutocompleteDestroySession()
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_331_AutoCompStartWthCallbkFuncAsNull(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    STATUS                              destroy_status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    //SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    //SYSTEM_STATUS                       sys_status; 
    GSA_USER_COOKIE                     user_ctx;
    //TEST_GSA_USER_CTX_DATA              testcase_user_ctx = {0};


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_331_AutoCompStartWthCallbkFuncAsNull", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_331", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_331", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_331", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_331", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_331", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_331", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_331", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_331", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_331", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_331", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }       

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_331", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        NULL,
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_331", 
                "<<<<< Auto complete start API has returned INVALID_PARAM as expected >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            g_test_gsa_autocomp_start_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_331", 
                "<<<<< Auto complete start API has FAILED, it returned other than INVALID_PARAM >>>>>, gsa_status:[0x%x]",
                gsa_status));

            status = NOT_OK;

            break;  
        }

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_331", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_331", 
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

    if(status == NOT_OK)
    {
        /* need to destroy param bag if any system string api's fail */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_331", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_331", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_331", "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        testcase_id,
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
            "GSA_331", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_331", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_331_AutoCompStartWthCallbkFuncAsNull", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}



/******************************************************************************
 * Function Name : GSA_332_AutoCompDestroySessWthCallbkFuncAsNULL 
 *
 * Description   : This test case to check GSA_API_AutocompleteDestroySession()API with
 *                 callback function as NULL.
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
 *                      with callback function as NULL.
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_autocomp_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_332_AutoCompDestroySessWthCallbkFuncAsNULL(uint16_t indx, 
                                    ULONG testcase_id,
                                    uint32_t source)
{
    STATUS                              status = NOT_OK;
    STATUS                              destroy_status = NOT_OK;
    GSA_API_STATUS                      gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    GSA_PARAMETER_BAG                   param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER         * param_bag = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     * autocomp_cfg = NULL;
    //SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE                autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_STRING_DATA                     autocomp_str_data;
    //SYSTEM_STATUS                       sys_status; 
    GSA_USER_COOKIE                     user_ctx;
    //TEST_GSA_USER_CTX_DATA              testcase_user_ctx = {0};
    //STATUS                                destroy_status = NOT_OK;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_332_AutoCompDestroySessWthCallbkFuncAsNULL", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_332", "I/P params [Indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        testcase_id,
        g_test_gsa_autocomp_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    g_test_gsa_autocomp_create_sess_flag = false;
    g_test_gsa_autocomp_start_flag = false;
    g_test_gsa_autocomp_destroy_sess_flag = false;

    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_332", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_332", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* configure the autocomplete params */
        autocomp_cfg = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)APIMalloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((autocomp_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_332", 
                "<<<<< APIMalloc for auto_comp_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[autocomp_cfg][param_bag] - [%u][%u]", 
                sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            break;
        }

        memset(autocomp_cfg, 0x00, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_autocomp_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetAutocompParams(indx,
                                            testcase_id,
                                            source,
                                            autocomp_cfg,
                                            param_bag);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_332", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        /* set param value to created param bag */
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_autocomp_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_332", 
                "<<<<< param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_create_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx; 
        
        /* create auto complete search session for parameter set in param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_332", "GSA_API_AutocompleteCreateSession called"));
        gsa_status = GSA_API_AutocompleteCreateSession(
                        param_bag_handle,
                        &autocomp_handle,
                        (GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN)Test_GSA_AutocompCreateSessionCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_332", 
                "<<<<< create session FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till create session callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_332", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_create_sess_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* create system string */
        status = Test_GSA_SysStrCreate(
                            g_test_gsa_autocomp_input_params[indx].search_str,
                            &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_332", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }       

        autocomp_str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomp_str_data.string.system_string = sys_str_handle;

        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_autocomp_start_callbk_st;
        
        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
        /* Initiate auto complete on sources set */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_332", "GSA_API_AutocompleteStart called"));
        gsa_status = GSA_API_AutocompleteStart(
                        &autocomp_str_data,
                        autocomp_handle,
                        5,
                        (GSA_AUTOCOMPLETE_START_CALLBACK_FN)Test_GSA_AutocompStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_332", 
                "<<<<< autocomp start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till autocomp start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_332", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_autocomp_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* destroy session */
        g_test_gsa_tc_user_ctx.testcase_id = 
            testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsa_autocomp_input_params[indx].expctd_destroy_sess_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* Callback is optional for auto complete destroy API.It is expected 
         * behavior to ignore null callback handler and proceed to destroy the session 
         */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_332", "GSA_API_AutocompleteDestroySession without callback function called"));
        gsa_status = GSA_API_AutocompleteDestroySession(
                        autocomp_handle, 
                        NULL, 
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_332", 
                "<<<<< Auto complete destroy session API returns GSA_API_STATUS_OK as expected even though callback function passed is NULL >>>>>, gsa_status:[0x%x]", 
                gsa_status));

            g_test_gsa_autocomp_destroy_sess_flag = true;
            autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            
            destroy_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_332", 
                "<<<<< Auto complete start FAILED as API returned wrong status >>>>>, gsa_status:[0x%x]",
                gsa_status));
            
            //autocomp_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            status = NOT_OK;

            break;
        }

        /* destroy session and handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_332", "Test_GSA_DestroySessionsAndHandles called"));         
        status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_332", 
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

    if(status == NOT_OK)
    {
        /* need to destroy param bag if any system string api's fail */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_332", "Test_GSA_DestroySessionsAndHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_DestroySessionsAndHandles(indx,
                                                    sys_str_handle,
                                                    autocomp_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_332", 
                "<<<<< Test_GSA_DestroySessionsAndHandles FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_332", "[Indx][TC_id]:[%u][%u], [create-start-destroy]flags:[%u-%u-%u], status:[%u]",
        indx,
        testcase_id,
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
            "GSA_332", "<<<<< [Indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_332", "<<<<< [Indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_332_AutoCompDestroySessWthCallbkFuncAsNULL", 
        "[Indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}



