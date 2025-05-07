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
*  File Name           : gsa_search_testcase_1.c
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
bool g_test_gsa_search_start_flag = false;              /* used for TC validation flag for search start */
bool g_test_gsa_search_retrieve_result_flag = false;    /* used for TC validation flag for search retrieve results */
bool g_test_gsa_search_stop_flag = false;               /* used for TC validation flag for search stop */
bool g_test_gsa_search_close_flag = false;              /* used for TC validation flag for search close */

/* FUNCTION DECLARATIONS */
TEST_GSA_USER_CTX_DATA g_test_gsa_tc_user_ctx = {0};



TEST_GSA_SEARCH_INPUT_PARAMS g_test_gsa_search_5b_input_params[] = 
        {
/* index */ /*-- test case id --|-- num params --|-- search str --|-- start callbck --|-- retrieve callbck --|-- close callbck --\-- stop callbck --*/

            /* search operation with different string field as event title for all source */
/* 0 */     {GSA_TESTCASE_001, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* search str with valid event title small letter */ 
/* 1 */     {GSA_TESTCASE_002, 3, (uint8_t *)"CIFTA",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* search str with valid event title capital letter */ 
/* 2 */     {GSA_TESTCASE_003, 3, (uint8_t *)" Cifta",      GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},       /* search str containing space and event title */
/* 3 */     {GSA_TESTCASE_004, 3, (uint8_t *)"Cifta ",      GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},       /* search str containing event title and space */
/* 4 */     {GSA_TESTCASE_005, 3, (uint8_t *)" Cifta ",     GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},      /* search str containing space + event title and space */
/* 5 */     {GSA_TESTCASE_006, 3, (uint8_t *)"C",           GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},          /* search str containing single character as event title */
/* 6 */     {GSA_TESTCASE_007, 3, (uint8_t *)"123",         GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* search str containing digits as event title */
/* 7 */     {GSA_TESTCASE_008, 3, (uint8_t *)"1",           GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},          /* search str containing single digit as event title */
/* 8 */     {GSA_TESTCASE_009, 3, (uint8_t *)"2a2b",        GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},       /* search str containing digits and character as event title */
/* 9 */     {GSA_TESTCASE_010, 3, (uint8_t *)"a2b2",        GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},       /* search str containing character and digits as event title */
/* 10 */    {GSA_TESTCASE_011, 3, (uint8_t *)"!@#$%^&*",    GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   /* search str with invalid event title */
/* 11 */    {GSA_TESTCASE_012, 3, (uint8_t *)"The",         GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* search str containing known word */
/* 12 */    {GSA_TESTCASE_013, 3, (uint8_t *)"The Cifta",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   /* simple search string */
/* 13 */    {GSA_TESTCASE_014, 3, (uint8_t *)"Lord Of The Rings God Must Be Crazy Priates Of Carebian Harry Potter", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}, /* search str containing larger event title */
/* 14 */    {GSA_TESTCASE_015, 3, (uint8_t *)"    ",        GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},       /* search str containing empty space as event title */ 

            /* search operation with different string field as event synopsis for all source */
/* 15 */    {GSA_TESTCASE_016, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},    
/* 16 */    {GSA_TESTCASE_017, 3, (uint8_t *)"CIFTA",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},    
/* 17 */    {GSA_TESTCASE_018, 3, (uint8_t *)" Cifta",      GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
/* 18 */    {GSA_TESTCASE_019, 3, (uint8_t *)"Cifta ",      GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
/* 19 */    {GSA_TESTCASE_020, 3, (uint8_t *)" Cifta ",     GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},  
/* 20 */    {GSA_TESTCASE_021, 3, (uint8_t *)"C",           GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},      
/* 21 */    {GSA_TESTCASE_022, 3, (uint8_t *)"123",         GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},    
/* 22 */    {GSA_TESTCASE_023, 3, (uint8_t *)"1",           GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},      
/* 23 */    {GSA_TESTCASE_024, 3, (uint8_t *)"2a2b",        GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
/* 24 */    {GSA_TESTCASE_025, 3, (uint8_t *)"a2b2",        GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
/* 25 */    {GSA_TESTCASE_026, 3, (uint8_t *)"!@#$%^&*",    GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}, 
/* 26 */    {GSA_TESTCASE_027, 3, (uint8_t *)"The",         GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        
/* 27 */    {GSA_TESTCASE_028, 3, (uint8_t *)"The Cifta",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
/* 28 */    {GSA_TESTCASE_029, 3, (uint8_t *)"Lord Of The Rings God Must Be Crazy Priates Of Carebian Harry Potter", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}, 
/* 29 */    {GSA_TESTCASE_030, 3, (uint8_t *)"    ",        GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   

            /* search operation with different string field as both event title and event synopsis for all source */
/* 30 */    {GSA_TESTCASE_031, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},    
/* 31 */    {GSA_TESTCASE_032, 3, (uint8_t *)"CIFTA",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},    
/* 32 */    {GSA_TESTCASE_033, 3, (uint8_t *)" Cifta",      GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
/* 33 */    {GSA_TESTCASE_034, 3, (uint8_t *)"Cifta ",      GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
/* 34 */    {GSA_TESTCASE_035, 3, (uint8_t *)" Cifta ",     GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},  
/* 35 */    {GSA_TESTCASE_036, 3, (uint8_t *)"C",           GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},      
/* 36 */    {GSA_TESTCASE_037, 3, (uint8_t *)"123",         GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},    
/* 37 */    {GSA_TESTCASE_038, 3, (uint8_t *)"1",           GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},      
/* 38 */    {GSA_TESTCASE_039, 3, (uint8_t *)"2a2b",        GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
/* 39 */    {GSA_TESTCASE_040, 3, (uint8_t *)"a2b2",        GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
/* 40 */    {GSA_TESTCASE_041, 3, (uint8_t *)"!@#$%^&*",    GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}, 
/* 41 */    {GSA_TESTCASE_042, 3, (uint8_t *)"The",         GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        
/* 42 */    {GSA_TESTCASE_043, 3, (uint8_t *)"The Cifta",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   
/* 43 */    {GSA_TESTCASE_044, 3, (uint8_t *)"Lord Of The Rings God Must Be Crazy Priates Of Carebian Harry Potter", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}, 
/* 44 */    {GSA_TESTCASE_045, 3, (uint8_t *)"    ",        GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},   

            /* search operation with string field as keyword and credits */
/* 45 */    {GSA_TESTCASE_046, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},  
/* 46 */    {GSA_TESTCASE_047, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* search operation without setting search params to param bag for all source */
/* 47 */    {GSA_TESTCASE_048, 1, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_FAILED, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},

            /* Multiple search operation for single search session for event title in all sources */
/* 48 */    {GSA_TESTCASE_049, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_INITIATED, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* simple search operation(for event title) with less time out value in search cfg */
/* 49 */    {GSA_TESTCASE_050, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_TIMEOUT_STOPPED, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},

            /* simple search operation(for event title) make sure result_count=0 but retrieve result called with non zero nbElem in all srcs */
/* 50 */    {GSA_TESTCASE_051, 3, (uint8_t *)"***",         GSA_SEARCH_STATUS_COMPLETE, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},

            /* simple search operation(for event title) make sure result_count=non zero but retrieve result called with zero nbElem in all srcs */
/* 51 */    {GSA_TESTCASE_052, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},

            /* simple search operation for genre and sub-genre */
/* 52 */    {GSA_TESTCASE_053, 5, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation, retrieve the results lesses then result count for event name */
/* 53 */    {GSA_TESTCASE_054, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for only max parental rating = 15 */
/* 54 */    {GSA_TESTCASE_055, 4, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for only min parental rating = 0 */
/* 55 */    {GSA_TESTCASE_056, 4, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for parental rating max = 500 in all srcs negative test case - result_count should be greater than  zero */
/* 56 */    {GSA_TESTCASE_057, 4, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_FAILED, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},
            
            /* Search operation for parental rating min = 500 in all srcs negative test case - result_count should be zero */
/* 57 */    {GSA_TESTCASE_058, 4, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_FAILED, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},
            
            /* Search operation for string_field = All fields(genre=0, parental rating(max=15, min=0), CRITERIA_FLAG = SD_event) in all srcs */
/* 58 */    {GSA_TESTCASE_059, 7, (uint8_t *)"cifta",         GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* search operation for event title in all srcs, go to Next Pg till last pg, go to one extra Next Pg and come back to Prev page i,e last pg */
/* 59 */    {GSA_TESTCASE_060, 4, (uint8_t *)"cifta",         GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for event title in all srcs, Search For NextPg Till last pg And PrevPg Till First pg Plus Extra PrevPg(results should be zero here) */
/* 60 */    {GSA_TESTCASE_061, 4, (uint8_t *)"cifta",         GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* search stop API called after start search notification is complete  */
/* 61 */    {GSA_TESTCASE_062, 7, (uint8_t *)"cifta",         GSA_SEARCH_STATUS_COMPLETE, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},

            /* search stop API called when start search notification is in progress */
/* 62 */    {GSA_TESTCASE_063, 7, (uint8_t *)"cifta",         GSA_SEARCH_STATUS_INITIATED, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for param type for entitlement info */
/* 63 */    {GSA_TESTCASE_064, 4, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for classification id */
/* 64 */    {GSA_TESTCASE_065, 4, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for max & min year of release */
/* 65 */    {GSA_TESTCASE_066, 5, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for channel, time, genre, sub genre, language & year of release */
/* 66 */    {GSA_TESTCASE_067, 9, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* search operation for star rating min=1 paramtype  */
/* 67 */    {GSA_TESTCASE_068, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* search operation for star rating max=5 paramtype */
/* 68 */    {GSA_TESTCASE_069, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for param type price as free */
/* 69 */    {GSA_TESTCASE_070, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for param type price as pay  */
/* 70 */    {GSA_TESTCASE_071, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for param type for broadcaster name */
/* 71 */    {GSA_TESTCASE_072, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for param type for production location*/
/* 72 */    {GSA_TESTCASE_073, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for param type client ID and offer ID*/
/* 73 */    {GSA_TESTCASE_074, 5, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for SD event criteria flag */
/* 74 */    {GSA_TESTCASE_075, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for HD event criteria flag */
/* 75 */    {GSA_TESTCASE_076, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for 3D event criteria flag */
/* 76 */    {GSA_TESTCASE_077, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /*Search operation for Audio format stereo criteria flag  */
/* 77 */    {GSA_TESTCASE_078, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for Audio format multi channel criteria flag */
/* 78 */    {GSA_TESTCASE_079, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for adult criteria flag */
/* 79 */    {GSA_TESTCASE_080, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /*  Search operation for param type year of release min */
/* 80 */    {GSA_TESTCASE_081, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for param type year of release max */
/* 81 */    {GSA_TESTCASE_082, 4, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for recorded event flag */
/* 82 */    {GSA_TESTCASE_083, 3, (uint8_t *)"dummy",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for param type bouquet ID*/
/* 83 */    {GSA_TESTCASE_084, 3, (uint8_t *)"cifta",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* search retrieval for previous page when on first page */
/* 84 */    {GSA_TESTCASE_085, 3, (uint8_t *)"cifta",   GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}, 

            /* search from frist pg to last pg and from last pg to first pg */
/* 85 */    {GSA_TESTCASE_086, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for result count more than 100 */
/* 86 */    {GSA_TESTCASE_087, 3, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* search operation for group content */
/* 87 */    {GSA_TESTCASE_088, 4, (uint8_t *)"dummy",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for language as french */
/* 88 */    {GSA_TESTCASE_089, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* Search operation for language as france */
/* 89 */    {GSA_TESTCASE_090, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},

            /* API testcases*/
/* 90 */    {GSA_TESTCASE_091, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},
/* 91 */    {GSA_TESTCASE_092, 3, (uint8_t *)"cifta",       TEST_GSA_DUMMY_VALUE,       TEST_GSA_DUMMY_VALUE, TEST_GSA_DUMMY_VALUE},
/* 92 */    {GSA_TESTCASE_093, 3, (uint8_t *)"cifta",       TEST_GSA_DUMMY_VALUE,       TEST_GSA_DUMMY_VALUE, TEST_GSA_DUMMY_VALUE},    
/* 93 */    {GSA_TESTCASE_094, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS}, 
/* 94 */    {GSA_TESTCASE_095, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},
/* 95 */    {GSA_TESTCASE_096, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, TEST_GSA_DUMMY_VALUE, GSA_SEARCH_CLOSE_SUCCESS},
/* 96 */    {GSA_TESTCASE_097, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* dummy testcase */ 
/* 97 */    {GSA_TESTCASE_098, 3, (uint8_t *)"cifta",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* dummy testcase */ 
/* 98 */    {GSA_TESTCASE_099, 3, (uint8_t *)"CIFTA",       GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}     /* dummy testcase */ 


};

/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_GSA_SetSearchParamsFor5B(uint16_t indx,
                                        ULONG testcase_id, 
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForEventTitles(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForEventSynopsis(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForEvtTitleAndSynopsis(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForKeyword(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForCredit(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForMultiSearch1(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForMultiSearch2(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForLessTimeOutValues(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForZeroResltCt(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForZeroRetrieveReslt(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForGenreSubGenre(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForMaxParentalRating(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForMinParentalRating(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForNegMaxParentalRating(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForNegMinParentalRating(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForAllStrFields(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForEntitlementInfo(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle,
                                        SYSTEMSTRING_Handle entitlement_handle);
static STATUS Test_GSA_SetSearchParamsForClassificationID(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForMaxMinYearofRelease(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForMaxYearofRelease( 
                                        uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,  
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForMinYearofRelease( 
                                        uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,  
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForCatup(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForStarRatingMin(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForStarRatingMax(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForPriceFree(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,  
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForPricePay(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,  
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForBroadcasterName(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle,
                                        SYSTEMSTRING_Handle broadcaster_handle);
static STATUS Test_GSA_SetSearchParamsForProdLocation(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle,
                                        SYSTEMSTRING_Handle prod_loc_handle);
static STATUS Test_GSA_SetSearchParamsForClientIdAndOfferId(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle,
                                        SYSTEMSTRING_Handle client_id_handle);
static STATUS Test_GSA_SetSearchParamsForSDEventFlag(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForHDEventFlag(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsFor3DEventFlag(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForAudioFormatStereoFlag(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForAudioFormatMultiChannelFlag(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForAdultFlag(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForRecordedEventsFlag(
                                        uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForBouquetId(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForRsltCtMorThn100(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchParamsForGroupContents(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle,
                                        GSA_SYSTEM_LOCATOR locator_handle);
static STATUS Test_GSA_SetSearchStringLangAsFrench(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_SetSearchStringLangAsFrance(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle);
static STATUS Test_GSA_CloseAndDestroyHandlesFor5b(uint16_t indx,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        SYSTEMSTRING_Handle reg_handle,
                                        GSA_OPERATION_HANDLE search_handle,
                                        GSA_PARAMETER_BAG param_bag_handle);

/* STATIC FUNCTION IMPLEMENTATIONS */

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsFor5B
 *
 * Description   : configure the search and autocomplete paramters to perfrom 
 *                 search and autocomplete operation with indx.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        :  STATUS, OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsFor5B(uint16_t indx,
                                ULONG testcase_id, 
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsFor5B", 
        "[indx]:[%u] [TC_id]:[%u] [source]:[0x%x], sys_str_handle:[0x%x]--Entry",
        indx, testcase_id, source, sys_str_handle));

    /* title - search */
    if((testcase_id >= GSA_TESTCASE_001) && (testcase_id <= GSA_TESTCASE_015))
    {
        status = Test_GSA_SetSearchParamsForEventTitles(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
    }

    /* synopsis - search */
    if((testcase_id >= GSA_TESTCASE_016) && (testcase_id <= GSA_TESTCASE_030))
    {
        status = Test_GSA_SetSearchParamsForEventSynopsis(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
    }

    /* title & synopsis - search */
    if((testcase_id >= GSA_TESTCASE_031) && (testcase_id <= GSA_TESTCASE_045))
    {
        status = Test_GSA_SetSearchParamsForEvtTitleAndSynopsis(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
    }
        
    switch(testcase_id)
    {
        /* keyword search */
        case GSA_TESTCASE_046:
        {
            status = Test_GSA_SetSearchParamsForKeyword(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);            
        }
        break;

        /* credit search */
        case GSA_TESTCASE_047:
        {
            status = Test_GSA_SetSearchParamsForCredit(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);            
        }
        break;

        case GSA_TESTCASE_050:
        {
            status = Test_GSA_SetSearchParamsForLessTimeOutValues(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
        }
        break;

        case GSA_TESTCASE_051:
        {
            status = Test_GSA_SetSearchParamsForZeroResltCt(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
        }
        break;

        case GSA_TESTCASE_052:
        {
            status = Test_GSA_SetSearchParamsForZeroRetrieveReslt(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
}
        break;

        case GSA_TESTCASE_053:
        {
            status = Test_GSA_SetSearchParamsForGenreSubGenre(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
        }
        break;

        case GSA_TESTCASE_054:
        {
            status = Test_GSA_SetSearchParamsForEventTitles(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
        }
        break;

        case GSA_TESTCASE_055:
        {
            status = Test_GSA_SetSearchParamsForMaxParentalRating(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
}
        break;

        case GSA_TESTCASE_056:
        {
            status = Test_GSA_SetSearchParamsForMinParentalRating(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
        }
        break;

        case GSA_TESTCASE_057:
        {
            status = Test_GSA_SetSearchParamsForNegMaxParentalRating(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
        }
        break;

        case GSA_TESTCASE_058:
        {
            status = Test_GSA_SetSearchParamsForNegMinParentalRating(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
        }
        break;

        case GSA_TESTCASE_059:
        case GSA_TESTCASE_062:
        case GSA_TESTCASE_063:
        {
            status = Test_GSA_SetSearchParamsForAllStrFields(indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);        
        }
        break;

        case GSA_TESTCASE_064:  
        {
            /* different function used to set params */
        }
        break;

        case GSA_TESTCASE_060:
        case GSA_TESTCASE_061:
        {
            status = Test_GSA_SetSearchParamsForEventTitles(
                                                        indx,
                                                        testcase_id, 
                                                        source,
                                                        sys_str_handle,
                                                        search_cfg,
                                                        param_bag,
                                                        reg_handle);
        }
        break;

        case GSA_TESTCASE_068:
        {
            status = Test_GSA_SetSearchParamsForStarRatingMin(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_069:
        {
            status = Test_GSA_SetSearchParamsForStarRatingMax(indx,
                                                          testcase_id, 
                                                          source,
                                                          sys_str_handle,
                                                          search_cfg,
                                                          param_bag,
                                                          reg_handle);
        }
        break;

        case GSA_TESTCASE_070:
        {
            status = Test_GSA_SetSearchParamsForPriceFree(indx,
                                                          testcase_id, 
                                                          source,
                                                          sys_str_handle,
                                                          search_cfg,
                                                          param_bag,
                                                          reg_handle);
        }
        break;

        case GSA_TESTCASE_071:
        {

            status = Test_GSA_SetSearchParamsForPricePay(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_072:
        case GSA_TESTCASE_073:
        case GSA_TESTCASE_074:  
        {
            /* different function used to set params */
        }
        break;

        case GSA_TESTCASE_075:
        {
            status = Test_GSA_SetSearchParamsForSDEventFlag(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_076:
        {
            status = Test_GSA_SetSearchParamsForHDEventFlag(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_077:
        {
            status = Test_GSA_SetSearchParamsFor3DEventFlag(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;      

        case GSA_TESTCASE_078:
        {
            status = Test_GSA_SetSearchParamsForAudioFormatStereoFlag(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_079:
        {
            status = Test_GSA_SetSearchParamsForAudioFormatMultiChannelFlag(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_080:
        {
            status = Test_GSA_SetSearchParamsForAdultFlag(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_081:
        {
            status = Test_GSA_SetSearchParamsForMaxYearofRelease(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_082:
        {
            status = Test_GSA_SetSearchParamsForMinYearofRelease(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_083:
        {
            status = Test_GSA_SetSearchParamsForRecordedEventsFlag(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_084:
        {
            status = Test_GSA_SetSearchParamsForBouquetId(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_085:
        case GSA_TESTCASE_086:
        {
            status = Test_GSA_SetSearchParamsForEventTitles(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        case GSA_TESTCASE_087:
        {
            status = Test_GSA_SetSearchParamsForRsltCtMorThn100(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;  

        case GSA_TESTCASE_088:
        {   
            /* different function used to set params */
        }
        break;

        case GSA_TESTCASE_089:
        {
            status = Test_GSA_SetSearchStringLangAsFrench(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;  

        case GSA_TESTCASE_090:
        {
            status = Test_GSA_SetSearchStringLangAsFrance(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;
        
        case GSA_TESTCASE_091:
        case GSA_TESTCASE_092:
        case GSA_TESTCASE_093:
        case GSA_TESTCASE_094:
        case GSA_TESTCASE_095:
        case GSA_TESTCASE_096:
        {
            status = Test_GSA_SetSearchParamsForEventTitles(indx,
                                                         testcase_id, 
                                                         source,
                                                         sys_str_handle,
                                                         search_cfg,
                                                         param_bag,
                                                         reg_handle);
        }
        break;

        /* dummy testcases */
        case GSA_TESTCASE_097:
        case GSA_TESTCASE_098:
        case GSA_TESTCASE_099:  
        {
            status = Test_GSA_SetSearchParamsForEventTitles(indx,
                                                         testcase_id, 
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
                "Test_GSA_SetSearchParamsFor5B", "<<<<< default case >>>>>"));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsFor5B", 
        "[indx]:[%u] [TC_id]:[%u] [source]:[0x%x] status:[%u]--Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForEventTitles
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for event title.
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
 static STATUS Test_GSA_SetSearchParamsForEventTitles(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForEventTitles", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] --Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        if(testcase_id == GSA_TESTCASE_001)
        {
            search_cfg->time_out_limit                 = TEST_GSA_TIME_OUT_LIMIT_FIRST_TC;
        }
        else
        {
            search_cfg->time_out_limit                  = TEST_GSA_TIME_OUT_LIMIT;
        }
            
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/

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
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForEventTitles", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForEventTitles", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForEventSynopsis
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for event synopsis.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForEventSynopsis(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForEventSynopsis", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_SYNOPSIS;
        search_cfg->is_collapse_disabled                = false;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/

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
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForEventSynopsis", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForEventSynopsis", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForEvtTitleAndSynopsis
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for both event Title & synopsis.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForEvtTitleAndSynopsis(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForEvtTitleAndSynopsis", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
        //search_cfg->sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_DESCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 30;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = (GSA_SEARCH_STRING_FIELD_RESULT_NAME | GSA_SEARCH_STRING_FIELD_SYNOPSIS);
        search_cfg->is_collapse_disabled                = false;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
            
        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = source;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                     = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[1].sources                  = source;
        param_bag[1].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity                 = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value           = TEST_GSA_CATALOUGE_ID;
        
        param_bag[2].type                     = GSA_PARAM_TYPE_REGION_ID;
        param_bag[2].sources                  = source;
        param_bag[2].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity                 = GSA_PARAMETER_VALID;
        param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[2].data.string_data.string.system_string = reg_handle;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForEvtTitleAndSynopsis", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForEvtTitleAndSynopsis", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForKeyword
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for keyword.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForKeyword(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForKeyword", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_STAR_RATING;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
        search_cfg->sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_RELEVANCY;
        search_cfg->sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 2;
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
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_KEYWORD;
        search_cfg->is_collapse_disabled                = false;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
            
        param_bag[0].type                    = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                 = source;
        param_bag[0].operator                = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData    = search_cfg;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);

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
            "Test_GSA_SetSearchParamsForKeyword", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForKeyword", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForCredit
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for credit.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForCredit(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForCredit", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_ARTIST_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
        search_cfg->sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_YEAR_OF_RELEASE;
        search_cfg->sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.criteria[2].field_type = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        search_cfg->sort_criteria.criteria[2].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 3;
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
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_CREDIT;
        search_cfg->is_collapse_disabled                = false;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
            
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
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForCredit", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForCredit", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForMultiSearch1
 *
 * Description   : configure the search paramters to perfrom multi search 
 *                 operation here first cfg param are set for event title.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForMultiSearch1(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMultiSearch1", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] --Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = (100 * 1);
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
            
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
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForMultiSearch1", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMultiSearch1", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] source:[0x%x] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForMultiSearch2
 *
 * Description   : configure the search paramters to perfrom multi search 
 *                 operation here second cfg param are set for event title.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForMultiSearch2(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMultiSearch2", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] --Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
            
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
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForMultiSearch2", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMultiSearch2", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] source:[0x%x] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForLessTimeOutValues
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for event title with less timeout value set.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForLessTimeOutValues(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForLessTimeOutValues", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_LESS_TIME_OUT; /* for less time out test case */
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
        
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
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForLessTimeOutValues", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForLessTimeOutValues", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForZeroResltCt
 *
 * Description   : configure the search paramters to perfrom search operation
 *                 for event title with zero result count.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForZeroResltCt(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForZeroResltCt", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 0; /* for zero result count */
        search_cfg->partial_threshold                   = 0;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
        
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
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForZeroResltCt", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForZeroResltCt", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForZeroRetrieveReslt
 *
 * Description   : configure the search paramters to perfrom search operation
 *                 for event title with zero retrieve result.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForZeroRetrieveReslt(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForZeroRetrieveReslt", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
        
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
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForZeroRetrieveReslt", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForZeroRetrieveReslt", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForGenreSubGenre
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for genre and sub genre.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForGenreSubGenre(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForGenreSubGenre", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
        //search_cfg->sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_VIDEO_TYPE;
        //search_cfg->sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[2].field_type = GSA_RESULT_SORT_FIELD_RELEVANCY;
        //search_cfg->sort_criteria.criteria[2].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[3].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        //search_cfg->sort_criteria.criteria[3].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[4].field_type = GSA_RESULT_SORT_FIELD_ARTIST_NAME;
        //search_cfg->sort_criteria.criteria[4].order_type = GSA_SORT_ORDER_ASCENDING;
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
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
            
        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_GENRE;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = 1;

        param_bag[2].type                   = GSA_PARAM_TYPE_SUB_GENRE;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = 1;

        param_bag[3].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[4].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[4].sources                = source;
        param_bag[4].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[4].validity               = GSA_PARAMETER_VALID;
        param_bag[4].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[4].data.string_data.string.system_string = reg_handle;                        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForGenreSubGenre", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForGenreSubGenre",
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForMaxParentalRating
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for max parental rating.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 *
 * 
 * Return        :  OK - on success
 *                  NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForMaxParentalRating(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMaxParentalRating", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
        //search_cfg->sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
        //search_cfg->sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[2].field_type = GSA_RESULT_SORT_FIELD_RELEVANCY;
        //search_cfg->sort_criteria.criteria[2].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[3].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        //search_cfg->sort_criteria.criteria[3].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[4].field_type = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        //search_cfg->sort_criteria.criteria[4].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 10;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT; /* time should be in msec */
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
        

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);
    
        param_bag[1].type                   = GSA_PARAM_TYPE_PARENTAL_RATING_MAX;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = 15;

        param_bag[2].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[3].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = reg_handle;                                
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForMaxParentalRating", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMaxParentalRating", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForMinParentalRating
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for min parental rating.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForMinParentalRating(uint16_t indx,
                                        ULONG testcase_id,
                                        uint32_t source,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                        SYSTEMSTRING_Handle reg_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMinParentalRating", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_VIDEO_TYPE;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
        //search_cfg->sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
        //search_cfg->sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[2].field_type = GSA_RESULT_SORT_FIELD_RELEVANCY;
        //search_cfg->sort_criteria.criteria[2].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[3].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        //search_cfg->sort_criteria.criteria[3].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[4].field_type = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        //search_cfg->sort_criteria.criteria[4].order_type = GSA_SORT_ORDER_ASCENDING;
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
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_PARENTAL_RATING_MIN;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = 0;

        param_bag[2].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[3].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = reg_handle;                                        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForMinParentalRating", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMinParentalRating", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForNegMaxParentalRating
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for max  parental rating 500.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForNegMaxParentalRating(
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
        "Test_GSA_SetSearchParamsForNegMaxParentalRating", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
        //search_cfg->sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_VIDEO_TYPE;
        //search_cfg->sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[2].field_type = GSA_RESULT_SORT_FIELD_RELEVANCY;
        //search_cfg->sort_criteria.criteria[2].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[3].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
        //search_cfg->sort_criteria.criteria[3].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[4].field_type = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        //search_cfg->sort_criteria.criteria[4].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 25;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);
    
        param_bag[1].type                   = GSA_PARAM_TYPE_PARENTAL_RATING_MAX;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = 500;

        param_bag[2].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[3].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = reg_handle;                                                
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForNegMaxParentalRating", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForNegMaxParentalRating", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForNegMinParentalRating
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for max and min parental rating.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForNegMinParentalRating(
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
        "Test_GSA_SetSearchParamsForNegMinParentalRating", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
        //search_cfg->sort_criteria.criteria[1].field_type = GSA_RESULT_SORT_FIELD_VIDEO_TYPE;
        //search_cfg->sort_criteria.criteria[1].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[2].field_type = GSA_RESULT_SORT_FIELD_RELEVANCY;
        //search_cfg->sort_criteria.criteria[2].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[3].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
        //search_cfg->sort_criteria.criteria[3].order_type = GSA_SORT_ORDER_ASCENDING;
        //search_cfg->sort_criteria.criteria[4].field_type = GSA_RESULT_SORT_FIELD_RESULT_SOURCE;
        //search_cfg->sort_criteria.criteria[4].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 25;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);
    
        param_bag[1].type                   = GSA_PARAM_TYPE_PARENTAL_RATING_MIN;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = 500;

        param_bag[2].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[3].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = reg_handle;                                                
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForNegMinParentalRating", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForNegMinParentalRating", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForAllStrFields
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for all string fields.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForAllStrFields(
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
        "Test_GSA_SetSearchParamsForAllStrFields", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT; 
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = true;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/
            
        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_SUB_GENRE;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = 0;

        param_bag[2].type                   = GSA_PARAM_TYPE_PARENTAL_RATING_MIN;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = 0;

        param_bag[3].type                   = GSA_PARAM_TYPE_PARENTAL_RATING_MAX;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value         = 15;

        param_bag[4].type                   = GSA_PARAM_TYPE_CRITERIA_FLAG;
        param_bag[4].sources                = source;
        param_bag[4].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[4].validity               = GSA_PARAMETER_VALID;
        param_bag[4].data.int_value         = GSA_SEARCH_CRITERIA_FLAG_SD_EVENT;

        param_bag[5].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[5].sources                = source;
        param_bag[5].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[5].validity               = GSA_PARAMETER_VALID;
        param_bag[5].data.int_value         = TEST_GSA_CATALOUGE_ID;
        
        param_bag[6].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[6].sources                = source;
        param_bag[6].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[6].validity               = GSA_PARAMETER_VALID;
        param_bag[6].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[6].data.string_data.string.system_string = reg_handle;        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForAllStrFields", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForAllStrFields", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForEntitlementInfo
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on different filter types
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle,
 *                 [in]SYSTEMSTRING_Handle entitlement_handle,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForEntitlementInfo(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,                                
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle entitlement_handle)
{
    STATUS status = OK;

 DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForEntitlementInfo", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
            search_cfg->is_collapse_disabled                = true;        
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

            param_bag[3].type                   = GSA_PARAM_TYPE_ENTITLEMENT_INFO;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            param_bag[3].data.string_data.string.system_string = entitlement_handle;                    
        }    
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForEntitlementInfo", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForEntitlementInfo", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForClassificationID
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for max and min parental rating.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle

 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForClassificationID(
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
        "Test_GSA_SetSearchParamsForClassificationID", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT; 
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = true;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);
    
        param_bag[1].type                   = GSA_PARAM_TYPE_CLASSIFICATION_ID;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_CLASSIFICATION_ID;

        param_bag[2].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = TEST_GSA_CATALOUGE_ID;

        param_bag[3].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = reg_handle;        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForClassificationID", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForClassificationID", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForMaxMinYearofRelease
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for max and min parental rating.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForMaxMinYearofRelease(  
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
        "Test_GSA_SetSearchParamsForMaxMinYearofRelease", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = true;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/


        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_YEAR_OF_RELEASE_MAX;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_YEAR_OF_RELEASE_MAX;

        param_bag[2].type                   = GSA_PARAM_TYPE_YEAR_OF_RELEASE_MIN;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = TEST_GSA_YEAR_OF_RELEASE_MIN;

        param_bag[3].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value         = TEST_GSA_CATALOUGE_ID;

        param_bag[4].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[4].sources                = source;
        param_bag[4].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[4].validity               = GSA_PARAMETER_VALID;
        param_bag[4].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[4].data.string_data.string.system_string = reg_handle;                
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForMaxMinYearofRelease", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMaxMinYearofRelease", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForMinYearofRelease
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for  min year of release.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForMinYearofRelease( 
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
        "Test_GSA_SetSearchParamsForMinYearofRelease", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = true;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/


        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_YEAR_OF_RELEASE_MIN;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_YEAR_OF_RELEASE_MIN;

        param_bag[2].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = TEST_GSA_CATALOUGE_ID;

        param_bag[3].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = reg_handle;                
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForMinYearofRelease", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMinYearofRelease", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForMaxYearofRelease
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for max year of release.
 *
  * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForMaxYearofRelease( 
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
        "Test_GSA_SetSearchParamsForMaxYearofRelease", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = true;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/


        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_YEAR_OF_RELEASE_MAX;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = TEST_GSA_YEAR_OF_RELEASE_MAX;

        param_bag[2].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = TEST_GSA_CATALOUGE_ID;

        param_bag[3].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = reg_handle;                
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForMaxYearofRelease", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForMaxYearofRelease", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}



/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForCatup
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for catch up events
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForCatup(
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
        "Test_GSA_SetSearchParamsForCatup", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = true;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = source;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type                   = GSA_PARAM_TYPE_CRITERIA_FLAG;
        param_bag[1].sources                = source;
        param_bag[1].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity               = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value         = GSA_SEARCH_CRITERIA_FLAG_CATCHUP_TV_CONTENT;

        param_bag[2].type                   = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[2].sources                = source;
        param_bag[2].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity               = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value         = TEST_GSA_CATALOUGE_ID;

        param_bag[3].type                   = GSA_PARAM_TYPE_REGION_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = reg_handle;                        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForCatup", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForCatup", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForStarRatingMin
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on different min star rating
 *
  * Param         : [in]uint16_t indx,
 *                  [in]ULONG testcase_id,
 *                  [in]uint32_t source,
 *                  [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                  [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                  [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                  [in]SYSTEMSTRING_Handle reg_handle 
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForStarRatingMin(  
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
        "Test_GSA_SetSearchParamsForStarRatingMin", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source)); 

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
            search_cfg->is_collapse_disabled                = true;        
            search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
            /*search_cfg->search_type*/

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

            param_bag[3].type                   = GSA_PARAM_TYPE_STAR_RATING_MIN;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value         = TEST_GSA_STAR_RATING_MIN;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForStarRatingMin", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForStarRatingMin", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForStarRatingMax
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on different  max star rating
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForStarRatingMax(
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
        "Test_GSA_SetSearchParamsForStarRatingMax", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));  

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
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

            param_bag[3].type                   = GSA_PARAM_TYPE_STAR_RATING_MAX;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value         = TEST_GSA_STAR_RATING_MAX;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForStarRatingMax", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForStarRatingMax", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForPriceFree
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on different price free
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForPriceFree(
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
        "Test_GSA_SetSearchParamsForPriceFree", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));   

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
            search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
            /*search_cfg->search_type*/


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

            param_bag[3].type                   = GSA_PARAM_TYPE_PRICE_MIN;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value         = TEST_GSA_PRICE_MIN;                 
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForPriceFree", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForPriceFree", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForPricePay
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on different price pay
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForPricePay( 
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
        "Test_GSA_SetSearchParamsForPricePay", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));  

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
            search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
            /*search_cfg->search_type*/


            param_bag[0].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
            param_bag[0].sources                    = source;
            param_bag[0].operator                   = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[0].validity                   = GSA_PARAMETER_VALID;
            param_bag[0].data.aggr_data.pData       = search_cfg;
            param_bag[0].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);
        
            param_bag[1].type                       = GSA_PARAM_TYPE_CATALOGUE_ID;
            param_bag[1].sources                    = source;
            param_bag[1].operator                   = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[1].validity                   = GSA_PARAMETER_VALID;
            param_bag[1].data.int_value             = 24802;
            
            param_bag[2].type                       = GSA_PARAM_TYPE_REGION_ID;
            param_bag[2].sources                    = source;
            param_bag[2].operator                   = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[2].validity                   = GSA_PARAMETER_VALID;
            param_bag[2].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
            param_bag[2].data.string_data.string.system_string = reg_handle;    

            param_bag[3].type                       = GSA_PARAM_TYPE_PRICE_MAX;
            param_bag[3].sources                    = source;
            param_bag[3].operator                   = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity                   = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value             = TEST_GSA_PRICE_MAX;             
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForPricePay", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForPricePay", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}
/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForBroadcasterName
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on broadcaster name
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle,
 *                 [in]SYSTEMSTRING_Handle broadcaster_handle,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForBroadcasterName(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,  
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle broadcaster_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForBroadcasterName", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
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

            param_bag[3].type                   = GSA_PARAM_TYPE_BROADCASTER;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            param_bag[3].data.string_data.string.system_string = broadcaster_handle;                    
        }    
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForBroadcasterName", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForBroadcasterName", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForProdLocation
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on production location
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle   
 *                 [in]SYSTEMSTRING_Handle prod_loc_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SetSearchParamsForProdLocation(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,  
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle prod_loc_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForProdLocation", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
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

            param_bag[3].type                   = GSA_PARAM_TYPE_PRODUCTION_LOCATION;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            param_bag[3].data.string_data.string.system_string = prod_loc_handle;                             
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForProdLocation", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForProdLocation", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForClientIdAndOfferId
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on client id and offer id
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle,
 *                 [in]SYSTEMSTRING_Handle broadcaster_handle,
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchParamsForClientIdAndOfferId(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,  
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                SYSTEMSTRING_Handle client_id_handle)
{
    STATUS status = OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForClientIdAndOfferId", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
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

            param_bag[3].type                   = GSA_PARAM_TYPE_CLIENT_ID;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            param_bag[3].data.string_data.string.system_string = client_id_handle; 

            param_bag[4].type                   = GSA_PARAM_TYPE_OFFER_ID;
            param_bag[4].sources                = source;
            param_bag[4].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[4].validity               = GSA_PARAMETER_VALID;
            param_bag[4].data.int_value         = TEST_GSA_OFFER_ID;
        }    
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForClientId", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForClientId", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForSDEventFlag
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on SD event flag
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchParamsForSDEventFlag(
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
        "Test_GSA_SetSearchParamsForSDEventFlag", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));  

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
            search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
            /*search_cfg->search_type*/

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
 
            param_bag[3].type                   = GSA_PARAM_TYPE_CRITERIA_FLAG;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value         = GSA_SEARCH_CRITERIA_FLAG_SD_EVENT;                    
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForSDEventFlag", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForSDEventFlag", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForHDEventFlag
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on HD event flag
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/ 
static STATUS Test_GSA_SetSearchParamsForHDEventFlag(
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
        "Test_GSA_SetSearchParamsForGenreSubGenre", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));  

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
            search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
            /*search_cfg->search_type*/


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
 
            param_bag[3].type                   = GSA_PARAM_TYPE_CRITERIA_FLAG;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value         = GSA_SEARCH_CRITERIA_FLAG_HD_EVENT;                    
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForHDEventFlag", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForHDEventFlag", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsFor3DEventFlag
 *
 * Description   configure the search paramters to perfrom 
 *                 search on 3D event flag
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchParamsFor3DEventFlag(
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
        "Test_GSA_SetSearchParamsFor3DEventFlag", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));   

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
            search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
            /*search_cfg->search_type*/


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

            param_bag[3].type                   = GSA_PARAM_TYPE_CRITERIA_FLAG;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value         = GSA_SEARCH_CRITERIA_FLAG_3D_EVENT;                
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsFor3DEventFlag", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsFor3DEventFlag", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForAudioFormatFlag
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on audio format stereo flag
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchParamsForAudioFormatStereoFlag(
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
        "Test_GSA_SetSearchParamsForAudioFormatStereoFlag", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));  

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
            search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
            /*search_cfg->search_type*/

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

            param_bag[3].type                   = GSA_PARAM_TYPE_CRITERIA_FLAG;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value         = GSA_SEARCH_CRITERIA_FLAG_AUDIO_FORMAT_STEREO;                
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForAudioFormatStereoFlag", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForAudioFormatStereoFlag", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForAudioFormatMultiChannelFlag
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on audio format multiple channel flag
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchParamsForAudioFormatMultiChannelFlag(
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
        "Test_GSA_SetSearchParamsForAudioFormatMultiChannelFlag", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));  

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
            search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
            /*search_cfg->search_type*/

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

            param_bag[3].type                   = GSA_PARAM_TYPE_CRITERIA_FLAG;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value         = GSA_SEARCH_CRITERIA_FLAG_AUDIO_FORMAT_MULTI_CHANNEL;               
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForAudioFormatMultiChannelFlag", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForAudioFormatMultiChannelFlag", 
       "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForAdultFlag
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on adult flag
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchParamsForAdultFlag(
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
        "Test_GSA_SetSearchParamsForAdultFlag", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source)); 

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
            search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
            /*search_cfg->search_type*/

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
            
            param_bag[3].type                   = GSA_PARAM_TYPE_CRITERIA_FLAG;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value         = GSA_SEARCH_CRITERIA_FLAG_ADULT;                
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForAdultFlag", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForAdultFlag", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForRecordedEventsFlag
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on recorded event flag
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchParamsForRecordedEventsFlag(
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
        "Test_GSA_SetSearchParamsForRecordedEventsFlag", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));  

        if((search_cfg != NULL) && (param_bag != NULL))
        {
            /* set the parameters to param bag */
            search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
            search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;    
            search_cfg->sort_criteria.num_sort_criterion    = 1;
            search_cfg->source_list.num_sources             = 4;
            search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
            search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
            search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
            search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
            
            search_cfg->max_results_req                     = 15;
            search_cfg->partial_threshold                   = 5;
            search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
            /*search_cfg->search_lang*/
            /*search_cfg->char_encoding*/
            search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
            search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
            search_cfg->is_collapse_disabled                = true;        
            search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
            /*search_cfg->search_type*/;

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

            param_bag[3].type                   = GSA_PARAM_TYPE_CRITERIA_FLAG;
            param_bag[3].sources                = source;
            param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[3].validity               = GSA_PARAMETER_VALID;
            param_bag[3].data.int_value         = GSA_SEARCH_CRITERIA_FLAG_RECORDED;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSA_SetSearchParamsForRecordedEventsFlag", 
                "<<<<< invalid params for param_bag >>>>>"));

            status = NOT_OK;
        }    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForRecordedEventsFlag", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForBouquetId
 *
 * Description   : configure the search paramters to perfrom 
 *                 search on bouquet ID
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchParamsForBouquetId(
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
        "Test_GSA_SetSearchParamsForBouquetId", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));
    

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;    
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->is_collapse_disabled                = true;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/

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

        param_bag[3].type                   = GSA_PARAM_TYPE_BOUQUET_ID;
        param_bag[3].sources                = source;
        param_bag[3].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity               = GSA_PARAMETER_VALID;
        param_bag[3].data.int_value         = TEST_GSA_BOUQUET_ID;
            /* For a time being, Bouquet ID is hardcoded. API to be used later to fetch bouquet ID from the SC */                        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForBouquetId", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForBouquetId", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForRsltCtMorThn100
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for maximum result count 125 
 *                 and partial threshold 20
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchParamsForRsltCtMorThn100(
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
        "Test_GSA_SetSearchParamsForRsltCtMorThn100", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));
   
    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 50;
        search_cfg->partial_threshold                   = 20;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT_FOR_RSLT_CT_GRT_THN_100;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->is_collapse_disabled                = true;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/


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
        param_bag[1].data.int_value         = TEST_GSA_CATALOUGE_ID;;
        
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
            "Test_GSA_SetSearchParamsForRsltCtMorThn100", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForRsltCtMorThn100", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SetSearchParamsForGroupContents
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for group contents
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *                 [in]GSA_SYSTEM_LOCATOR locator_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/


static STATUS Test_GSA_SetSearchParamsForGroupContents(
                                uint16_t indx,
                                ULONG testcase_id,
                                uint32_t source,  
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle,
                                GSA_SYSTEM_LOCATOR locator_handle) 
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForGroupContents", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->is_collapse_disabled                = false;       
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        /*search_cfg->search_type*/

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = (source | GSA_SEARCH_SOURCE_GROUP);
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
  
        param_bag[1].type           = GSA_PARAM_TYPE_CONTENT_GROUP_ID;
        param_bag[1].sources        = (source | GSA_SEARCH_SOURCE_GROUP);
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        param_bag[1].data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        param_bag[1].data.aggr_data.pData = &locator_handle;

        param_bag[2].type           = GSA_PARAM_TYPE_CATALOGUE_ID;
        param_bag[2].sources        = (source | GSA_SEARCH_SOURCE_GROUP);  
        param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity       = GSA_PARAMETER_VALID;
        param_bag[2].data.int_value = TEST_GSA_CATALOUGE_ID;

        param_bag[3].type           = GSA_PARAM_TYPE_REGION_ID;
        param_bag[3].sources        = (source | GSA_SEARCH_SOURCE_GROUP);  
        param_bag[3].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[3].validity       = GSA_PARAMETER_VALID;
        param_bag[3].data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;  
        param_bag[3].data.string_data.string.system_string = reg_handle;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchParamsForGroupContents", 
            "<<<<< invalid params for param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchParamsForGroupContents", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchStringLangAsFrench
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for language as french.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchStringLangAsFrench(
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
        "Test_GSA_SetSearchStringLangAsFrench", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));
   
    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->is_collapse_disabled                = true;        
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_FRENCH);
        /*search_cfg->search_type*/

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
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchStringLangAsFrench", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchStringLangAsFrench", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSA_SetSearchStringLangAsFrance
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for language as france.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]ULONG testcase_id,
 *                 [in]uint32_t source,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 *                 [in]SYSTEMSTRING_Handle reg_handle
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/  
static STATUS Test_GSA_SetSearchStringLangAsFrance(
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
        "Test_GSA_SetSearchStringLangAsFrance", 
        "[indx][TC_id]::[%u][%u] source:[0x%x]--Entry",
        indx, testcase_id, source));
   
    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 4;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_SI;
        search_cfg->source_list.source[1]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->source_list.source[2]               = GSA_SEARCH_SOURCE_PDL;
        search_cfg->source_list.source[3]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSA_TIME_OUT_LIMIT;
        /*search_cfg->search_lang*/
        /*search_cfg->char_encoding*/
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->is_collapse_disabled                = true; 
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_FRENCH);
        /*search_cfg->search_type*/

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
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSA_SetSearchStringLangAsFrance", 
            "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SetSearchStringLangAsFrance", 
        "[indx]:[%u] [TC_id]:[%u] source:[0x%x] status:[%u] --Exit",
        indx, testcase_id, source, status));

    return (status);
}

/* GLOBAL FUNCTION IMPLEMENTATIONS */

/******************************************************************************
 * Function Name : Test_GSA_SearchStartCallbckForMultiSearch  
 *
 * Description   : Callback function to search start api, test case validation 
 *                 flag is made true if configured status and callback status
 *                 are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE op_handle
 *                 [in] GSA_SEARCH_STATUS search_status 
 *                 [in] GSA_PARAMETER_BAG param_bag
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_GSA_SearchStartCallbckForMultiSearch(GSA_OPERATION_HANDLE op_handle,
                                            GSA_SEARCH_STATUS search_status, 
                                            GSA_PARAMETER_BAG param_bag,
                                            GSA_USER_COOKIE user_ctx)
{
    TEST_GSA_USER_CTX_DATA * testcase_user_ctx;

    param_bag = param_bag; /* PC Lint 715 */
    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SearchStartCallbckForMultiSearch", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%d], op_handle:[0x%x] --Entry",
        testcase_user_ctx->testcase_id, testcase_user_ctx->exptd_status,
        search_status, op_handle));

    switch(search_status)
    {
        case GSA_SEARCH_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", "GSA_SEARCH_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_STATUS_INITIATED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", "GSA_SEARCH_STATUS_INITIATED"));
        }
        break;

        case GSA_SEARCH_STATUS_IN_PROGRESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", 
                "GSA_SEARCH_STATUS_IN_PROGRESS"));
        }
        break;

        case GSA_SEARCH_STATUS_COMPLETE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", "GSA_SEARCH_STATUS_COMPLETE"));           
        }
        break;

        case GSA_SEARCH_STATUS_INTERRUPTED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", 
                "GSA_SEARCH_STATUS_INTERRUPTED"));
        }
        break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOPPED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", 
                "GSA_SEARCH_STATUS_TIMEOUT_STOPPED"));
        }
        break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", 
                "GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED"));
        }
        break;

        case GSA_SEARCH_STATUS_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", "GSA_SEARCH_STATUS_FAILED"));
        }
        break;

        case GSA_SEARCH_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", "GSA_SEARCH_STATUS_LAST_VALUE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", "<<<<< default case >>>>>"));
        }
        break;
    }


    if(search_status == (GSA_SEARCH_STATUS)testcase_user_ctx->exptd_status)
    {
        /* incase of multiple search terminating the first time search while in INIT  */ 
        if((GSA_SEARCH_STATUS)testcase_user_ctx->exptd_status == GSA_SEARCH_STATUS_INITIATED)  
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", 
                "<<<<< tc_id:[%u] for multi search first returning while in INITIATED >>>>>",
                testcase_user_ctx->testcase_id));
            
            g_test_gsa_search_start_flag = true;

            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_SearchStartCallbckForMultiSearch", 
                "CoreDroidSemPost called on searchstart"));
            CoreDroidSemPost();
        }

        /* incase of multiple search terminating the second time search once COMPLETE */ 
        if((GSA_SEARCH_STATUS)testcase_user_ctx->exptd_status == GSA_SEARCH_STATUS_COMPLETE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", 
                "<<<<< tc_id:[%u] for multi search second returning after COMPLETE - SUCCESSFUL >>>>>",
                testcase_user_ctx->testcase_id));

            g_test_gsa_search_start_flag = true;
            
            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_SearchStartCallbckForMultiSearch", 
                "CoreDroidSemPost called on searchstart"));
            CoreDroidSemPost();
        }
    }
    else
    {
        /* do not consider initiated and progress status */
        if( (search_status == GSA_SEARCH_STATUS_INITIATED) ||
            (search_status == GSA_SEARCH_STATUS_IN_PROGRESS)
          )
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", 
                "tc_id:[%u] notified INITIATED or IN_PROGRESS",
                testcase_user_ctx->testcase_id));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", 
                "<<<<< tc_id:[%u] search start FAILED >>>>>",
                testcase_user_ctx->testcase_id));

            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_SearchStartCallbckForMultiSearch", 
                "CoreDroidSemPost called on searchstart"));
            CoreDroidSemPost();
        }       
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_SearchStartCallbckForMultiSearch", "tc_id:[%u] --Exit",
        testcase_user_ctx->testcase_id));   
}

/******************************************************************************
 * Function Name : Test_GSA_CloseAndDestroyHandlesFor5b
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
static STATUS Test_GSA_CloseAndDestroyHandlesFor5b(uint16_t indx,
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
        "Test_GSA_CloseAndDestroyHandlesFor5b", 
        "[indx][TC_id]::[%u][%u]--Entry\nsys_str_handle:[0x%x]\nreg_handle:[0x%x]\nsearch_handle:[0x%x]\nparam_bag_handle:[0x%x]",
        indx, g_test_gsa_search_5b_input_params[indx].testcase_id,
        sys_str_handle, reg_handle, search_handle, param_bag_handle));

    /* destroy system string for sys_str_handle */
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {            
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandlesFor5b", 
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
                "Test_GSA_CloseAndDestroyHandlesFor5b", 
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
                g_test_gsa_search_5b_input_params[indx].testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandlesFor5b", "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(search_handle, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSA_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandlesFor5b", 
                "<<<<< search close FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle, gsa_status));
            status = NOT_OK;
        }
        
        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandlesFor5b", 
            "CoreDroidSemPend called on SearchClose"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
    }

    /* destroy param bag */
    if(param_bag_handle != TEST_GSA_OPERATION_INVALID_HANDLE)
    {        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandlesFor5b", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_CloseAndDestroyHandlesFor5b", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:[0x%x]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_CloseAndDestroyHandlesFor5b", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_search_5b_input_params[indx].testcase_id, status));

    return(status);
}



/******************************************************************************
 * Function Name : GSA_001_SearchWithDiffSearchStr  
 *
 * Description   : This test case to provide search operation with different 
 *                 search strings in all srcs from
 *                 g_test_gsa_search_5b_input_params.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_001_SearchWithDiffSearchStr(uint16_t indx, 
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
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
        "GSA_001_SearchWithDiffSearchStr", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_001", "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_001", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_001", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_001", "GSA_PARAMMGR_API_ParameterBagCreate, param_bag_handle:[0x%x]", 
            param_bag_handle));

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_001", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%u]", 
                status)); 

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_001", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }       

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_001", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d],", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_001", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_001", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_001", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_001", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_001", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));
        

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_001", "CoreDroidSemPend called on SearchStart"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_001", 
            "GSA_API_SearchGetResultCount called with search_handle:[0x%x]",
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_001", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_001", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_001", 
                "GSA_API_SearchRetrieveResults called with search_handle:[0x%x]",
                search_handle));        
            gsa_status = GSA_API_SearchRetrieveResults(search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_001", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle, gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_001", "CoreDroidSemPend called on SearchRetrieveResults"));   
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
                "GSA_001", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_001", "Test_GSA_CloseAndDestroyHandlesFor5b called"));       
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx, /* BB: this functino is used accross 5b, pdl3, 5c .. it can be moved to common.c file - also rename the function name */ /* SR: different close callbacks used */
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
            "GSA_001", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));       
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                        sys_str_handle,
                                                        reg_handle,
                                                        search_handle,
                                                        param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_001", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_001", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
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
            "GSA_001", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_001", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_001_SearchWithDiffSearchStr", 
        "[indx][TC_id][source]:[%u][%u][0x%x], status:[%u] --Exit", 
        indx, testcase_id, 
        source, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_046_SearchForKeywdAndCreditFields  
 *
 * Description   : This test case to provide search operation for keywords and  
 *                 credit params in DVR source only. 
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                  NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_046_SearchForKeywdAndCreditFields(uint16_t indx, 
                                            ULONG testcase_id, 
                                            uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;    
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    /*SYSTEMLANG_ISO639           language;*/
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_046_SearchForKeywdAndCreditFields", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_046", 
        "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_046", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_046", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_046", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%d]",
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_046", 
                "<<<<< Test sys str create FAILED for reg_handle >>>>>, status:[%u]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_046", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_046", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_046", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                g_test_gsa_search_5b_input_params[indx].testcase_id;

        /* incase of DVR source keyword and credit are not supported */
        if(source == GSA_SEARCH_SOURCE_DVR)
        {
            g_test_gsa_tc_user_ctx.exptd_status = GSA_SEARCH_STATUS_FAILED;
        }
        else
        {
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;
        }

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_046", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_046", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_046", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));
    
        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_046", "CoreDroidSemPend called on SearchStart"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_046", 
            "GSA_API_SearchGetResultCount called called with search_handle:[0x%x]",
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_046", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_046", "search get result count, result_count:[%u]", 
            result_count));

        /* incase of DVR source keyword and credit are not supported */
        if(source == GSA_SEARCH_SOURCE_DVR)
        {
            /* In this test case even though the result count is zero, purposefully
             * GSA_API_SearchRetrieveResults() api is called
             */
             
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    g_test_gsa_search_5b_input_params[indx].testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            /*g_test_gsa_tc_user_ctx.language = language;*/

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_046", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(search_handle, 
                            5,
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status == GSA_API_STATUS_ILLEGAL_OPERATION)   
            {
                /* since param string_field are set to keyword and credit 
                 * for DVR src only and DVR src does'nt support for keyword and 
                 * credits so retrieve result api returns illegal operation
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_046", 
                    "search retrieve result api returned correct st(ILLEGAL_OPERATION), search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle, gsa_status));
                
                g_test_gsa_search_retrieve_result_flag = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_046", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle, gsa_status));
                status = NOT_OK;

                break;
            }
            
            /* no need to wait for callbck status here as api returns illegal oper */
        }
        else /* other than DVR source case */
        {
            if(result_count > 0)
            {
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                        g_test_gsa_search_5b_input_params[indx].testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                        (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsa_tc_user_ctx.received_result_count = result_count;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            
                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
                /* search retrieve results */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_046", 
                    "GSA_API_SearchRetrieveResults called with search_handle:[0x%x]",
                    search_handle));        
                gsa_status = GSA_API_SearchRetrieveResults(search_handle, 
                                result_count, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_046", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle, gsa_status));
                    status = NOT_OK;
            
                    break;
                }
            
                /* pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_046", 
                    "CoreDroidSemPend called on SearchRetrieveResults"));   
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);      
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_046", "search get result count is ZERO"));
                g_test_gsa_search_retrieve_result_flag = true;
            }
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_046", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_046", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                        sys_str_handle,
                                                        reg_handle,
                                                        search_handle,
                                                        param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_046", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_046", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_gsa_search_5b_input_params[indx].testcase_id,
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
            "GSA_046", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsa_search_5b_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_046", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsa_search_5b_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_046_SearchForKeywdAndCreditFields", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsa_search_5b_input_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_048_SearchWithOutSettingParamBag  
 *
 * Description   : This test case to provide search operation without setting 
 *                 paramneter bag. 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) perfrom search by calling GSA_API_SearchStart()
 *                   3) get search result count by calling GSA_API_SearchGetResultCount()
 *                   4) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   5) close search by calling GSA_API_SearchClose() with search handle got from step2
 *                   6) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_048_SearchWithOutSettingParamBag(uint16_t indx, 
                                            ULONG testcase_id, 
                                            uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language;
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_048_SearchWithOutSettingParamBag", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_048", 
        "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_048", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_048", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_048", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]",
                status));

            break;
        }

        /* params not set for this test case */
        
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_048", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_048", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_048", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_048", "CoreDroidSemPend called on SearchStart"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }
        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_048", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_048", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_048", "search get result count, result_count:[%u]", 
            result_count));

        /* In this test case even though the result count is zero, purposefully
         * GSA_API_SearchRetrieveResults() api is called
         */

        /* user ctx for search retrieve result */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
        g_test_gsa_tc_user_ctx.received_result_count = result_count;
        g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
        g_test_gsa_tc_user_ctx.language = language;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

        /* search retrieve results */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_048", "GSA_API_SearchRetrieveResults called"));        
        gsa_status = GSA_API_SearchRetrieveResults(search_handle, 
                        5,
                        GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                        (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_ILLEGAL_OPERATION)
        {
            /* since param are not set in param bag, retrieve result api 
             * returns illegal operation
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_048", 
                "search retrieve result api returned correct st(ILLEGAL_OPERATION), search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle, gsa_status));
            
            g_test_gsa_search_retrieve_result_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_048", 
                "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle, gsa_status));
            status = NOT_OK;

            break;
        }
        
        /* no need to wait for callbck status here as api returns illegal oper */

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_048", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                SYSTEMSTRING_NULL_HANDLE,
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
            "GSA_048", 
            "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                        sys_str_handle,
                                                        SYSTEMSTRING_NULL_HANDLE,
                                                        search_handle,
                                                        param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_048", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
        }
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_048", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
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
            "GSA_048", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_048", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_048_SearchWithOutSettingParamBag", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_049_MultipleSearchOperation  
 *
 * Description   : This test case to provide search operation for multiple search 
 *                 paramneter bag. 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set first Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom first search by calling GSA_API_SearchStart()
 *                   4) Set second Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   5) perfrom second search by calling GSA_API_SearchStart()
 *                   6) get search result count by calling GSA_API_SearchGetResultCount()
 *                   7) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   8) close search by calling GSA_API_SearchClose() with search handle got from step3 & step5
 *                   9) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_049_MultipleSearchOperation(uint16_t indx, 
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag1 = NULL;
    GSA_PARAMETER_BAG_PARAMETER *param_bag2 = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg1 = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg2 = NULL;
    GSA_OPERATION_HANDLE        search_handle1 = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_OPERATION_HANDLE        search_handle2 = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEM_STATUS               sys_status;
    SYSTEMSTRING_Handle         sys_str_handle1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         sys_str_handle2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    /*SYSTEMLANG_ISO639           language;*/
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_049_MultipleSearchOperation", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_049", "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));


    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* create system string for first search string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str, 
                                &sys_str_handle1);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< Test sys str create FAILED for first >>>>>, status:[%u]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%u]", 
                status));

            break;
        }

        /* configure the search params for first search string */
        search_cfg1 = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag1 = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg1 == NULL) || (param_bag1 == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg1][param_bag1] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg1, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag1, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForMultiSearch1(indx,
                                                        testcase_id,
                                                        source,
                                                        sys_str_handle1,
                                                        search_cfg1,
                                                        param_bag1,
                                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* create system string for second search string */
        status = Test_GSA_SysStrCreate((uint8_t*)"b", /* search string */
                                       &sys_str_handle2);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< Test sys str create FAILED for second >>>>>, status:[%u]", 
                status));

            break;
        }

        /* configure the search params for second search string */
        search_cfg2 = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag2 = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg2 == NULL) || (param_bag2 == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg2][param_bag2] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg2, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag2, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForMultiSearch2(indx,
                                                        testcase_id,
                                                        source,
                                                        sys_str_handle2,
                                                        search_cfg2,
                                                        param_bag2,
                                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set first param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "GSA_PARAMMGR_API_ParameterBagSetParameter 1 called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                            param_bag_handle,
                            param_bag1,
                            g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< search cfg param bag set FAILED for first >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* user ctx for first search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;  

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search for first str */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "GSA_API_SearchStart called for first string"));
        gsa_status = GSA_API_SearchStart(param_bag_handle,
                        &search_handle1, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbckForMultiSearch,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< search start FAILED for first >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "CoreDroidSemPend called on search start"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* user ctx for search close */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

        /* close search for first str */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "GSA_API_SearchClose called for first search"));
        gsa_status = GSA_API_SearchClose(search_handle1, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSA_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< search close FAILED for first >>>>>, search_handle1:[0x%x], gsa_status:[0x%x]", 
                search_handle1, gsa_status));
            status = NOT_OK;
        
            break;
        }
        else
        {
            /* search closed succesfully */
            search_handle1 = TEST_GSA_OPERATION_INVALID_HANDLE;
        }       

        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "CoreDroidSemPend called on search close"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

    
        /* set second param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "GSA_PARAMMGR_API_ParameterBagSetParameter 2 called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                            param_bag_handle,
                            param_bag2,
                            g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< search cfg param bag set FAILED for second >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;
        
            break;
        }

        /* user ctx for second search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                        testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = (uint32_t)GSA_SEARCH_STATUS_COMPLETE; 

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search for second str */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "GSA_API_SearchStart called for second string"));
        gsa_status = GSA_API_SearchStart(param_bag_handle,
                        &search_handle2, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbckForMultiSearch,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< search start FAILED for second >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "CoreDroidSemPend called on search start"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle2, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle2;
            /*g_test_gsa_tc_user_ctx.language = language;*/

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(search_handle2, 
                            result_count,
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_049", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle2:[0x%x], gsa_status:[0x%x]", 
                    search_handle2, gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", "CoreDroidSemPend called on SearchRetrieveResults"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy first system string */    
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle1);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< SYSTEMSTRING_Destroy failed for first >>>>>, sys_str_handle1:[0x%x], sys_status:[0x%x]",
                sys_str_handle1, sys_status));
            status = NOT_OK;
        
            break;
        }
        /* making sys str handle to NULL after destroy */
        sys_str_handle1 = SYSTEMSTRING_NULL_HANDLE;

        /* destroy second system string */    
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle2);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< SYSTEMSTRING_Destroy failed for second >>>>>, sys_str_handle2:[0x%x], sys_status:[0x%x]",
                sys_str_handle2, sys_status));
            status = NOT_OK;
        
            break;          
        }
        /* making sys str handle to NULL after destroy */
        sys_str_handle2 = SYSTEMSTRING_NULL_HANDLE;

        /* destroy system string */    
        sys_status = SYSTEMSTRING_Destroy(reg_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, reg_handle:[0x%x], sys_status:[0x%x]",
                reg_handle, sys_status));
            status = NOT_OK;
        
            break;  
        }
        /* making sys str handle to NULL after destroy */
        reg_handle = SYSTEMSTRING_NULL_HANDLE;

        /* user ctx for search close */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

        /* close search for second str */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "GSA_API_SearchClose called for second search"));
        gsa_status = GSA_API_SearchClose(search_handle2, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSA_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< search close FAILED for second >>>>>, search_handle2:[0x%x], gsa_status:[0x%x]", 
                search_handle2, gsa_status));
            status = NOT_OK;
        
            break;
        }
        else
        {
            /* search closed succesfully */
            search_handle2 = TEST_GSA_OPERATION_INVALID_HANDLE;
        }

        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "CoreDroidSemPend called on search close"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* destroy param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:[0x%x]", 
                param_bag_handle, gsa_status));
            status = NOT_OK;
        
            break;
        }
        /* making param_bag_handle to invalid after destroy */
        param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;

        
        if((g_test_gsa_search_start_flag == false) ||
           (g_test_gsa_search_retrieve_result_flag == false)||
           (g_test_gsa_search_close_flag == false))        
        {
            status = NOT_OK;
            break;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        if(search_handle1 != TEST_GSA_OPERATION_INVALID_HANDLE)
        {
            /* user ctx for search close */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_close_callbk_st;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* close search for first str */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", "GSA_API_SearchClose called for search_handle1 becoz of incorrect behaviour"));
            gsa_status = GSA_API_SearchClose(search_handle1, 
                            (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSA_SearchCloseCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_049", 
                    "<<<<< search close FAILED for first >>>>>, search_handle1:[0x%x], gsa_status:[0x%x]", 
                    search_handle1, gsa_status));
                //status = NOT_OK;
            }

            /* pend till close callback is called OR till set timeout value */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", "CoreDroidSemPend called on search close"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
        }
        
        if(search_handle2 != TEST_GSA_OPERATION_INVALID_HANDLE)
        {
            /* user ctx for search close */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_close_callbk_st;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* close search for second str */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", "GSA_API_SearchClose called for search_handle2 becoz of incorrect behaviour"));
            gsa_status = GSA_API_SearchClose(search_handle2, 
                            (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSA_SearchCloseCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_049", 
                    "<<<<< search close FAILED for second >>>>>, search_handle2:[0x%x], gsa_status:[0x%x]", 
                    search_handle2, gsa_status));
                //status = NOT_OK;
            }

            /* pend till close callback is called OR till set timeout value */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_049", "CoreDroidSemPend called on search close"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
        }
        if(sys_str_handle1 != SYSTEMSTRING_NULL_HANDLE)
        {
            sys_status = SYSTEMSTRING_Destroy(sys_str_handle1);
            sys_str_handle1 = SYSTEMSTRING_NULL_HANDLE;
        }
        if(sys_str_handle2 != SYSTEMSTRING_NULL_HANDLE)
        {
            sys_status = SYSTEMSTRING_Destroy(sys_str_handle2);
            sys_str_handle2 = SYSTEMSTRING_NULL_HANDLE;
        }
        if(reg_handle != SYSTEMSTRING_NULL_HANDLE)
        {
            sys_status = SYSTEMSTRING_Destroy(reg_handle);
            reg_handle = SYSTEMSTRING_NULL_HANDLE;
        }
        if(param_bag_handle != TEST_GSA_PARAMETER_BAG_INVALID_HANDLE)
        {
            gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;           
        }
    }

    /* free allocated memory */
    if(search_cfg1 != NULL)
    {
        APIFree(search_cfg1);
    }
    if(param_bag1 != NULL)
    {
        APIFree(param_bag1);
    }
    if(search_cfg2 != NULL)
    {
        APIFree(search_cfg2);
    }
    if(param_bag2 != NULL)
    {
        APIFree(param_bag2);
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_049", 
        "[indx][TC_id]:[%u][%u], [start-retireve-close]flags:[%d-%d-%d], status:[%u]",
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
            "GSA_049", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_049", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_049_MultipleSearchOperation", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_050_SearchWithLessTimeOutAndZeroResltCt  
 *
 * Description   : This test case to provide search operation for 
 *                 1) less timeout value set in search cfg and 
 *                 2) search for string which gives zero result count and call  
 *                 retrieve result api for results with nbElem = non zero value
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_050_SearchWithLessTimeOutAndZeroResltCt(uint16_t indx, 
                                                ULONG testcase_id, 
                                                uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    /*SYSTEMLANG_ISO639           language;*/
    GSA_USER_COOKIE             user_ctx;
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_050_SearchWithLessTimeOutAndZeroResltCt", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_050", "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));


    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_050", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%u]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_050", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_050", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_050", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_050", "CoreDroidSemPend called on SearchStart"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_050", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_050", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            /*g_test_gsa_tc_user_ctx.language = language;*/

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(search_handle, 
                            result_count,
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_050", "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle, gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", "CoreDroidSemPend called SearchRetrieveResults"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_050", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_050", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                        sys_str_handle,
                                                        reg_handle,
                                                        search_handle,
                                                        param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_050", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_050", "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u], result_count:[%u]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status,
        result_count));

    /* for GSA_050 & GSA_051 test case result_count should be zero in 
     * get result count gsa api.
     */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK) &&
        (result_count == 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_050", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_050", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_050_SearchWithLessTimeOutAndZeroResltCt", 
        "[indx][TC_id][source]:[%u][%u][0x%x], status:[%u] --Exit", 
        indx, testcase_id, 
        source, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_052_SearchWithZeroRetrieveRslt  
 *
 * Description   : This test case to provide search operation for search string 
 *                 which has result_count > then zero but retrieve result api 
 *                 called with zero result.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_052_SearchWithZeroRetrieveRslt(uint16_t indx, 
                                        ULONG testcase_id, 
                                        uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    /*SYSTEMLANG_ISO639           language;*/
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_052_SearchWithZeroRetrieveRslt", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_052", "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_052", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_052", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_052", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%u]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_052",
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_052", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_052", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "CoreDroidSemPend called on SearchStart"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_052", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "search get result count, result_count:[%u]", 
            result_count));

        /* user ctx for search retrieve result */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
        g_test_gsa_tc_user_ctx.received_result_count = result_count;
        g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
        /*g_test_gsa_tc_user_ctx.language = language;*/

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

        /* search retrieve results */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "GSA_API_SearchRetrieveResults called"));        
        gsa_status = GSA_API_SearchRetrieveResults(search_handle, 
                        0, /* should be zero as per this test case */
                        GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                        (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            /* since nbElem = 0, retrieve result api returns invalid params */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_052", 
                "search retrieve result api returned correct st(INVALID_PARAM), search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle, gsa_status));
            
            g_test_gsa_search_retrieve_result_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_052", 
                "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle, gsa_status));
            status = NOT_OK;

            break;
        }

        /* no need to wait for callbck st since retrieve result api returns invalid params status */ 

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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

        /* all API's have returned proper status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                        sys_str_handle,
                                                        reg_handle,
                                                        search_handle,
                                                        param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_052", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_052", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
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
            "GSA_052", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_052", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_052_SearchWithZeroRetrieveRslt", 
        "[indx][TC_id][source]:[%u][%u][0x%x], status:[%u] --Exit", 
        indx, testcase_id, 
        source, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_053_SearchForGenreSubGenre  
 *
 * Description   : This test case to provide search operation for genre and sub-genre 
 *                 params. 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_053_SearchForGenreSubGenre(uint16_t indx, 
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER param_bag[g_test_gsa_search_5b_input_params[indx].num_of_params];
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    /*SYSTEMLANG_ISO639           language = 0;*/
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_053_SearchForGenreSubGenre", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_053", "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_053", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_053", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* SystemStringCreate commented becoz not required for GSA_053 test case */

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_053", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        if(search_cfg == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_053", 
                "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, sizeof[search_cfg] - [%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        
        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,         
                                        sys_str_handle,
                                        search_cfg,
                                        &param_bag[0],
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_053", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_053", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_053", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_053", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_053", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_053", "CoreDroidSemPend called on SearchStart"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_053", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_053", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_053", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            /*g_test_gsa_tc_user_ctx.language = language;*/

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_053", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count,
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_053", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_053", "CoreDroidSemPend called on SearchRetrieveResults"));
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
                "GSA_053", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* SYSTEMSTRING_Destroy commented becoz not required for GSA_053 test case */

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_053", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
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
            "GSA_053", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                    SYSTEMSTRING_NULL_HANDLE,
                                                    reg_handle,
                                                    search_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_053", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
        }
    }

    /* free allocated memory */
    if(search_cfg != NULL)
    {
        APIFree(search_cfg);
    }

#if 0 /* because local array is beling used */  
    if(param_bag != NULL)
    {
        APIFree(param_bag);
    }
#endif  

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_053", "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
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
            "GSA_053", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_053", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_053_SearchForGenreSubGenre", 
        "[indx][TC_id][source]:[%u][%u][0x%x], status:[%u] --Exit", 
        indx, testcase_id, 
        source, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_054_SearchForRetrvResltLesserThnResltCount  
 *
 * Description   : This test case to provide search operation for retrieve 
 *                 result lesser then result count. 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_054_SearchForRetrvResltLesserThnResltCount(uint16_t indx, 
                                                    ULONG testcase_id, 
                                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    /*SYSTEMLANG_ISO639           language;*/
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_054_SearchForRetrvResltLesserThnResltCount", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_054", "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_054", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%u]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_054", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));            
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_054", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));            
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_054", "CoreDroidSemPend called on SearchStart"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_054", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count); /* make sure here result count should be > 1*/
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_054", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = 1; /* this value and nbElem passed to GSA_API_SearchRetrieveResults should be same */
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            /*g_test_gsa_tc_user_ctx.language = language;*/

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            1, /* this value and value passed as user_ctx to GSA_API_SearchRetrieveResults should be same */ 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_054", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", "CoreDroidSemPend called on SearchRetrieveResults"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_054", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_054", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_054", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_054", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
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
            "GSA_054", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_054", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_054_SearchForRetrvResltLesserThnResltCount", 
        "[indx][TC_id][source]:[%u][%u][0x%x], status:[%u] --Exit", 
        indx, testcase_id, 
        source, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_055_SearchForMaxAndMinParentalRatingField  
 *
 * Description   : This test case to provide search operation for parental  
 *                 rating search fields.
 *                 1) for max parental rating = 15 in all srcs
 *                 2) for min parental rating = 0 in all srcs
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_055_SearchForMaxAndMinParentalRatingField(uint16_t indx, 
                                                    ULONG testcase_id, 
                                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    /*SYSTEMLANG_ISO639           language = 0;*/
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_055_SearchForMaxAndMinParentalRatingField", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_055", "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values before running TC */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_055", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_055", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_055", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%u]", 
                status));

            break;
        }
        
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_055", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_055", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_055", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_055", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_055", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_055", "CoreDroidSemPend called on SearchStart"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_055", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_055", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_055", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_055", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_055", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_055", "CoreDroidSemPend called on SearchRetrieveResults"));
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
                "GSA_055", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_055", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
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
            "GSA_055", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_055", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%u]", 
                destroy_status));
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
        "GSA_055", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u], result_count:[%u]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status,
        result_count));
    
    /* for this test case validation, result_count > 0 is considered becoz 
     * parameter is set for max parental rating(15) and min=0 so alteast  
     * one event should be listed in retrieve result api 
     */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK) &&
        (result_count > 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_055", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_055", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_055_SearchForMaxAndMinParentalRatingField", 
        "[indx][TC_id][source]:[%u][%u][0x%x], status:[%u] --Exit", 
        indx, testcase_id, 
        source, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_057_SearchForNegMaxParentalRating  
 *
 * Description   : This test case to provide search operation with max=500  
 *                 parental rating string field(this is negative test case 
 *                 result count should be zero here) 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_057_SearchForNegMaxParentalRating(uint16_t indx, 
                                            ULONG testcase_id, 
                                            uint32_t source) 
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_057_SearchForNegMaxParentalRating", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_057", "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_057", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_057", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_057", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_057", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_057", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_057", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_057", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_057", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_057", "CoreDroidSemPend called"));
       CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

       if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_057", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_057", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_057", "search get result count, result_count:[%d]", 
            result_count));
        /* for this test case we expect search to be FAILED, so no need to call
        GSA_API_SearchRetrieveResults() api */
        /* user ctx for search retrieve result */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
        g_test_gsa_tc_user_ctx.received_result_count = result_count;
        g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
        g_test_gsa_tc_user_ctx.language = language;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

        /* search retrieve results */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_057", "GSA_API_SearchRetrieveResults called"));        
        gsa_status = GSA_API_SearchRetrieveResults(
                        search_handle, 
                        result_count,  
                        GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                        (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            /* since nbElem = 0, retrieve result api returns invalid params */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_057", 
                "search retrieve result api returned correct st(INVALID_PARAM), search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle,
                gsa_status));
            
            g_test_gsa_search_retrieve_result_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_057", 
                "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle,
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_057", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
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
            "GSA_057", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_057", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_057", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
    /* For GSA_057 test case result_count should be 0 */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK) &&
        (result_count == 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_057", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_057", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_057_SearchForNegMaxParentalRating", 
        "[indx][TC_id][source]:[%u][%u][0x%x], status:[%u] --Exit", 
        indx, testcase_id, 
        source, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_058_SearchForNegMinParentalRating  
 *
 * Description   : This test case to provide search operation with min=500  
 *                 parental rating string field(this is negative test case 
 *                 result count should be zero here) 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_058_SearchForNegMinParentalRating(uint16_t indx, 
                                            ULONG testcase_id, 
                                            uint32_t source) 
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_058_SearchForNegMaxAndMinParentalRating", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_058", "I/P params [indx][TC_id][src][search str]::[%u][%u][0x%x][%s]",
        indx, testcase_id, source,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_058", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_058", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_058", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_058", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_058", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_058", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_058", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_058", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_058", "CoreDroidSemPend called"));
       CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

       if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_058", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_058", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_058", "search get result count, result_count:[%d]", 
            result_count));

        /* user ctx for search retrieve result */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
        g_test_gsa_tc_user_ctx.received_result_count = result_count;
        g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
        g_test_gsa_tc_user_ctx.language = language;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

        /* search retrieve results */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_058", "GSA_API_SearchRetrieveResults called"));        
        gsa_status = GSA_API_SearchRetrieveResults(
                        search_handle, 
                        result_count,  
                        GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                        (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            /* since nbElem = 0, retrieve result api returns invalid params */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_058", 
                "search retrieve result api returned correct st(INVALID_PARAM), search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle,
                gsa_status));
            
            g_test_gsa_search_retrieve_result_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_058", 
                "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle,
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_058", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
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
            "GSA_058", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_058", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_058", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
    /* For GSA_058 test case result_count should be 0 */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK) &&
        (result_count == 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_058", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_058", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_058_SearchForNegMaxAndMinParentalRating", 
        "[indx][TC_id][source]:[%u][%u][0x%x], status:[%u] --Exit", 
        indx, testcase_id, 
        source, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_059_SearchForAllStrField  
 *
 * Description   : This test case to provide search operation with 
 *                 string_field = All fields(genre=0, parental rating(max=15, 
 *                 min=0), CRITERIA_FLAG = SD_event) in all srcs.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_059_SearchForAllStrField(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language;
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_059_SearchForAllStrField", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_059", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_059", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_059", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_059", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_059", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_059", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
    
        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source, 
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_059", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_059", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_059", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_059", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_059", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_059", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_059", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_059", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_059", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_059", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_059", "CoreDroidSemPend called"));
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
                "GSA_059", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_059", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_059", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_059", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_059", 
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
            "GSA_059", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_059", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_059_SearchForAllStrField", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_060_SearchTillLastPgExtraNextPgAndBckToLastPg  
 *
 * Description   : This test case to provide search operation for event title 
 *                 in all srcs, go to Next Pg till last pg, go to one extra 
 *                 Next Pg and come back to Prev page i,e last pg.  
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_060_SearchTillLastPgExtraNextPgAndBckToLastPg(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
    uint32_t                    count = 0;
    uint32_t                    lst_pg_rslt_ct = 0;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_060_SearchTillLastPgExtraNextPgAndBckToLastPg", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_060", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_060", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_060", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_060", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_060", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_060", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_060", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_060", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_060", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_060", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_060", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_060", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_060", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_060", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            count = result_count;

            /* here 5 results are considered as one page */
            if(result_count >= 5)
            {
                /* here go for NEXT Pg till count >= 5, here 5 results are considered as one page */
                do
                {
                    /* user ctx for search retrieve result */
                    g_test_gsa_tc_user_ctx.testcase_id = 
                                testcase_id;
                    g_test_gsa_tc_user_ctx.exptd_status = 
                                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                    g_test_gsa_tc_user_ctx.received_result_count = 5;
                    g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                    g_test_gsa_tc_user_ctx.language = language;

                    user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                    /* search retrieve results */
                    g_test_gsa_search_retrieve_result_flag = false;
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_060", 
                        "GSA_API_SearchRetrieveResults called with NEXT PAGE"));        
                    gsa_status = GSA_API_SearchRetrieveResults(
                                    search_handle, 
                                    5, 
                                    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                    (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                    user_ctx);
                    if(gsa_status != GSA_API_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "GSA_060", 
                            "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                            search_handle,
                            gsa_status));
                        status = NOT_OK;

                        break;
                    }

                    /* pend till search retrieve result callback is called OR 
                     * till set timeout value 
                     */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_060", "CoreDroidSemPend called"));
                    CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                    if(g_test_gsa_search_retrieve_result_flag == false)
                    {
                        status = NOT_OK;
                        break;
                    }

                    /* get the last page result count */
                    lst_pg_rslt_ct = count;

                }while((count = count - 5) >= 5);
                
                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }
            }

            /* if count < 5, here go for last Pg(for count results), NEXT Pg(resutls will be zero here)
             * and do PREV Pg(come back to last Pg, should get count results that are remained in last pg) 
             */
            if(count > 0) 
            {
                /* get the last page result count */
                lst_pg_rslt_ct = count;
            
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsa_tc_user_ctx.received_result_count = lst_pg_rslt_ct;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                g_test_gsa_tc_user_ctx.language = language;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
                /* this retrieve result call is for last page for results < 5(for count value),  
                 * here results should be retrieved(for count value)  
                 */
                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_060", 
                    "GSA_API_SearchRetrieveResults called with NEXT PAGE i,e for last Pg"));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                lst_pg_rslt_ct, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_060", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_060", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }
                
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsa_tc_user_ctx.received_result_count = 0;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                g_test_gsa_tc_user_ctx.language = language;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                /* this retrieve result is called for next to last page,
                 * we should not receive any result for this retrieve result call
                 */
                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_060", 
                    "GSA_API_SearchRetrieveResults called with NEXT Pg i,e after last Pg"));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_060", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_060", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }

            #if 0
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsa_tc_user_ctx.received_result_count = lst_pg_rslt_ct;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                g_test_gsa_tc_user_ctx.language = language;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                /* this retrieve result call(PREV) is for last page, 
                 * here results should be retrieved(for count value) 
                 */
                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_060", 
                    "GSA_API_SearchRetrieveResults called with PREV Pg i,e back to last Pg"));      
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                lst_pg_rslt_ct, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_060", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_060", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }
                #endif
            }
            /* if count == 0, here go for NEXT Pg(resutls will be zero here) and 
             * PREV Pg(should get count results i,e last Pg results)
             */
            else 
            {
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsa_tc_user_ctx.received_result_count = 0;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                g_test_gsa_tc_user_ctx.language = language;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                /* this retrieve result is called for next to last page,
                 * we should not receive any result for this retrieve result call
                 */
                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_060", 
                    "GSA_API_SearchRetrieveResults called with NEXT Pg i,e after last Pg"));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_060", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_060", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
#if 0 
/* BB: not required */
                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }
#endif

#if 0
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsa_tc_user_ctx.received_result_count = lst_pg_rslt_ct;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                g_test_gsa_tc_user_ctx.language = language;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                /* this retrieve result call(PREV) is for last page, 
                 * here results should be retrieved(for count value) 
                 */
                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_060", 
                    "GSA_API_SearchRetrieveResults called with PREV Pg i,e back to last Pg"));      
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                lst_pg_rslt_ct, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_060", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_060", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
                
#if 0 /* BB: not required */
                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }
#endif  
#endif
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_060", "search get result count is ZERO"));

            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_060", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_060", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_060", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_060", 
        "[indx][TC_id]:[%d][%d], [start-retrieve-close]flags:[%d-%d-%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status));
    
    /* for this test case validation, result_count > 0 is considered becoz 
     * parameter is set for max parental rating(15) so alteast one event 
     * should be listed in retrieve result api */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_060", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_060", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_060_SearchTillLastPgExtraNextPgAndBckToLastPg", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_061_SearchTillLastPgThnPrevPgTillFirstPgAndExtraPrevPg  
 *
 * Description   : This test case to provide search operation for event title 
 *                 in all srcs, Search For NextPg Till last pg And PrevPg Till 
 *                 First pg Plus Extra PrevPg(results should be zero here).
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_061_SearchTillLastPgThnPrevPgTillFirstPgAndExtraPrevPg(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
    uint32_t                    count = 0;
    uint32_t                    prev_count = 0;
    uint32_t                    prev_loop = 0;
    uint16_t                    results_per_page;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_061_SearchTillLastPgThnPrevPgTillFirstPgAndExtraPrevPg", 
        "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_061", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_061", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_061", "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_061", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_061", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_061", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_061", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_061", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_061", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_061", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_061", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_061", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_061", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_061", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            count = result_count;

            /* this retrival is called for reslt_count/5 times only,
             * eg: rslt_count=17 than pg 1st 2nd & 3rd retrieved here 
             * |-- 1pg=5 rslt --|-- 2pg=5 rslt --|-- 3pg=5 rslt --|-- 4pg=2 rslt --|
             */
            /* here 5 results are considered as one page */
            if(result_count > 5)
            {
                /* here go for NEXT Pg till count >= 5, here 5 results are considered as one page */
                do
                {
                    /* user ctx for search retrieve result */
                    g_test_gsa_tc_user_ctx.testcase_id = 
                        testcase_id;
                    g_test_gsa_tc_user_ctx.exptd_status = 
                        (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                    g_test_gsa_tc_user_ctx.received_result_count = 5;
                    g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                    g_test_gsa_tc_user_ctx.language = language;

                    user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                    /* search retrieve results */
                    g_test_gsa_search_retrieve_result_flag = false;
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_061", 
                        "GSA_API_SearchRetrieveResults called with NEXT PAGE"));
                    gsa_status = GSA_API_SearchRetrieveResults(
                                    search_handle, 
                                    5, 
                                    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                    (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                    user_ctx);
                    if(gsa_status != GSA_API_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "GSA_061", 
                            "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                            search_handle,
                            gsa_status));
                        status = NOT_OK;

                        break;
                    }

                    /* pend till search retrieve result callback is called OR 
                     * till set timeout value 
                     */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_061", "CoreDroidSemPend called"));
                    CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                    if(g_test_gsa_search_retrieve_result_flag == false)
                    {
                        status = NOT_OK;
                        break;
                    }

                    prev_count++;
                }while((count = count - 5) >= 5);
                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }
            }

            /* this retrival is called only for last pg when reslts are not in 
             * multiples of 5, eg: rslt_count=17 than pg 4th retrieved here 
             */
            /* if count < 5, here go for last Pg(for count results) */
            if(count > 0) 
            {
                prev_count++;           
                
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsa_tc_user_ctx.received_result_count = count;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                g_test_gsa_tc_user_ctx.language = language;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
                /* this retrieve result call is for last page for results < 5(for count value),  
                 * here results should be retrieved(for count value)  
                 */
                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_061", 
                    "GSA_API_SearchRetrieveResults called with NEXT PAGE i,e for last Pg"));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                count, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_061", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_061", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }               
            }

            /* this prev retrival is from last pg to first pg + extra prev pg */
            for(prev_loop = 0; prev_loop < prev_count; prev_loop++)
            {
                if(prev_loop == (prev_count -1))
                {
                    /* iam at first page */
                    /* in this case one extra PREV_PAGE done being on first page,
                     * here retrieve result should be zero
                     */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_061", 
                        "========= one extra PREV done being on first page retrieve results should be ZERO ========"));     
                     
                    results_per_page = 0;
                    
                    /* making true here as callback will not be called */
                    g_test_gsa_search_retrieve_result_flag = true;  
                }
                else
                {
                    results_per_page = 5;

                    /* search retrieve results */
                    g_test_gsa_search_retrieve_result_flag = false;     
                }
                
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsa_tc_user_ctx.received_result_count = results_per_page;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                g_test_gsa_tc_user_ctx.language = language;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_061", "GSA_API_SearchRetrieveResults called with PREV PAGE"));     
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_061", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_061", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }               
            }
            if(g_test_gsa_search_retrieve_result_flag == false)
            {
                status = NOT_OK;
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_061", "search get result count is ZERO"));

            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_061", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_061", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_061", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_061", 
        "[indx][TC_id]:[%d][%d], [start-retireve-close]flags:[%d-%d-%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status));
    
    /* for this test case validation, result_count > 0 is considered becoz 
     * parameter is set for max parental rating(15) so alteast one event 
     * should be listed in retrieve result api */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_061", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_061", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_061_SearchTillLastPgThnPrevPgTillFirstPgAndExtraPrevPg", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_062_StopSearchAfterStartSearchStatusComplete
 *
 * Description   : This test case to stop the search opeartion when start search 
 *                 status is complete.     
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) pend sem till the callback from start operation is posted, then call GSA_API_SearchStop()   
 *                   5) get search result count by calling GSA_API_SearchGetResultCount
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_062_StopSearchAfterStartSearchStatusComplete(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_062_StopSearchAfterStartSearchStatusComplete", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_062", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    //g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    g_test_gsa_search_stop_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
    
        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* user ctx for search stop  */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = (uint32_t)GSA_SEARCH_STOP_SUCCESS;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;


        /* stop search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "GSA_API_SearchStop called"));
        gsa_status = GSA_API_SearchStop(
                        search_handle, 
                        (GSA_SEARCH_STOP_CALLBACK_FN)Test_GSA_SearchStopCallbck, 
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_ILLEGAL_OPERATION)
        {
            /* since nbElem = 0, retrieve result api returns invalid params */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", 
                "search stop api returned correct st(ILLEGAL_OPERATION), search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle,
                gsa_status));
            
            g_test_gsa_search_stop_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", 
                "<<<<< search stop FAILED returned other then ILLEGAL_OPERATION >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle,
                gsa_status));
            status = NOT_OK;

            /* pend till search stop callback is called OR till set timeout value */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", "CoreDroidSemPend called to handle in error case"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
        
            break;
        }

