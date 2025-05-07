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
*  Task/Module Name    : GSAMS(Global Search Aggregator)
*  File Name           : gsa_ms_testcase.h
*  Author              : Basawaraj Beli
*  Originated          : 18/07/2011
*
*  Description         : This file contains declerations related to
*                        GSAMS test cases
*
*********************************************************************/
#ifndef _GSAMS_TESTCASE_H_
#define _GSAMS_TESTCASE_H_

#include "testsuite.h"



/* Mediashare Search (21401 - 21499) */

#define GSAMS_TESTCASE_001    (GSAMS_TESTCASE_ID_BASE +  1)    /* 21401 */
#define GSAMS_TESTCASE_002    (GSAMS_TESTCASE_ID_BASE +  2)    /* 21402 */
#define GSAMS_TESTCASE_003    (GSAMS_TESTCASE_ID_BASE +  3)    /* 21403 */
#define GSAMS_TESTCASE_004    (GSAMS_TESTCASE_ID_BASE +  4)    /* 21404 */
#define GSAMS_TESTCASE_005    (GSAMS_TESTCASE_ID_BASE +  5)    /* 21405 */
#define GSAMS_TESTCASE_006    (GSAMS_TESTCASE_ID_BASE +  6)    /* 21406 */
#define GSAMS_TESTCASE_007    (GSAMS_TESTCASE_ID_BASE +  7)    /* 21407 */
#define GSAMS_TESTCASE_008    (GSAMS_TESTCASE_ID_BASE +  8)    /* 21408 */
#define GSAMS_TESTCASE_009    (GSAMS_TESTCASE_ID_BASE +  9)    /* 21409 */
#define GSAMS_TESTCASE_010    (GSAMS_TESTCASE_ID_BASE + 10)    /* 21410 */
#define GSAMS_TESTCASE_011    (GSAMS_TESTCASE_ID_BASE + 11)    /* 21411 */
#define GSAMS_TESTCASE_012    (GSAMS_TESTCASE_ID_BASE + 12)    /* 21412 */
#define GSAMS_TESTCASE_013    (GSAMS_TESTCASE_ID_BASE + 13)    /* 21413 */
#define GSAMS_TESTCASE_014    (GSAMS_TESTCASE_ID_BASE + 14)    /* 21414 */
#define GSAMS_TESTCASE_015    (GSAMS_TESTCASE_ID_BASE + 15)    /* 21415 */
#define GSAMS_TESTCASE_016    (GSAMS_TESTCASE_ID_BASE + 16)    /* 21416 */
#define GSAMS_TESTCASE_017    (GSAMS_TESTCASE_ID_BASE + 17)    /* 21417 */
#define GSAMS_TESTCASE_018    (GSAMS_TESTCASE_ID_BASE + 18)    /* 21418 */
#define GSAMS_TESTCASE_019    (GSAMS_TESTCASE_ID_BASE + 19)    /* 21419 */
#define GSAMS_TESTCASE_020    (GSAMS_TESTCASE_ID_BASE + 20)    /* 21420 */
#define GSAMS_TESTCASE_021    (GSAMS_TESTCASE_ID_BASE + 21)    /* 21421 */
#define GSAMS_TESTCASE_022    (GSAMS_TESTCASE_ID_BASE + 22)    /* 21422 */
#define GSAMS_TESTCASE_023    (GSAMS_TESTCASE_ID_BASE + 23)    /* 21423 */
#define GSAMS_TESTCASE_024    (GSAMS_TESTCASE_ID_BASE + 24)    /* 21424 */
#define GSAMS_TESTCASE_025    (GSAMS_TESTCASE_ID_BASE + 25)    /* 21425 */
#define GSAMS_TESTCASE_026    (GSAMS_TESTCASE_ID_BASE + 26)    /* 21426 */
#define GSAMS_TESTCASE_027    (GSAMS_TESTCASE_ID_BASE + 27)    /* 21427 */
#define GSAMS_TESTCASE_028    (GSAMS_TESTCASE_ID_BASE + 28)    /* 21428 */
#define GSAMS_TESTCASE_029    (GSAMS_TESTCASE_ID_BASE + 29)    /* 21429 */
#define GSAMS_TESTCASE_030    (GSAMS_TESTCASE_ID_BASE + 30)    /* 21430 */
#define GSAMS_TESTCASE_031    (GSAMS_TESTCASE_ID_BASE + 31)    /* 21431 */
#define GSAMS_TESTCASE_032    (GSAMS_TESTCASE_ID_BASE + 32)    /* 21432 */
#define GSAMS_TESTCASE_033    (GSAMS_TESTCASE_ID_BASE + 33)    /* 21433 */
#define GSAMS_TESTCASE_034    (GSAMS_TESTCASE_ID_BASE + 34)    /* 21434 */
#define GSAMS_TESTCASE_035    (GSAMS_TESTCASE_ID_BASE + 35)    /* 21435 */
#define GSAMS_TESTCASE_036    (GSAMS_TESTCASE_ID_BASE + 36)    /* 21436 */
#define GSAMS_TESTCASE_037    (GSAMS_TESTCASE_ID_BASE + 37)    /* 21437 */
#define GSAMS_TESTCASE_038    (GSAMS_TESTCASE_ID_BASE + 38)    /* 21438 */
#define GSAMS_TESTCASE_039    (GSAMS_TESTCASE_ID_BASE + 39)    /* 21439 */
#define GSAMS_TESTCASE_040    (GSAMS_TESTCASE_ID_BASE + 40)    /* 21440 */


#define GSAMS_TESTCASE_099    (GSAMS_TESTCASE_ID_BASE + 99)    /* 21499 */


/* FUNCTION DECLARATIONS */
/* gsa search start callback */
void Test_GSAMS_SearchStartCallbck(GSA_OPERATION_HANDLE op_handle,
                                GSA_SEARCH_STATUS search_status, 
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx); 

/* gsa retrieve results callback */
void Test_GSAMS_SearchRetrieveResultsCallbck(
                                GSA_OPERATION_HANDLE search_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                                uint32_t start_index,
                                uint32_t nb_elem,
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx);

/* gsa close callback */
void Test_GSAMS_SearchCloseCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_CLOSE_STATUS status,
                                GSA_USER_COOKIE user_ctx);

/* gsa search start callback for multiple search operation */
void Test_GSAMS_SearchStartCallbckForMultiSearch(GSA_OPERATION_HANDLE op_handle,
                                            GSA_SEARCH_STATUS search_status, 
                                            GSA_PARAMETER_BAG param_bag,
                                            GSA_USER_COOKIE user_ctx);


/* gsa stop callback */
void Test_GSAMS_SearchStopCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_STOP_STATUS stop_status,
                                GSA_USER_COOKIE user_ctx);


/* Test case declarations for Mediashare search operations */
STATUS GSAMS_001_SearchWithDiffStr(uint16_t indx);
STATUS GSAMS_026_SearchStopInBetween(uint16_t indx);
STATUS GSAMS_027_SearchInLoop(uint16_t indx);
#if 0 /* GK: Not in the present scope */
STATUS GSAMS_035_SearchForLastNextPgAndPrevPg(uint16_t indx);
STATUS GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg(uint16_t indx);
#endif 
STATUS GSAMS_037_SearchStopAfterCompletion(uint16_t indx);

#endif /* _GSAMS_TESTCASE_H_ */
