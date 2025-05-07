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
*  File Name           : gsa_search_pdl3_testcase.c
*  Author              : Sandesh Reddy
*  Originated          : 06/08/2012
*
*  Description         : This file contains GSA PDL3 test cases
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
extern bool g_test_gsa_search_start_flag;
extern bool g_test_gsa_search_retrieve_result_flag;
extern bool g_test_gsa_search_close_flag;
extern bool g_test_gsa_search_stop_flag;
extern TEST_GSA_USER_CTX_DATA g_test_gsa_tc_user_ctx;

TEST_GSA_SEARCH_INPUT_PARAMS_FOR_PDL3 g_test_gsa_search_pdl3_input_params[] = 
        {
/* index */ /*test case id -|- num params -|- search str -|- jump char -|- skip index value -|- carousel mode -|-- start callbck --|-- retrieve callbck --|-- close callbck --|-- stop callbck --*/

/* circular navigation, char jump, skip index and recomendations testcase */

            /* circular navigation in forward direction in 3 loops for result count 2 in ascending order */
/* 200 */   {GSA_TESTCASE_201, 4, (uint8_t *)"RES02", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation in forward direction in 2 loops for result count 10 in ascending order */
/* 201 */   {GSA_TESTCASE_202, 4, (uint8_t *)"RES10", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation in forward direction in 2 loops for result count 12 in ascending order */
/* 202 */   {GSA_TESTCASE_203, 4, (uint8_t *)"RES12", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation in forward direction in 2 loops for result count 12 in descending order */
/* 203 */   {GSA_TESTCASE_204, 4, (uint8_t *)"RES12", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_DESCENDING,           GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* circular navigation in reverse direction in 3 loops for result count 2 in ascending order */
/* 204 */   {GSA_TESTCASE_205, 4, (uint8_t *)"RES02", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation in reverse direction in 2 loops for result count 10 in ascending order */
/* 205 */   {GSA_TESTCASE_206, 4, (uint8_t *)"RES10", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation in reverse direction in 2 loops for result count 12 in ascending order */
/* 206 */   {GSA_TESTCASE_207, 4, (uint8_t *)"RES12", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation in reverse direction in 2 loops for result count 12 in descending order */
/* 207 */   {GSA_TESTCASE_208, 4, (uint8_t *)"RES12", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_DESCENDING,           GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* circular navigation forward direction in 3 loop and reverse direction 3 loop for result count 2 in ascending order */
/* 208 */   {GSA_TESTCASE_209, 4, (uint8_t *)"RES02", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation forward direction in 1 loop and reverse direction 1 loop for result count 10  in ascending order */
/* 209 */   {GSA_TESTCASE_210, 4, (uint8_t *)"RES10", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation forward direction in 1 loop and reverse direction 1 loop for result count 12  in ascending order */
/* 210 */   {GSA_TESTCASE_211, 4, (uint8_t *)"RES12", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation forward direction in 1 loop and reverse direction 1 loop for result count 12  in descending order */
/* 211 */   {GSA_TESTCASE_212, 4, (uint8_t *)"RES12", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_DESCENDING,           GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* circular navigation reverse direction in 3 loop and forward direction 3 loop for result count 2 in ascending order */
/* 212 */   {GSA_TESTCASE_213, 4, (uint8_t *)"RES02", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation reverse direction in 1 loop and forward direction 1 loop for result count 10  in ascending order */
/* 213 */   {GSA_TESTCASE_214, 4, (uint8_t *)"RES10", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation reverse direction in 1 loop and forward direction 1 loop for result count 12  in ascending order */
/* 214 */   {GSA_TESTCASE_215, 4, (uint8_t *)"RES12", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,            GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* circular navigation reverse direction in 1 loop and forward direction 1 loop for result count 12  in descending order */
/* 215 */   {GSA_TESTCASE_216, 4, (uint8_t *)"RES12", NULL , 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_DESCENDING,           GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},


            /* char jump 'c' with out skip index circular mode OFF  for result count 12 Ascending order*/
/* 216 */   {GSA_TESTCASE_217, 4, (uint8_t *)"RES12", (uint8_t *)"c", 0, GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_ASCENDING,  GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* char jump 'c' with out skip index circular mode OFF  for result count 12 descending order*/
/* 217 */   {GSA_TESTCASE_218, 4, (uint8_t *)"RES12", (uint8_t *)"c", 0, GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_DESCENDING, GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* char jump 'c' with out skip index circular mode ON   for result count 2 Ascending order */
/* 218 */   {GSA_TESTCASE_219, 6, (uint8_t *)"RES02", (uint8_t *)"c", 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}, 
            /* char jump with out skip index circular mode ON   for result count 12 Ascending order */
/* 219 */   {GSA_TESTCASE_220, 6, (uint8_t *)"RES12", (uint8_t *)"c", 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* char jump with out skip index circular mode ON   for result count 12 in descending order */
/* 220 */   {GSA_TESTCASE_221, 6, (uint8_t *)"RES12", (uint8_t *)"c", 0, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_DESCENDING,  GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* char jump 'z' with skip index value 2 in forward direction with circular mode OFF for result count 12 ascending order*/
/* 221 */   {GSA_TESTCASE_222, 6, (uint8_t *)"RES12", (uint8_t *)"z", 2, GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_ASCENDING,  GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* char jump 'z' with skip index value 2 in forward direction with circular mode OFF for result count 12 descending order*/
/* 222 */   {GSA_TESTCASE_223, 6, (uint8_t *)"RES12", (uint8_t *)"z", 2, GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_DESCENDING, GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* char jump 'z' with skip index value 2 in forward direction with circular mode ON for result count 2 ascending order */
/* 223 */   {GSA_TESTCASE_224, 6, (uint8_t *)"RES02", (uint8_t *)"z", 2, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}, 
            /* char jump 'z' with skip index value 2 in forward direction with circular mode ON for result count 12 ascending order */
/* 224 */   {GSA_TESTCASE_225, 6, (uint8_t *)"RES12", (uint8_t *)"z", 2, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* char jump 'z' with skip index value 2 in forward direction with circular mode ON for result count 12 descending order */
/* 225 */   {GSA_TESTCASE_226, 6, (uint8_t *)"RES12", (uint8_t *)"z", 2, GSA_CAROUSEL_MODE_ON, GSA_SORT_ORDER_DESCENDING,   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* char jump 'z' with skip index value 6 in forward direction with circular mode OFF for result count 12 in ascending order*/
/* 226 */   {GSA_TESTCASE_227, 6, (uint8_t *)"RES12", (uint8_t *)"z", 6, GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_ASCENDING, GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* char jump 'z' with skip index value 6 in forward direction with circular mode OFF for result count 12 in descending order*/
/* 227 */   {GSA_TESTCASE_228, 6, (uint8_t *)"RES12", (uint8_t *)"z", 6, GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_DESCENDING,  GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* char jump 'z' with skip index value 6 in forward direction with circular mode ON for result count 2 ascending order */
/* 228 */   {GSA_TESTCASE_229, 6, (uint8_t *)"RES02", (uint8_t *)"z", 6, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}, 
            /* char jump 'z' with skip index value 6 in forward direction with circular mode ON for result count 12 ascending order */
/* 229 */   {GSA_TESTCASE_230, 6, (uint8_t *)"RES12", (uint8_t *)"z", 6, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* char jump 'z' with skip index value 6 in forward direction with circular mode ON for result count 12 descending order */
/* 230 */   {GSA_TESTCASE_231, 6, (uint8_t *)"RES12", (uint8_t *)"z", 6, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_DESCENDING,  GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},


            /* char jump 'c' with skip index value 2 in reverse direction with circular mode OFF for result count 12 in ascending order*/
/* 231 */   {GSA_TESTCASE_232, 6, (uint8_t *)"RES12", (uint8_t *)"c", -2, GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_ASCENDING, GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* char jump 'c' with skip index value 2 in reverse direction with circular mode OFF for result count 12 in descending order */
/* 232 */   {GSA_TESTCASE_233, 6, (uint8_t *)"RES12", (uint8_t *)"c", -2, GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_DESCENDING,GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* char jump 'c' with skip index value 2 in reverse direction with circular mode ON for result count 2 in ascending order*/
/* 233 */   {GSA_TESTCASE_234, 6, (uint8_t *)"RES02", (uint8_t *)"c", -2, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,  GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}, 
            /* char jump 'c' with skip index value 2 in reverse direction with circular mode ON for result count 12 in ascending order*/
/* 234 */   {GSA_TESTCASE_235, 6, (uint8_t *)"RES12", (uint8_t *)"c", -2, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING,  GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* char jump 'c' with skip index value 2 in reverse direction with circular mode ON for result count 12 in descending order*/
/* 235 */   {GSA_TESTCASE_236, 6, (uint8_t *)"RES12", (uint8_t *)"c", -2, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_DESCENDING, GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* char jump 'c' with skip index value 6 in reverse direction with circular mode OFF for result count 12 in ascending order*/
/* 236 */   {GSA_TESTCASE_237, 6, (uint8_t *)"RES12", (uint8_t *)"c", -6, GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_ASCENDING, GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* char jump 'c' with skip index value 6 in reverse direction with circular mode OFF for result count 12 in descending order*/
/* 237 */   {GSA_TESTCASE_238, 6, (uint8_t *)"RES12", (uint8_t *)"c", -6, GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_DESCENDING, GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* char jump 'c' with skip index value 6 in reverse direction with circular mode ON for result count 2 in ascending order*/
/* 238 */   {GSA_TESTCASE_239, 6, (uint8_t *)"RES02", (uint8_t *)"c", -6, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING, GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},  
            /* char jump 'c' with skip index value 6 in reverse direction with circular mode ON for result count 12 in ascending order*/
/* 239 */   {GSA_TESTCASE_240, 6, (uint8_t *)"RES12", (uint8_t *)"c", -6, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_ASCENDING, GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
            /* char jump 'c' with skip index value 6 in reverse direction with circular mode ON for result count 12 in descending order*/
/* 240 */   {GSA_TESTCASE_241, 6, (uint8_t *)"RES12", (uint8_t *)"c", -6, GSA_CAROUSEL_MODE_ON,  GSA_SORT_ORDER_DESCENDING, GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},
    
            /* search operation for search string under recomendations */
/* 241 */   {GSA_TESTCASE_242, 3, (uint8_t *)"vod", NULL, 0,  GSA_CAROUSEL_MODE_OFF,  GSA_SORT_ORDER_ASCENDING,             GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}

    };

/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_GSA_SetSearchParamsForPDL3(
                                uint16_t indx,
                                ULONG testcase_id, 
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle char_jump_handle);
static STATUS Test_GSA_SetSearchParamsForCircularNavigation(
                                uint16_t indx,
                                ULONG testcase_id, 
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForCharJumpWithAndWithoutSkipIndex(
                                uint16_t indx,
                                ULONG testcase_id, 
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle char_jump_handle);
static STATUS Test_GSA_SetSearchTypeRecomendations(
                                uint16_t indx,
                                ULONG testcase_id, 
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_CloseAndDestroyHandlesForPDL3(uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle reg_handle,
                                GSA_OPERATION_HANDLE search_handle,
                                GSA_PARAMETER_BAG param_bag_handle);

/* STATIC FUNCTION IMPLEMENTATIONS */

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForPDL3
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation with indx.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        :  STATUS, OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForPDL3(uint16_t indx,
                                ULONG testcase_id, 
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle char_jump_handle)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForPDL3", 
        "[indx]:[%u] [TC_id]:[%u] [source]:[0x%x], sys_str_handle:[0x%x]--Entry",
        indx, testcase_id, source, sys_str_handle));

    /* Circular Navigation search*/
    if((testcase_id >= GSA_TESTCASE_201) && (testcase_id <= GSA_TESTCASE_216))
    {
         status = Test_GSA_SetSearchParamsForCircularNavigation(indx,
                                                testcase_id, 
                                                source,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle);
    }

    /* char jump testcases */
    if((testcase_id >= GSA_TESTCASE_217) && (testcase_id <= GSA_TESTCASE_241))
    {
         status = Test_GSA_SetSearchParamsForCharJumpWithAndWithoutSkipIndex(indx,
                                                testcase_id, 
                                                source,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle,
                                                char_jump_handle);
    }

    /* Recomendation search */
    if((testcase_id == GSA_TESTCASE_242))
    {
    status = Test_GSA_SetSearchTypeRecomendations(indx, 
                                                testcase_id, 
                                                source,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForPDL3", 
        "[indx]:[%u] [TC_id]:[%u] [source]:[0x%x] status:[%u]--Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForCircularNavigation
 *
 * Description   : configure the search paramters to perform search operation for circular 
 *                 navigation in ascending and descending order.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForCircularNavigation(
                                uint16_t indx,
                                ULONG testcase_id, 
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForCircularNavigation", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = (GSA_SORT_ORDER)g_test_gsa_search_pdl3_input_params[indx].sort_order;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 25;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);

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

        param_bag[3].type                   = GSA_PARAM_TYPE_CAROUSEL_MODE;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value         = (GSA_CAROUSEL_MODE)g_test_gsa_search_pdl3_input_params[indx].carousel_mode;          
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForCircularNavigation", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForCircularNavigation", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForCharJump
 * Description   : configure the search paramters to perfrom char jump on an 
 *                 alphabetically sorted list with skip index and carousel mode ON
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *                 [in]SYSTEMSTRING_Handle char_jump_handle 
 *                 [in]GSA_SKIP_CONFIG  *skip_index_config
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForCharJumpWithAndWithoutSkipIndex(
                                uint16_t indx,
                                ULONG testcase_id, 
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle char_jump_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForCharJumpWithAndWithoutSkipIndex", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = (GSA_SORT_ORDER)g_test_gsa_search_pdl3_input_params[indx].sort_order;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 25;
        search_cfg->partial_threshold                   = 1;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);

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


        /* 
         * For jump char 'Z', assets in sorted order retrieved in order z1core droid, 
         * z2core droid, z3core droid, a1core droid, a2core droid, b1core droid, b2core droid,
         * c1core droid, c2core droid, c3core droid.. Assets are configured in same manner 
         * in CMDC server
         */ 

        /* 
         * For jump char 'C', assets in sorted order retrieved in order
         * c1core droid, c2core droid, c3core droid.. 
         * z3core droid, a1core droid, a2core droid, b1core droid, b2core droid,
         * Assets are configured in same manner in CMDC server
         */ 
        
        param_bag[3].type                   = GSA_PARAM_TYPE_JUMP_STRING;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = char_jump_handle;
    
        param_bag[4].type                   = GSA_PARAM_TYPE_SKIP_INDEX;
        param_bag[4].sources                = source;
        param_bag[4].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[4].validity               = GSA_PARAMETER_VALID;
        param_bag[4].data.sign_int_value    = (int32_t)g_test_gsa_search_pdl3_input_params[indx].skip_index_value;
                
        param_bag[5].type                   = GSA_PARAM_TYPE_CAROUSEL_MODE;
        param_bag[5].sources                = source;
        param_bag[5].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[5].validity               = GSA_PARAMETER_VALID;
        param_bag[5].data.int_value         = (GSA_CAROUSEL_MODE)g_test_gsa_search_pdl3_input_params[indx].carousel_mode;
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForCharJumpWithAndWithoutSkipIndex", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForCharJumpWithAndWithoutSkipIndex", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchTypeRecomendations
 *
 * Description   : configure the search type to recomendations and search.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchTypeRecomendations(
                                uint16_t indx,
                                ULONG testcase_id, 
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchTypeRecomendations", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));;

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = (GSA_SORT_ORDER)g_test_gsa_search_pdl3_input_params[indx].sort_order;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 5;
        search_cfg->partial_threshold                   = 1;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/

        /* Search type recomendations */
        search_cfg->search_type                         = GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH;

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);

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
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchTypeRecomendations", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchTypeRecomendations", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_CloseAndDestroyHandlesForPDL3
 *
 * Description   : configure the search and autocomplete paramters to perfrom 
 *                 search and autocomplete operation with indx.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        :  STATUS, OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_CloseAndDestroyHandlesForPDL3(uint16_t indx,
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
        "Test_GSA_CloseAndDestroyHandlesForPDL3", 
        "[indx][TC_id]::[%u][%u]--Entry\nsys_str_handle:[0x%x]\nreg_handle:[0x%x]\nsearch_handle:[0x%x]\nparam_bag_handle:[0x%x]",
        indx, g_test_gsa_search_pdl3_input_params[indx].testcase_id,
        sys_str_handle, reg_handle, search_handle, param_bag_handle));

    /* destroy system string for sys_str_handle */
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {            
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandlesForPDL3", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, sys_str_handle:[0x%x], sys_status:[0x%x]",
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
                "Test_GSA_CloseAndDestroyHandlesForPDL3", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, reg_handle:[0x%x], sys_status:[0x%x]",
                reg_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* close search */
    if(search_handle != TEST_GSA_OPERATION_INVALID_HANDLE)
    {
        /* user ctx for search close */
        g_test_gsa_tc_user_ctx.testcase_id = 
                g_test_gsa_search_pdl3_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandlesForPDL3", "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(search_handle, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSA_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandlesForPDL3", 
                "<<<<< search close FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle, gsa_status));
            status = NOT_OK;
        }
        
        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandlesForPDL3", 
            "CoreDroidSemPend called on SearchClose"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
    }

    /* destroy param bag */
    if(param_bag_handle != TEST_GSA_OPERATION_INVALID_HANDLE)
    {        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandlesForPDL3", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandlesForPDL3", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:[0x%x]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_CloseAndDestroyHandlesForPDL3", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_search_pdl3_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : GSA_201_SearchCircularNavigFwdDirect  
 *
 * Description   : This test case to provide search operation for search string,
 *                 with carousel mode ON for different result counts in forward direction 
 *                 page wise retrieval.
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perform search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result page wise with 5 results per page in forward direction 
 *                      by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_pdl3_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_201_SearchCircularNavigFwdDirect(uint16_t indx,
                                        ULONG testcase_id, 
                                        uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      handle_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    uint32_t                    page_retrieval_count = 0;
    uint32_t                    end_page_res_check = 0;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_201_SearchCircularNavigFwdDirect", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_201", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_pdl3_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_201", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_201", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }  
        /* debug to print param bag handle */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	        "GSA_201", 
	        "<<<<< param bag handle created succesfully >>>>>, param_bag_handle:[0x%X]", 
	        param_bag_handle));

        /* create system string for search string*/
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_pdl3_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_201", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_201", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_201", 
                "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForPDL3(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle,
                                        SYSTEMSTRING_NULL_HANDLE);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_201", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_pdl3_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_201", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_201", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_201", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_201", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_201", "GSA_API_SearchGetResultCount called. search_handle - [0x%X]",
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_201", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_201", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            
            /* here 5 results are considered as one page */
            if(result_count >= 5)
            {
                /* 
                 * If result count is greater than 5, number of pages retrieved in mumliples of 5
                 * in 2 loops. 
                 * if result count is 10, page retrieval count is 2X2. 
                 * if result count is 12, page retrieval count is 2X2 + 1
                 * if result count is 22, page retrieval count is 4X2 + 1
                 */
                
                page_retrieval_count = (result_count/5)*2;
                end_page_res_check = result_count % 5;
                if(end_page_res_check != 0)
                {
                      page_retrieval_count++;
                }
                /* Expected page retrieval count is 5 if result_count is greater than 5 */
                g_test_gsa_tc_user_ctx.received_result_count = 5;
            }
            else
            {   
                 /* If result count is less than 5, page retrival is done 3 times */    
                 page_retrieval_count = 3;

                 /* 
                  * Expected page retrieval count is equal to result count if result_count is 
                  * less than 5
                  */
                 g_test_gsa_tc_user_ctx.received_result_count = result_count;
            }    
            
                
            /* here go for NEXT Pg till page_retrieval_count equal to zero, here 5 results are considered as one page */
            do
            {
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                            testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                            (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_retrieve_callbk_st;
                //g_test_gsa_tc_user_ctx.received_result_count = 5;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_201", 
                    "GSA_API_SearchRetrieveResults called with NEXT PAGE, page_retrieval_count:[%d]",
                    page_retrieval_count));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_201", 
                        "<<<<< search retrieve result FAILED for NEXT page>>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* 
                 * pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_201", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                if(g_test_gsa_search_retrieve_result_flag == false)/* Exit from page retrieval loop */
                {
                    status = NOT_OK;
                    break;
                }              
            }while(--page_retrieval_count); 
            
            if(g_test_gsa_search_retrieve_result_flag == false)/*  Exit from main loop */
            {
                status = NOT_OK;
                break;
            }   
        }
        /* if result_count for a search string is zero, no need to retrieve the results */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_201", "search get result count is ZERO"));

            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_201", "Test_GSA_CloseAndDestroyHandlesForPDL3 called"));        
        status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx, 
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {           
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

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_201", "Test_GSA_CloseAndDestroyHandlesForPDL3 called - becoz of incorrect behaviour"));        
        handle_status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(handle_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_201", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesForPDL3 FAILED >>>>>, handle_status:[%d]", 
                handle_status));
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
        "GSA_201", 
        "[indx][TC_id]:[%d][%d], [start-retrieve-close]flags:[%d-%d-%d], status:[%d], result_count:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status,
        result_count));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK) &&
        (result_count > 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_201", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_201", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_201_SearchCircularNavigFwdDirect", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}




/******************************************************************************
 * Function Name : GSA_205_SearchCircularNavigRevrDirect  
 *
 * Description   : This test case to provide search operation for search string,
 *                 with carousel mode ON for different result counts in reverse direction 
 *                 page wise retrieval.
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perform search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result page wise with 5 results per page in reverse direction 
 *                      by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_pdl3_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_205_SearchCircularNavigRevrDirect(uint16_t indx,
                                        ULONG testcase_id, 
                                        uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      handle_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    uint32_t                    page_retrieval_count = 0;
    uint32_t                    end_page_res_check = 0;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_205_SearchCircularNavigRevrDirect", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_205", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_pdl3_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_205", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_205", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }
        /* debug to print param bag handle */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_151", 
        "<<<<< param bag handle created succesfully >>>>>, param_bag_handle:[0x%X]", 
        param_bag_handle));

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_pdl3_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_205", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_205", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_205", 
                "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForPDL3(indx, 
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle,
                                        SYSTEMSTRING_NULL_HANDLE);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_205", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_pdl3_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_205", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_205", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_205", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_205", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        
        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_205", "GSA_API_SearchGetResultCount called. search_handle - [0x%X]",
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_205", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_205", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* here 5 results are considered as one page */
            if(result_count >= 5)
            {

                /* 
                 * If result count is greater than 5, number of pages retrieved in mumliples of 5
                 * in 2 loops.
                 * if result count is 10, page retrieval count is 2X2.
                 * if result count is 12, page retrieval count is 2X2 + 1.
                 * if result count is 22, page retrieval count is 4X2 + 1
                 */
                page_retrieval_count = (result_count/5)*2;
                end_page_res_check = result_count % 5;
                if(end_page_res_check != 0)
                {
                      page_retrieval_count++;
                }
                /* Expected page retrieval count is 5 if result_count is greater than 5 */
                g_test_gsa_tc_user_ctx.received_result_count = 5;
            }
            else
            {   
                 page_retrieval_count = 3;
                 /* Expected page retrieval count is result_count if result_count is less than 5 */
                 g_test_gsa_tc_user_ctx.received_result_count = result_count;
            }   
 
            /* 
             * here go for PREV Pg retrieval with 5 results per page in the reverse direction till
             * page_retrieval_count is equal to zero
             */
            do
            {
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                            testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                            (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_retrieve_callbk_st;
                //g_test_gsa_tc_user_ctx.received_result_count = 5;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_205", 
                    "GSA_API_SearchRetrieveResults called with PREV PAGE in first loop,page_retrieval_count:[%d]",
                    page_retrieval_count));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_205", 
                        "<<<<< search retrieve result in first loop FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* 
                 * pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_205", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                if(g_test_gsa_search_retrieve_result_flag == false)/* Exit from page retrieval loop */
                {
                    status = NOT_OK;
                    break;
                }        
            }while(--page_retrieval_count); /* BB: check */ 
            if(g_test_gsa_search_retrieve_result_flag == false)/* Exit from main loop */
            {
                status = NOT_OK;
                break;
            }   
        }
             
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_205", "search get result count is ZERO"));

            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_205", "Test_GSA_CloseAndDestroyHandlesForPDL3 called"));        
        status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {   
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

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_205", "Test_GSA_CloseAndDestroyHandlesForPDL3 called - becoz of incorrect behaviour"));        
        handle_status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(handle_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_205", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesForPDL3 FAILED >>>>>, handle_status:[%d]", 
                handle_status));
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
        "GSA_205", 
        "[indx][TC_id]:[%d][%d], [start-retrieve-close]flags:[%d-%d-%d], status:[%d], result_count:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status,
        result_count));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK) &&
        (result_count > 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_205", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_205", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_205_SearchCircularNavigRevrDirect", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}



/******************************************************************************
 * Function Name : GSA_209_SearchCircularNavigFwdTillEndAndRevr  
 *
 * Description   : This test case to provide search operation for search string,
 *                 with carousel mode ON for different result counts in forward and 
 *                 reverse direction page wise retrieval.
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perform search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount for first loop in forward direction
 *                      and second loop in reverse direction.
 *                   5) retrive the search result page wise with 5 results per page in forward direction 
 *                      for first loop and reverse direction for second loop by calling 
 *                      GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_pdl3_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure

 *****************************************************************************/
STATUS GSA_209_SearchCircularNavigFwdTillEndAndRevr(uint16_t indx,
                                        ULONG testcase_id, 
                                        uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      handle_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    uint32_t                    page_retrieval_count = 0;
    uint32_t                    end_page_res_check = 0;
    uint32_t                    loop_count = 0;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_209_SearchCircularNavigFwdTillEndAndRevr", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_209", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_pdl3_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_209", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_209", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        } 
        /* debug to print param bag handle */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_151", 
        "<<<<< param bag handle created succesfully >>>>>, param_bag_handle:[0x%X]", 
        param_bag_handle));

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_pdl3_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_209", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_209", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_209", 
                "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForPDL3(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle,
                                        SYSTEMSTRING_NULL_HANDLE);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_209", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_pdl3_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_209", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_209", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_209", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_209", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_209", "GSA_API_SearchGetResultCount called. search_handle - [0x%X]",
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_209", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_209", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* here 5 results are considered as one page */
            if(result_count >= 5)
            {
                /* 
                 * If result count is greater than 5, number of pages retrieved in multiples of 5
                 * in first loop for forward direction and repeated again in second loop for reverse direction  
                 * if result count is 10, page retrieval count is 2 in first loop for forward direction. 
                 * repeated again in second loop for reverse direction. 
                 * if result count is 12, page retrieval count is 2 + 1 for forward and reverse direction.
                 * if result count is 22, page retrieval count is 4 + 1 for forward and reverse direction
                 */
                page_retrieval_count = (result_count/5);
                end_page_res_check = result_count % 5;
                if(end_page_res_check != 0)
                {
                      page_retrieval_count++;
                }
                /* Expected page retrieval count is 5 if result_count is less than 5 */
                g_test_gsa_tc_user_ctx.received_result_count = 5;
            }
            else
            {   /* If result count is less than 5, page retrival is done 3 times */ 
                page_retrieval_count = 3;
                
                /* Expected page retrieval count is result count if result_count is less than 5 */
                g_test_gsa_tc_user_ctx.received_result_count = result_count;
            }

            loop_count = page_retrieval_count;
            
            /* here go for 5 results per page in forward direction in first loop */
            do
            {
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                            testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                            (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_retrieve_callbk_st;
                //g_test_gsa_tc_user_ctx.received_result_count = 5;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_209", 
                    "GSA_API_SearchRetrieveResults called with NEXT PAGE. page_retrieval_count:[%d]",
                    page_retrieval_count));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_209", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* 
                 * pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_209", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
               
            }while(--page_retrieval_count); /* BB: check */ 
             
            /* Repeat the same number of page retrievals in reverse diraction for second loop */
            while(loop_count > 0) 
            {

                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_209", 
                    "GSA_API_SearchRetrieveResults called with PREV PAGE for second loop. loop_count:[%d]",
                    loop_count));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_209", 
                        "<<<<< search retrieve result FAILED with PREV PAGE for second loop>>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* 
                 * pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_209", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                loop_count--;
            }     
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_209", "search get result count is ZERO"));

            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_209", "Test_GSA_CloseAndDestroyHandlesForPDL3 called"));        
        status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {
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

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_209", "Test_GSA_CloseAndDestroyHandlesForPDL3 called - becoz of incorrect behaviour"));        
        handle_status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(handle_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_209", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesForPDL3 FAILED >>>>>, handle_status:[%d]", 
                handle_status));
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
        "GSA_209", 
        "[indx][TC_id]:[%d][%d], [start-retrieve-close]flags:[%d-%d-%d], status:[%d], result_count:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status,
        result_count));
    
    /* 
     * for this test case validation, result_count > 0 is considered becoz 
     * parameter is set for max parental rating(15) so alteast one event 
     * should be listed in retrieve result api 
     */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK) &&
        (result_count > 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_209", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_209", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_209_SearchCircularNavigFwdTillEndAndRevr", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : GSA_213_SearchCircularNavigRevrTillEndAndFwd  
 *
 * Description   : This test case to provide search operation for search string,
 *                 with carousel mode ON for different result counts in reverse and 
 *                 forward direction page wise retrieval.  
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults in first loop for reverse direction
 *                      and second loop in forward direction
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_pdl3_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_213_SearchCircularNavigRevrTillEndAndFwd(uint16_t indx,
                                        ULONG testcase_id, 
                                        uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      handle_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    uint32_t                    page_retrieval_count = 0;
    uint32_t                    end_page_res_check = 0;
    uint32_t                    loop_count = 0;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_213_SearchCircularNavigRevrTillEndAndFwd", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_213", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_pdl3_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_213", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_213", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }  
        /* debug to print param bag handle */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	        "GSA_151", 
	        "<<<<< param bag handle created succesfully >>>>>, param_bag_handle:[0x%X]", 
	        param_bag_handle));

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_pdl3_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_213", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_213", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_213", 
                "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>,[search_cfg][param_bag] - sizeof[%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForPDL3(indx, 
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle,
                                        SYSTEMSTRING_NULL_HANDLE);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_213", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_pdl3_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_213", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_213", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_213", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_213", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_213", "GSA_API_SearchGetResultCount called. search_handle - [0x%X]",
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_213", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_213", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* here 5 results are considered as one page */
            if(result_count >= 5)
            {
                /* 
                * If result count is greater than 5, number of pages retrieved in multiples of 5
                * in first loop for reverse direction and repeated again in second loop for forward direction.
                * if result count is 10, page retrieval count is 2 in first loop for reverse direction. 
                * repeated again in second loop for forward direction.
                * if result count is 12, page retrieval count is 2 + 1 for reverse and forward direction.
                * if result count is 22, page retrieval count is 4 + 1 for reverse and forward direction.
                */
                page_retrieval_count = (result_count/5);
                end_page_res_check = result_count % 5;
                if(end_page_res_check != 0)
                {
                      page_retrieval_count++;
                }
                /* Expected page retrieval count is 5 if result_count is greater than 5 */
                g_test_gsa_tc_user_ctx.received_result_count = 5;
            }
            else
            {   /* If result count is less than 5, page retrival is done 3 times */ 
                page_retrieval_count = 3;

                /* Expected page retrieval count is result count if result_count is less than 5 */
                g_test_gsa_tc_user_ctx.received_result_count = result_count;
            }

            loop_count = page_retrieval_count;
            
            /* here go for retrieval in reverse direction for one loop with 5 results per page */
            do
            {
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                            testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                            (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_retrieve_callbk_st;
                //g_test_gsa_tc_user_ctx.received_result_count = 5;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                
                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_213", 
                    "GSA_API_SearchRetrieveResults called with PREV PAGE. page_retrieval_count:[%d]",
                    page_retrieval_count));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_213", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* 
                 * pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_213", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
                
            }while(--page_retrieval_count);

            /* Repeat the same number of page retrievals in forward diraction for second loop */
            while (loop_count > 0)
            {
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_213", 
                    "GSA_API_SearchRetrieveResults called with NEXT page in second loop. loop_count: [%d]",
                    loop_count));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_213", 
                        "<<<<< search retrieve result FAILED with NEXT page in second loop>>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /*
                 * pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_213", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                loop_count--;
            }
            
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_213", "search get result count is ZERO"));

            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_213", "Test_GSA_CloseAndDestroyHandlesForPDL3 called"));        
        status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {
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

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_213", "Test_GSA_CloseAndDestroyHandlesForPDL3 called - becoz of incorrect behaviour"));        
        handle_status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(handle_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_213", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesForPDL3 FAILED >>>>>, handle_status:[%d]", 
                handle_status));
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
        "GSA_213", 
        "[indx][TC_id]:[%d][%d], [start-retrieve-close]flags:[%d-%d-%d], status:[%d], result_count:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status,
        result_count));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK) &&
        (result_count > 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_213", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_213", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_213_SearchCircularNavigRevrTillEndAndFwd", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}



/******************************************************************************
 * Function Name : GSA_217_SearchCharJumpWthAndWthoutSkipIndx
 *
 * Description   : This test case to provide search operation with char jump, 
 *                 without and with skip index(Possitive and negative) values 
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_pdl3_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_217_SearchCharJumpWthAndWthoutSkipIndx(uint16_t indx,
                                        ULONG testcase_id, 
                                        uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      handle_status = NOT_OK;
    SYSTEM_STATUS               sys_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         char_jump_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_217_SearchCharJumpWthAndWthoutSkipIndx", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_217", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_pdl3_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;

    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_217", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }  
        /* debug to print param bag handle */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	        "GSA_217", 
	        "<<<<< param bag handle created succesfully >>>>>, param_bag_handle:[0x%X]", 
	        param_bag_handle));

        /* create system string */
        sys_status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_pdl3_input_params[indx].search_str,
                                &sys_str_handle);
        if(sys_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, sys_status:[%d]", 
                sys_status));
            
            status= NOT_OK;
            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));
            
            break;
        }
        /* create system string for character */
        sys_status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_pdl3_input_params[indx].char_jump_str,
                                &char_jump_handle); 
        if(sys_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", 
                "<<<<< Test sys str create FAILED for char_jump_handle_for_c>>>>>, sys_status:[%d]", 
                status));
            status = NOT_OK;

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        
        status = Test_GSA_SetSearchParamsForPDL3(indx, 
                                              testcase_id,
                                              source,
                                              sys_str_handle,
                                              search_cfg,
                                              param_bag,
                                              reg_handle,
                                              char_jump_handle);
        if(status != OK)
        {
           break;
        }
        
        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_217", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                    param_bag_handle,
                    param_bag,
                    g_test_gsa_search_pdl3_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_217", 
            "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
            gsa_status));
        status = NOT_OK;

        break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_217", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_217", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_217", "GSA_API_SearchGetResultCount called. search_handle - [0x%X]",
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_217", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {   
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_217", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* 
             * pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC); 

            if(g_test_gsa_search_retrieve_result_flag == false)
            {
                status = NOT_OK;
                break;
            }   
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }
        
        /* destroy system string for char_jump_handle */
        if(char_jump_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(char_jump_handle);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_217", 
                    "<<<<< char_jump_handle destroy failed >>>>> sys_status:[0x%x]", sys_status));
                status = NOT_OK;
                break;
            }
        }
        char_jump_handle = SYSTEMSTRING_NULL_HANDLE;

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_217", "Test_GSA_CloseAndDestroyHandlesForPDL3 called"));        
        status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {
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
        /* destroy system string for char_jump_handle */
        if(char_jump_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(char_jump_handle );
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_217", 
                    "<<<<< char_jump_handle destroy failed >>>>>,  sys_status:[0x%x]",sys_status));
            }
        }
        
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_217", "Test_GSA_CloseAndDestroyHandlesForPDL3 called - becoz of incorrect behaviour"));        
        handle_status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(handle_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_217", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesForPDL3 FAILED >>>>>, handle_status:[%d]", 
                handle_status));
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
        "GSA_217", 
        "[indx][TC_id]:[%d][%d], [start-retrieve-close]flags:[%d-%d-%d], status:[%d],result_count:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status,
        result_count));

    if((g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK)&&
        (result_count > 0)) 
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_217", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_217", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_217_SearchCharJumpWthAndWthoutSkipIndx", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}