#if 0 /* no need to call GSA retrieve api's */        
        /* pend till search stop callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "search get result count, result_count:[%d]", 
            result_count));

        if (result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;


            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_062", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
        }
#endif

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "Test_GSA_CloseAndDestroyHandlesFor5b called"));       
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_062", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_062", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_062", 
        "[indx][TC_id]:[%d][%d], [start-stop-close]flags:[%d-%d-%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        //g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_stop_flag,
        g_test_gsa_search_close_flag,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        /*(g_test_gsa_search_retrieve_result_flag == true) &&*/
        (g_test_gsa_search_stop_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_062", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_062_StopSearchAfterStartSearchStatusComplete", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}

/* This test case is not called form suite file */
#if 0
/******************************************************************************
 * Function Name : GSA_063_StopSearchWhenStartSearchInprogress
 *
 * Description   : This test case to call search stop API when start search notification is in progress.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) call GSA_API_SearchStop() witout sem pend.
 *                   5) get search result count by calling GSA_API_SearchGetResultCount
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_063_StopSearchWhenStartSearchInprogress(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language;
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_063_StopSearchWhenStartSearchInprogress", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_063", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    /*g_test_gsa_search_retrieve_result_flag = false;*/
    g_test_gsa_search_close_flag = false;
    g_test_gsa_search_stop_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_063", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", 
                "<<<<< Test sys str create FAILED >>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
    
        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source, 
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_063", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_063", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        
        /* Below line is commented for calling stop API when search is still in progress */
        /* CoreDroidSemPend(TEST_GSA_LESS_TIME_OUT); */

        /* user ctx for search stop  */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = (uint32_t)GSA_SEARCH_STOP_SUCCESS;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* stop search without wait*/
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_063", "GSA_API_SearchStop called"));
        gsa_status = GSA_API_SearchStop(
                        search_handle, 
                        (GSA_SEARCH_STOP_CALLBACK_FN)Test_GSA_SearchStopCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", 
                "<<<<< search stop FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle,
                gsa_status));
            status = NOT_OK;
        
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_063", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
#if 0 /* no need to retriece data */
        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_063", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_063", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_063", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
              till set timeout value */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);
        }
#endif

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_063", "Test_GSA_CloseAndDestroyHandlesFor5b called"));       
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_063", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));       
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_063", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_063", 
        "[indx][TC_id]:[%d][%d], [start-stop-close]flags:[%d-%d-%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        /*g_test_gsa_search_retrieve_result_flag,*/
        g_test_gsa_search_stop_flag,
        g_test_gsa_search_close_flag,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_stop_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_063", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_063", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_063_StopSearchWhenStartSearchInprogress", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}
#endif

/******************************************************************************
 * Function Name : GSA_064_SearchForEntitlementInfo 
 *
 * Description   : This test case to provide search operation with different 
 *                 param typees and criteria flags.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration with 
 *                      different param type and criteria flags.
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_064_SearchForEntitlementInfo(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;  
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
    SYSTEM_STATUS               sys_status = SYSTEMSTRING_STATUS_OK;    
    uint8_t                     *entitlement_info = TEST_GSA_ENTITLEMENT_INFO; 
    SYSTEMSTRING_Handle         entitlement_handle = SYSTEMSTRING_NULL_HANDLE;
    
   
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_064_SearchForEntitlementInfo", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_064", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_064", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }  

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }
        
        /* create system string for entitlement*/
        status = Test_GSA_SysStrCreate(entitlement_info, &entitlement_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", 
                "<<<<< Test sys str create FAILED for entitlement_handle>>>>>, status:[%d]", 
                status));
        
            break;
        }
        
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));


        status = Test_GSA_SetSearchParamsForEntitlementInfo(indx,
                                                testcase_id,
                                                source,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle,
                                                entitlement_handle);
        if(status != OK)
        {   
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_064", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_064", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
           DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_064", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        //OSTimeDly(10 * 100);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_064", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_064", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_064", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);                  
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy system string for entitlement_handle */
        if(entitlement_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(entitlement_handle);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_064", 
                    "<<<<< SYSTEMSTRING_Destroy failed >>>>>, entitlement_handle:[0x%x], sys_status:[0x%x]",
                    entitlement_handle, sys_status));
            }
        }
        entitlement_handle = SYSTEMSTRING_NULL_HANDLE;

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_064", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
        
        if((g_test_gsa_search_start_flag == false) ||
           (g_test_gsa_search_retrieve_result_flag == false)||
           (g_test_gsa_search_close_flag == false))    
        {
            status = NOT_OK;
            break;
        }

        /* all API's have returned OK status */
        status = OK;       
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_064", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_064", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
        }
        
        /* destroy system string for entitlement info */
        if(entitlement_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(entitlement_handle);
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
        "GSA_064", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_064", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_064", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_064_SearchForEntitlementInfo", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : GSA_065_SearchWithClassficationID  
 *
 * Description   : This test case to provide Search operation for classification id and catalogue id
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_065_SearchWithClassficationID(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_065_SearchWithClassficationID", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_065", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_065", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_065", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_065", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_065", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL - FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForClassificationID(indx,
                                                            testcase_id,
                                                            source,
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_065", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_065", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_065", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_065", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_065", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        //OSTimeDly(10 * 100);
        
        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_065", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_065", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_065", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_065", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count,  
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_065", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
              till set timeout value */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_065", "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);          
            
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_065", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_065", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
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
            reg_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
        }
        
        if((g_test_gsa_search_start_flag == false) ||
           (g_test_gsa_search_retrieve_result_flag == false)||
           (g_test_gsa_search_close_flag == false))    
        {
            status = NOT_OK;
            break;
        }       

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_065", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_065", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_065", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
    /* For GSA_065 test case result_count should be 0 */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_065", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_065", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_065_SearchWithClassficationID", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : GSA_066_SearchWithMaxMinYearofRelease  
 *
 * Description   : Testcase to GSA Search operation with max min year of release 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_066_SearchWithMaxMinYearofRelease(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_066_SearchWithMaxMinYearofRelease", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_066", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_066", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_066", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_066", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_066", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForMaxMinYearofRelease(indx,
                                                                testcase_id,
                                                                source,
                                                                sys_str_handle,
                                                                search_cfg,
                                                                param_bag,
                                                                reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_066", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_066", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_066", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_066", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_066", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_066", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_066", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_066", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_066", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count,  
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_066", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
              till set timeout value */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_066", "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);                  
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_066", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_066", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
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
            reg_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
        }
        
        if((g_test_gsa_search_start_flag == false) ||
           (g_test_gsa_search_retrieve_result_flag == false)||
           (g_test_gsa_search_close_flag == false))    
        {
            status = NOT_OK;
            break;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_066", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_066", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_066", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
    /* For GSA_066 test case result_count should be 0 */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_066", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_066", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_066_SearchWithMaxMinYearofRelease", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_067_SearchCatupPDLAssets
 *
 * Description   : Testcase to Search operation for channel, time, genre, sub genre, language & year of release
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) get search result count by calling GSA_API_SearchGetResultCount
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 *
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_067_SearchCatupPDLAssets(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status= NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_067_SearchCatupPDLAssets", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_067", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_067", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_067", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_067", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_067", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForCatup(indx,
                                                testcase_id,
                                                source,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_067", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_067", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_067", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_067", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_067", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_067", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_067", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_067", "search get result count, result_count:[%d]", 
        result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_067", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count,  
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_067", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
              till set timeout value */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_067", "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);                  
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_067", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_067", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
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
            reg_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
        }

        if((g_test_gsa_search_start_flag == false) ||
           (g_test_gsa_search_retrieve_result_flag == false)||
           (g_test_gsa_search_close_flag == false))    
        {
            status = NOT_OK;
            break;
        }       

        /* all API's have returned OK status */
        status = OK;        
    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_067", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                SYSTEMSTRING_NULL_HANDLE,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_067", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_067", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count, 
        status));
    
    /* For GSA_067 test case result_count should be 0 */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_067", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_067", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_067_SearchCatupPDLAssets", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_068_SearchForStarRatingPriceFilters 
 *
 * Description   : This test case to provide search operation with different 
 *                 param typees and criteria flags.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration with 
 *                      different param type and criteria flags.
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_068_SearchForStarRatingPriceFilters(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;  
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_068_SearchForStarRatingPriceFilters", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_068", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_068", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }  

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }
        
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source, 
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {   
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_068", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_068", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
           DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_068", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_068", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_068", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            
            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_068", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);              
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_068", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
        
        if((g_test_gsa_search_start_flag == false) ||
           (g_test_gsa_search_retrieve_result_flag == false)||
           (g_test_gsa_search_close_flag == false))    
        {
            status = NOT_OK;
            break;
        }       

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_068", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_068", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_068", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_068", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_068", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_068_SearchForStarRatingPriceFilters", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_072_SearchForBroadcasterNameFilter 
 *
 * Description   : This test case to provide search operation with different 
 *                 param typees and criteria flags.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration with 
 *                      different param type and criteria flags.
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_072_SearchForBroadcasterNameFilter(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;  
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
    SYSTEM_STATUS               sys_status = SYSTEMSTRING_STATUS_OK;    
    uint8_t                     *broadcaster = TEST_GSA_BROADCASTER_NAME;
    SYSTEMSTRING_Handle         broadcaster_handle = SYSTEMSTRING_NULL_HANDLE;
    
   
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_072_SearchForBroadcasterNameFilter", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_072", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_072", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }  

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }
        
        /* create system string for broadcaster name*/
        status = Test_GSA_SysStrCreate(broadcaster, &broadcaster_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", 
                "<<<<< Test sys str create FAILED for broadcaster_handle>>>>>, status:[%d]", 
                status));
        
            break;
        }
        
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));


        status = Test_GSA_SetSearchParamsForBroadcasterName(indx,
                                                testcase_id,
                                                source,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle,
                                                broadcaster_handle);
        if(status != OK)
        {   
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_072", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_072", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
           DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_072", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_072", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_072", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
          
            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_072", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", "CoreDroidSemPend called"));   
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
                "GSA_072", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }
        
        /* destroy system string for broadcaster */
        if(broadcaster_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(broadcaster_handle);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_072", 
                    "<<<<< SYSTEMSTRING_Destroy failed >>>>>, broadcaster_handle:[0x%x], sys_status:[0x%x]",
                    broadcaster_handle, sys_status));
            }
        }
        broadcaster_handle = SYSTEMSTRING_NULL_HANDLE;

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_072", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_072", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_072", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
        }
        
        /* destroy system string for broadcaster */
        if(broadcaster_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(broadcaster_handle);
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
        "GSA_072", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_072", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_072", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_072_SearchForBroadcasterNameFilter", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_073_SearchForProdLocFilter 
 *
 * Description   : This test case to provide search operation with different 
 *                 param typees and criteria flags.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration with 
 *                      different param type and criteria flags.
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_073_SearchForProdLocFilter(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source) 
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;  
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
    SYSTEM_STATUS               sys_status = SYSTEMSTRING_STATUS_OK;
    uint8_t                     *production_location = TEST_GSA_PRODUCTION_LOCATION;
    SYSTEMSTRING_Handle         prod_loc_handle = SYSTEMSTRING_NULL_HANDLE;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_073_SearchForProdLocFilter", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_073", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_073", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }  

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }
        
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        
        /* create system string for production location*/
        status = Test_GSA_SysStrCreate(production_location, &prod_loc_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", 
                "<<<<< Test sys str create FAILED for production_location >>>>>, status:[%d]", 
                status));
        
            break;
        }
        
        status = Test_GSA_SetSearchParamsForProdLocation(indx,
                                                testcase_id,
                                                source, 
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle,
                                                prod_loc_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_073", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_073", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
           DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_073", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_073", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_073", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
         
            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_073", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", "CoreDroidSemPend called"));   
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
                "GSA_073", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy system string for prod_loc_handle */
        if(prod_loc_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(prod_loc_handle);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_072", 
                    "<<<<< SYSTEMSTRING_Destroy failed >>>>>, prod_loc_handle:[0x%x], sys_status:[0x%x]",
                    prod_loc_handle, sys_status));
            }
        }
        prod_loc_handle = SYSTEMSTRING_NULL_HANDLE;

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_073", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_073", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_073", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
        }
        
        /* destroy system string for prod_loc_handle */
        if(prod_loc_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(prod_loc_handle);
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
        "GSA_073", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_073", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_073", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_073_SearchForProdLocFilter", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_074_SearchForClientIdOfferIdFilters 
 *
 * Description   : This test case to provide search operation with different 
 *                 param typees and criteria flags.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration with 
 *                      different param type and criteria flags.
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_074_SearchForClientIdOfferIdFilters(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;  
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
    SYSTEM_STATUS               sys_status = SYSTEMSTRING_STATUS_OK;
    uint8_t                     *client_id = TEST_GSA_CLIENT_ID;
    SYSTEMSTRING_Handle         client_id_handle = SYSTEMSTRING_NULL_HANDLE;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_074_SearchForClientIdOfferIdFilters", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_074", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_074", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }  

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }
        
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        /* create system string for client ID*/
        status = Test_GSA_SysStrCreate(client_id, &client_id_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", 
                "<<<<< Test sys str create FAILED for client_id >>>>>, status:[%d]", 
                status));
        
            break;
        }
        
        status = Test_GSA_SetSearchParamsForClientIdAndOfferId(indx,
                                                    testcase_id,
                                                    source, 
                                                    sys_str_handle,
                                                    search_cfg,
                                                    param_bag,
                                                    reg_handle,
                                                    client_id_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_074", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_074", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
           DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_074", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_074", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_074", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_074", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", "CoreDroidSemPend called"));   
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
                "GSA_074", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy system string for client_id_handle */
        if(client_id_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(client_id_handle);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_074", 
                    "<<<<< SYSTEMSTRING_Destroy failed >>>>>, client_id_handle:[0x%x], sys_status:[0x%x]",
                    client_id_handle, sys_status));
            }
        }
        client_id_handle = SYSTEMSTRING_NULL_HANDLE;

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_074", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_074", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_074", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
        }

        if(client_id_handle != SYSTEMSTRING_NULL_HANDLE)
        {            
            sys_status = SYSTEMSTRING_Destroy(client_id_handle);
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
        "GSA_074", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_074", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_074", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_074_SearchForClientIdOfferIdFilters", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_075_SearchWithDiffFilters 
 *
 * Description   : This test case to provide search operation with different 
 *                 param typees and criteria flags.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration with 
 *                      different param type and criteria flags.
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_075_SearchWithDiffFilters(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source) 
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;  
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
      
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_075_SearchWithDiffFilters", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_075", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_075", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_075", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }  

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_075", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_075", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }
        
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_075", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));


        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source, 
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }


        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_075", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_075", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_075", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_075", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
           DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_075", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_075", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_075", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_075", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_075", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_075", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_075", "CoreDroidSemPend called"));   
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
                "GSA_075", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_075", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_075", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_075", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_075", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_075", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_075", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_075_SearchWithDiffFilters", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_085_SearchPrevPgBeingOnFirstPg 
 *
 * Description   : This test case to provide search retrieval for previous page when on first page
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_085_SearchPrevPgBeingOnFirstPg(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    //SYSTEMLANG_ISO639           language;
    //TEST_GSA_USER_CTX_DATA      testcase_user_ctx = {0};
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_085_SearchPrevPgBeingOnFirstPg", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_085", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_085", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }   

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source, 
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_085", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_085", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_085", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_085", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_085", "search get result count, result_count:[%d]", 
            result_count));
        
        if(result_count > 0) 
        {
            if(result_count > 5)
            {
                result_count = 5;
            }

            /* navigate to first page */
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count; 
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            //g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", 
                "GSA_API_SearchRetrieveResults called with NEXT PAGE to go to first page"));
            gsa_status = GSA_API_SearchRetrieveResults( 
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_085", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);   

            if(g_test_gsa_search_retrieve_result_flag == false)
            {
                status = NOT_OK;
                break;
            }
            /* Reset the flag */
            g_test_gsa_search_retrieve_result_flag = false;

            /* when on first page, do the previous page retrieval */ 
            
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = 0; 
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            //g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

            /* search retrieve results */            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", 
                "GSA_API_SearchRetrieveResults called with PREV PAGE when on first page"));
            gsa_status = GSA_API_SearchRetrieveResults( 
                            search_handle, 
                            5, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_085", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", "CoreDroidSemPend called"));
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
                "GSA_085", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true; 
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_085", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_085", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_085", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_085", 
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
            "GSA_085", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_085", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_085_SearchPrevPgBeingOnFirstPg", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_086_SearchFrmFristPgToLastPgAndFrmLastPgToFirstPg
 *
 * Description   : This test case to provide search retrieval for Next page when on last page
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_086_SearchFrmFristPgToLastPgAndFrmLastPgToFirstPg(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639           language = 0;
    GSA_USER_COOKIE             user_ctx;
    uint32_t                    count = 0;
    uint32_t                    prev_count = 0;
    uint32_t                    prev_loop = 0;
    uint16_t                    results_per_page;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_086_SearchFrmFristPgToLastPgAndFrmLastPgToFirstPg", 
        "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_086", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_086", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_086", "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_086", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_086", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_086", 
                "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));

            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_086", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_086", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_086", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_086", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_086", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_086", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_086", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_086", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            count = result_count;

            /* here 5 results are considered as one page */
            if(result_count > 5)
            {
                /* this retrival is called for reslt_count/5 times only,
                 * eg: rslt_count=17 than pg 1st 2nd & 3rd retrieved here 
                 * |-- 1pg=5 rslt --|-- 2pg=5 rslt --|-- 3pg=5 rslt --|-- 4pg=2 rslt --|
                 */
                /* here go for NEXT Pg till count >= 5, here 5 results are considered as one page */
                do
                {
                    /* user ctx for search retrieve result */
                    g_test_gsa_tc_user_ctx.testcase_id = 
                        testcase_id;
                    g_test_gsa_tc_user_ctx.exptd_status = 
                        (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                    g_test_gsa_tc_user_ctx.received_result_count = 5;
                    g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                    g_test_gsa_tc_user_ctx.language = language;

                    user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                    /* search retrieve results */
                    g_test_gsa_search_retrieve_result_flag = false;
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_086", 
                        "GSA_API_SearchRetrieveResults called with NEXT PAGE"));
                    gsa_status = GSA_API_SearchRetrieveResults(
                                    search_handle, 
                                    5, 
                                    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                    (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                    user_ctx);
                    if(gsa_status != GSA_API_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "GSA_086", 
                            "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                            search_handle,
                            gsa_status));
                        status = NOT_OK;

                        break;
                    }

                    /* pend till search retrieve result callback is called OR 
                     * till set timeout value 
                     */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_086", "CoreDroidSemPend called"));
                    CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                    if(g_test_gsa_search_retrieve_result_flag == false)
                    {
                        status = NOT_OK;
                        break;
                    }

                    prev_count++;
                }while((count = count - 5) >= 5);
            }

            /* this retrival is called only for last pg when reslts are not in 
             * multiples of 5, eg: rslt_count=17 than pg 4th retrieved here 
             */
            /* if count < 5, here go for last Pg(for count results) */
            if(count > 0) 
            {
                prev_count++;           
                
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsa_tc_user_ctx.received_result_count = count;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                g_test_gsa_tc_user_ctx.language = language;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
            
                /* this retrieve result call is for last page for results < 5(for count value),  
                 * here results should be retrieved(for count value)  
                 */
                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_086", 
                    "GSA_API_SearchRetrieveResults called with NEXT PAGE i,e for last Pg"));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                count, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_086", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_086", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }               
            }

            /* this prev retrival is from last pg to first pg,
             * here for loop condition is till (prev_count - 1) becoz, eg: if 
             * there are total 4 pages than being on 4th page 3 pages should be
             * retireved to reachto first page
             */
            for(prev_loop = 0; prev_loop < (prev_count - 1); prev_loop++)
            {
                results_per_page = 5;

                /* search retrieve results */
                g_test_gsa_search_retrieve_result_flag = false;     
                
                /* user ctx for search retrieve result */
                g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
                g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsa_tc_user_ctx.received_result_count = results_per_page;
                g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
                g_test_gsa_tc_user_ctx.language = language;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_086", "GSA_API_SearchRetrieveResults called with PREV PAGE"));     
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_086", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                 * till set timeout value 
                 */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_086", "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

                if(g_test_gsa_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    break;
                }               
            }

        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_086", "search get result count is ZERO"));

            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_086", "Test_GSA_CloseAndDestroyHandlesFor5b called"));       
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_086", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));       
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_086", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_086", 
        "[indx][TC_id]:[%d][%d], [start-retireve-close]flags:[%d-%d-%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        status));
    
    /* for this test case validation, result_count > 0 is considered becoz 
     * parameter is set for max parental rating(15) so alteast one event 
     * should be listed in retrieve result api */
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_086", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_086", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_086_SearchFrmFristPgToLastPgAndFrmLastPgToFirstPg", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}