/******************************************************************************
 * Function Name : GSA_242_SearchWithTypeRecomendations  
 *
 * Description   : This test case to provide search operation with search type recomendations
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_pdl3_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_242_SearchWithTypeRecomendations(uint16_t indx, /* BB: is this tested ..? */
                                        ULONG testcase_id, 
                                        uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      handle_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_242_SearchWithTypeRecomendations", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_242", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_pdl3_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_242", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }  
        /* debug to print param bag handle */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	        "GSA_151", 
	        "<<<<< param bag handle created succesfully >>>>>, param_bag_handle:[0x%X]", 
	        param_bag_handle));

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_pdl3_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }
        

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_pdl3_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForPDL3(indx, 
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle,
                                        SYSTEMSTRING_NULL_HANDLE);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%d]", 
                status));

            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_242", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_pdl3_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_242", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_242", "GSA_API_SearchStart, search_handle:[0x%x]", search_handle));

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_242", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_242", "GSA_API_SearchGetResultCount called. search_handle - [0x%X]",
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_242", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_pdl3_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_242", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* 
             * pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);   

            if(g_test_gsa_search_retrieve_result_flag == false)
            {
                status = NOT_OK;
                break;
            }   
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_242", "Test_GSA_CloseAndDestroyHandlesForPDL3 called"));        
        status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {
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
            "GSA_242", "Test_GSA_CloseAndDestroyHandlesForPDL3 called - becoz of incorrect behaviour"));        
        handle_status = Test_GSA_CloseAndDestroyHandlesForPDL3(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_242", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesForPDL3 FAILED >>>>>, handle_status:[%d]", 
                handle_status));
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
        "GSA_242", 
        "[indx][TC_id]:[%d][%d], [start-retrieve-close]flags:[%d-%d-%d], status:[%d]",
        indx,
        testcase_id,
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
            "GSA_242", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_242", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_242_SearchWithTypeRecomendations", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}