/******************************************************************************
 * Function Name : GSA_087_SearchForRsltCtMorThn100 
 *
 * Description   : This test case to provide search operation with different 
 *                 search strings in all srcs from
 *                 g_test_gsa_search_5b_input_params.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_087_SearchForRsltCtMorThn100(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    //SYSTEMLANG_ISO639           language;
    //TEST_GSA_USER_CTX_DATA      testcase_user_ctx = {0};
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_087_SearchForRsltCtMorThn100", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_087", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_087", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }   

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_087", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_087", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_087", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_087", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_087", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0) 
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            //g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
      
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count,
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_087", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC + 12000);      
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_087", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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

        if((g_test_gsa_search_start_flag == false) ||
           (g_test_gsa_search_retrieve_result_flag == false)||
           (g_test_gsa_search_close_flag == false))    
        {
            status = NOT_OK;
            break;
        }       
        
        /* all API's have returned OK status */
        status = OK;      
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_087", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_087", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_087", 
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
            "GSA_087", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_087", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_087_SearchForRsltCtMorThn100", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_088_SearchGroupContentList  
 *
 * Description   : This test case to provide search operation with different 
 *                 search strings in all srcs from
 *                 g_test_gsa_search_5b_input_params.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_088_SearchGroupContentList(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEM_STATUS               sys_status;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    //SYSTEMLANG_ISO639           language;
    //TEST_GSA_USER_CTX_DATA      testcase_user_ctx = {0};
    GSA_USER_COOKIE             user_ctx;
    GSA_LOCATOR                 *group_locator = NULL;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_088_SearchGroupContentList", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_088", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_088", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }   

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }   

        /* create system locator for group locator */
        group_locator = APIMalloc(sizeof(GSA_LOCATOR));
        if(group_locator == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", "<<<<< APIMalloc for group_locator FAILED >>>>>"));
            status = NOT_OK;

            break;
        }       

        memset(group_locator, 0x00, sizeof(GSA_LOCATOR));

        group_locator->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        group_locator->locator.locator_handle = SYSTEMLOCATOR_NULL_HANDLE;

        status = Test_GSA_CreateSysLocatorAndSetProp(SYSTEMLOCATOR_PROTOCOL_TVA,
                                        SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,
                                        &(group_locator->locator.locator_handle),
                                        SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID,                                
                                        (uint8_t *)TEST_GSA_CONTENT_GROUP_ID);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", 
                "!!!!! Test_GSA_CreateSysLocatorAndSetProp Failed for CONTENT_GROUP_ID, status:[%d]", 
                status));            
        }

#if 0                               
        group_locator->type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
        group_locator->locator.locator_handle = SYSTEMLOCATOR_NULL_HANDLE;

        sys_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA,
                                    SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION, 
                                    &(group_locator->locator.locator_handle));
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "GSA_088", 
                "SYSTEMLOCATOR_CreateEmpty failed, sys_status:[0x%x]", sys_status));
            status = NOT_OK;

            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "GSA_088", 
            "SYSTEMLOCATOR_CreateEmpty locator_handle:[0x%x]", 
            group_locator->locator.locator_handle));
        
        if(sys_status = SYSTEMLOCATOR_SetStringProperty(
                                        group_locator->locator.locator_handle,
                                        SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID, 
                                        TEST_GSA_CONTENT_GROUP_ID) != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "GSA_088", 
                "SYSTEMLOCATOR_SetStringProperty failed, sys_status:[0x%x]", sys_status));
            status = NOT_OK;

            break;
        }
#endif          
        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsForGroupContents(indx,
                                                testcase_id,
                                                source,
                                                sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                reg_handle,
                                                group_locator->locator.locator_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_088", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_088", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_088", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_088", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_088", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            //g_test_gsa_tc_user_ctx.language = language;
            
            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_088", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }
            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);          
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", "search get result count is ZERO"));
                
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* delete sys locator */
        sys_status = SYSTEMLOCATOR_Delete(group_locator->locator.locator_handle);
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "GSA_088", 
                "SYSTEMLOCATOR_Delete failed, sys_status:[0x%x]", sys_status));
        }
        else
        {
            group_locator->locator.locator_handle = SYSTEMLOCATOR_NULL_HANDLE;
            group_locator->type = GSA_LOCATOR_TYPE_UNDEF;
        }
        
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_088", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
        
        if((g_test_gsa_search_start_flag == false) ||
           (g_test_gsa_search_retrieve_result_flag == false)||
           (g_test_gsa_search_close_flag == false))    
        {
            status = NOT_OK;
            break;
        }       
    
        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_088", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
        }

        if(group_locator->locator.locator_handle != SYSTEMLOCATOR_NULL_HANDLE)
        {
            SYSTEMLOCATOR_Delete(group_locator->locator.locator_handle);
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
    if(group_locator != NULL)
    {
        APIFree(group_locator);
    }
    
    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSA_088", "[indx][TC_id]:[%d][%d], [start-retrieve_close]flags:[%d-%d-%d], result_count:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_retrieve_result_flag,
        g_test_gsa_search_close_flag,
        result_count,
        status));
    
   
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_retrieve_result_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK)) 
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_088", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_088", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_088_SearchCatupPDLAssets", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_089_SearchInEventTitleForLangFrench
 *
 * Description   : This test case to provide search operation with different 
 *                 search strings in all srcs from
 *                 g_test_gsa_search_5b_input_params.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_089_SearchInEventTitleForLangFrench(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    //SYSTEMLANG_ISO639           language;
    //TEST_GSA_USER_CTX_DATA      testcase_user_ctx = {0};
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_089_SearchInEventTitleForLangFrench", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_089", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_089", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_089", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }
        
        /* create system string */
        status = Test_GSA_SystemStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle,
                                TEST_GSA_SYSTEM_LANG_ISO639_FRE);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_089", 
                "<<<<< Test sys str create FAILED for sys_str_handle >>>>>, status:[%d]", 
                status));
        
            break;
        }
        
        /* create system string for region_id */
        status = Test_GSA_SystemStrCreate(TEST_GSA_REGION_ID, 
                                        &reg_handle,
                                        TEST_GSA_SYSTEM_LANG_ISO639_FRE);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_089", 
                "<<<<< Test sys str create FAILED for reg_handle >>>>>, status:[%d]", 
                status));
        
            break;
        }   

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_089", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source, 
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_089", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_089", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_089", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_089", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_089", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_089", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_089", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_089", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0) 
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            //g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
          
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_089", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_089", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_089", "CoreDroidSemPend called"));   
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
                "GSA_089", "search get result count is ZERO"));
                
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_089", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_089", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_089", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_089", 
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
            "GSA_089", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_089", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_089_SearchInEventTitleForLangFrench", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_090_SearchInEventTitleForLangAsFrance
 *
 * Description   : This test case to provide search operation with different 
 *                 search strings in all srcs from
 *                 g_test_gsa_search_5b_input_params.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_090_SearchInEventTitleForLangFrance(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    //SYSTEMLANG_ISO639           language;
    //TEST_GSA_USER_CTX_DATA      testcase_user_ctx = {0};
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_090_SearchInEventTitleForLangFrance", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_090", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_090", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_090", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }
        
        /* create system string */
        status = Test_GSA_SystemStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle,
                                TEST_GSA_SYSTEM_LANG_ISO639_FRA);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_090", 
                "<<<<< Test sys str create FAILED for sys_str_handle >>>>>, status:[%d]", 
                status));
        
            break;
        }
        
        /* create system string for region_id */
        status = Test_GSA_SystemStrCreate(TEST_GSA_REGION_ID, 
                                        &reg_handle,
                                        TEST_GSA_SYSTEM_LANG_ISO639_FRA); 
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_090", 
                "<<<<< Test sys str create FAILED for reg_handle >>>>>, status:[%d]", 
                status));
        
            break;
        }   

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_090", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source, 
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_090", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_090", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_090", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_090", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_090", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_090", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_090", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_090", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0) 
        {
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            //g_test_gsa_tc_user_ctx.language = language;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
          
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_090", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_090", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_090", "CoreDroidSemPend called"));   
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
                "GSA_090", "search get result count is ZERO"));
                
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_090", "Test_GSA_CloseAndDestroyHandlesFor5b called"));       
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_090", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));       
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_090", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_090", 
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
            "GSA_090", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_090", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_090_SearchInEventTitleForLangFrance", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_091_SearchStopWithCallbkFuncAsNull
 *
 * Description   : This test case to check GSA_API_SearchStop() with callback function as NULL. 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart
 *                   4) call GSA_API_SearchStop() witout sem pend for start and callback function passed as NULL.
 *                   5) get search result count by calling GSA_API_SearchGetResultCount
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_091_SearchStopWithCallbkFuncAsNull(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx = 0;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_091_SearchStopWithCallbkFuncAsNull", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_091", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_close_flag = false;
    g_test_gsa_search_stop_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_091", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_091", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }   

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_091", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_091", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_091", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {   
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_091", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_091", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_091", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_091", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* no need to pend for searc start callback for this test case */

        /* user ctx for search stop  */
#if 0 /* no need to fill user_ctx as search stop api returns invalid params */      
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = (uint32_t)GSA_SEARCH_STOP_SUCCESS;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
#endif        
        /* stop search without wait*/
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_091", "GSA_API_Searchstop called"));
        gsa_status = GSA_API_SearchStop(
                        search_handle, 
                        NULL, 
                        user_ctx);
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_091", 
                "<<<<< search stop returned INVALID_PARAM as expected >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            g_test_gsa_search_stop_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_091", 
                "<<<<< search stop returned other than INVALID_PARAM >>>>>, gsa_status:[0x%x]",
                gsa_status));
        
            status = NOT_OK;
            break;      
        }

        /* below sempend is for GSA_API_SearchStart */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_091", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        /* retrieve result_count and retrieve results calls not required for this test case */
        
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_091", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_091", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_091", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_091", 
        "[indx][TC_id]:[%d][%d], [start-stop-close]flags:[%d-%d-%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_stop_flag,
        g_test_gsa_search_close_flag,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (g_test_gsa_search_stop_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_091", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_091", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_091_SearchStopWithCallbkFuncAsNull", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_092_SearchStartWithSearchHandleAsNull
 *
 * Description   : This test case to check GSA_API_SearchStart API with search handle
 *                 passed as Null
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart() eith search handle as NULL
 *                   4) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   5) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_092_SearchStartWithSearchHandleAsNull(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_092_SearchStartWithSearchHandleAsNull", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_092", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_092", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_092", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }   

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_092", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_092", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }


        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_092", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source, 
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_092", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_092", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_092", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle, 
                        NULL, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);      
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_092", 
                "<<<<< search start returned INVALID_PARAM as expected >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            g_test_gsa_search_start_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_092", 
                "<<<<< search start FAILED, returned other then INVALID_PARAM >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_092", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                TEST_GSA_OPERATION_INVALID_HANDLE,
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
            "GSA_092", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                TEST_GSA_OPERATION_INVALID_HANDLE,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_092", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_092", 
        "[indx][TC_id]:[%d][%d], [start]flags:[%d], status:[%d]",
        indx, testcase_id,
        g_test_gsa_search_start_flag, status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_092", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_092", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_092_SearchStartWithSearchHandleAsNull", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_093_SearchStartWithCallbkFuncAsNull
 *
 * Description   : This test case to check GSA_API_SearchStart() with callback function as NULL
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart() eith callback function as NUll.
 *                   4) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   5) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_093_SearchStartWithCallbkFuncAsNull(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    GSA_USER_COOKIE             user_ctx = 0;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_093_SearchStartWithCallbkFuncAsNull", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_093", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_093", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_093", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }   

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_093", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_093", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_093", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source, 
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_093", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_093", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
#if 0 /* no need to fill user_ctx as search start api returns invalid params */     
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
#endif        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_093", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        NULL,
                        user_ctx);      
        if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_093", 
                "<<<<< search start returned INVALID_PARAM as expected >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            g_test_gsa_search_start_flag = true;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_093", 
                "<<<<< search start FAILED returned other than INVALID_PARAM >>>>>, gsa_status:[0x%x]",
                gsa_status));

            status = NOT_OK;

            break;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_093", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_093", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_093", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_093", 
        "[indx][TC_id]:[%d][%d], start flags:[%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_093", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_093", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_093_SearchStartWithCallbkFuncAsNull", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_094_SearchWithInvalidRetrieveDirection  
 *
 * Description   : This test case to check GSA_API_SearchRetrieveResults for 
 *                 Direction enum less than zero (-1)
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults() for direction enum
 *                      passed as -1.
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_094_SearchWithInvalidRetrieveDirection(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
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
        "GSA_094_SearchWithInvalidRetrieveDirection", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_094", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_094", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_094", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }   

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_094", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_094", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_094", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_094", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_094", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_094", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_094", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_094", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_094", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_094", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_094", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0) /* make sure that result_count > 0 for this test case */
        {
#if 0 /* no need to fill user ctx as api will fail  */      
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            //g_test_gsa_tc_user_ctx.language = language;
            
            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
#endif          
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_094", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            TEST_GSA_INVALID_RETRIEVE_DIRECTION,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSA_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_094", 
                    "<<<<< search retrieval returned INVALID_PARAM as expected >>>>>, gsa_status:[0x%x]", 
                    gsa_status));
                
                g_test_gsa_search_retrieve_result_flag = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_094", 
                    "<<<<< search retrieval returned other than INVALID_PARAM >>>>>, gsa_status:[0x%x]",
                    gsa_status));
            
                status = NOT_OK;
                break;      
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_094", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_094", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_094", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_094", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_094", 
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
            "GSA_094", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_094", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_094_SearchWithInvalidRetrieveDirection", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_095_SearchRetrieveRsltWithCallbkFuncAsNull 
 *
 * Description   : This test case to check GSA_API_SearchRetrieveResults with callback
 *                 function passed as null.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults() with callback 
 *                      function passed as null.
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_095_SearchRetrieveRsltWithCallbkFuncAsNull(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx = 0;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_095_SearchRetrieveRsltWithCallbkFuncAsNull", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_095", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_retrieve_result_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_095", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_095", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }   

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_095", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_095", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_095", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source,
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_095", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_095", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_095", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_095", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_095", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_095", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_095", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_095", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0) /* make sure that result_count > 0 for this test case */
        {
#if 0 /* no need to fill user_ctx as search retrieve results api returns invalid params */      
            /* user ctx for search retrieve result */
            g_test_gsa_tc_user_ctx.testcase_id = 
                    testcase_id;
            g_test_gsa_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsa_tc_user_ctx.received_result_count = result_count;
            g_test_gsa_tc_user_ctx.sys_str_handle = sys_str_handle;
            //g_test_gsa_tc_user_ctx.language = language;
            
            user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
#endif          
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_095", "GSA_API_SearchRetrieveResults called"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle,  
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            NULL, 
                            user_ctx);
            if(gsa_status == GSA_API_STATUS_INVALID_PARAM)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_095", 
                    "<<<<< search retrieval returned INVALID_PARAM as expected >>>>>, gsa_status:[0x%x]", 
                    gsa_status));
                
                g_test_gsa_search_retrieve_result_flag = true;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSA_095", 
                    "<<<<< search retrieval returned other than INVALID_PARAM >>>>>, gsa_status:[0x%x]",
                    gsa_status));
            
                status = NOT_OK;
                break;      
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_095", "search get result count is ZERO"));
            g_test_gsa_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_095", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_095", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_095", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_095", 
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
            "GSA_095", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_095", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_095_SearchRetrieveRsltWithCallbkFuncAsNull", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSA_096_SearchCloseWithCallbkFuncAsNull  
 *
 * Description   : This test case to check GSA_API_SearchClose(0 with callback function as NULL.
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                      with callback function as NULL.
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsa_search_5b_input_params
 *                 [in]ULONG testcase_id, 
 *                 [in]uint32_t source
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSA_096_SearchCloseWithCallbkFuncAsNull(uint16_t indx,
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSA_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         reg_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx = 0;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_096_SearchCloseWithCallbkFuncAsNull", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSA_096", "I/P params [indx][TC_id][search str]::[%d][%d][%s]",
        indx,
        testcase_id,
        g_test_gsa_search_5b_input_params[indx].search_str));

    /* Initialize the TC validation flags to default values */
    g_test_gsa_search_start_flag = false;
    g_test_gsa_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_096", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_096", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }   

        /* create system string */
        status = Test_GSA_SysStrCreate(
                                g_test_gsa_search_5b_input_params[indx].search_str,
                                &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_096", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* create system string for region_id */
        status = Test_GSA_SysStrCreate(TEST_GSA_REGION_ID, &reg_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_096", 
                "<<<<< Test sys str create FAILED for reg_handle>>>>>, status:[%d]", 
                status));

            break;
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_096", "<<<<< APIMalloc for search_cfg or param_cfg is NULL, FAILED >>>>>, sizeof[search_cfg][param_bag] - [%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;

            break;
        }       

        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsa_search_5b_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSA_SetSearchParamsFor5B(indx,
                                        testcase_id,
                                        source, 
                                        sys_str_handle,
                                        search_cfg,
                                        param_bag,
                                        reg_handle);
        if(status != OK)
        {
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_096", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsa_search_5b_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_096", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_096", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSA_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_096", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_096", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSA_SEM_OS_TIME_OUT_25_SEC);

        if(g_test_gsa_search_start_flag == false)
        {
            status = NOT_OK;
            break;
        }

        /* retrieve result_count and retrieve results calls not required for this test case */
#if 0 /* no need to fill user_ctx as search close api returns invalid params */     
        /* user ctx for search close */
        g_test_gsa_tc_user_ctx.testcase_id = 
                testcase_id;
        g_test_gsa_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsa_search_5b_input_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsa_tc_user_ctx;
#endif

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_096", "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(search_handle, 
                                        NULL, 
                                        user_ctx);
        if(gsa_status == GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_096", 
                "<<<<< search close returned status OK even though callback is NULL >>>>>, gsa_status:[0x%x]", 
                gsa_status));
                    
            g_test_gsa_search_close_flag = true;
            search_handle = TEST_GSA_OPERATION_INVALID_HANDLE;
        }
        else 
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_096", 
                "<<<<< search close returned other than GSA_API_STATUS_OK >>>>>, gsa_status:[0x%x]",
                gsa_status));
        
            status = NOT_OK;
            break;
        }
        
        /* pend till close callback is not required for this test case */

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_096", "Test_GSA_CloseAndDestroyHandlesFor5b called"));        
        status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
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
            "GSA_096", "Test_GSA_CloseAndDestroyHandlesFor5b called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSA_CloseAndDestroyHandlesFor5b(indx,
                                                sys_str_handle,
                                                reg_handle,
                                                search_handle,
                                                param_bag_handle);
        if(destroy_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_096", 
                "<<<<< Test_GSA_CloseAndDestroyHandlesFor5b FAILED >>>>>, destroy_status:[%d]", 
                destroy_status));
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
        "GSA_096", 
        "[indx][TC_id]:[%d][%d], [start-close]flags:[%d-%d], status:[%d]",
        indx,
        testcase_id,
        g_test_gsa_search_start_flag,
        g_test_gsa_search_close_flag,
        status));
    
    if( (g_test_gsa_search_start_flag == true) &&
        (g_test_gsa_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_096", "<<<<< [indx][TC_id]:[%d][%d] PASSED >>>>>", 
            indx, testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSA_096", "<<<<< [indx][TC_id]:[%d][%d] FAILED >>>>>", 
            indx, testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSA_096_SearchCloseWithCallbkFuncAsNull", 
        "[indx][TC_id]:[%d][%d], status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}



