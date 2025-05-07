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
*  Task/Module Name    : GSAMS(Global Search Aggregator Media Share)
*  File Name           : gsa_ms_testcase.c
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
#include "parambagtypes.h"
#include "navitypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Intermodule includes */
#include "upnp.h"
#include "gsa.h"
#include "gsa_api.h"
#include "coredbg.h"
#include "systemstring.h"
#include "stdint.h"
#include "navigator_internal.h"
#include "navigator_port.h"

/* Intramodule includes */
#include "gsa_ms_testcase.h"

/* MACRO DECLERATIONS */
#define TEST_GSAMS_SERVER_NAME                  ("CI_MS_SERVER2") /* Tversity Server friendly name */
#define TEST_GSAMS_DISCOVERY_DELAY              (10 * 100)       /* Delay for device discovery in ticks */
#define TEST_GSAMS_FILTER_STRING                ("Yes")          /* Device filter name */

#define TEST_GSAMS_MAX_RESULTS_25               (25)
#define TEST_GSAMS_NO_TIME_OUT_LIMIT_0          (0)         /* no time out limit */
#define TEST_GSAMS_LESS_TIME_OUT                (1)         /* for minimum time out */
#define TEST_GSAMS_TIME_OUT_LIMIT        		(100 * 15)  /* system alarm takes in milisec */
#define TEST_GSAMS_SEM_OS_TIMEDELAY       		(100 * 25)  /* 25 sec, OSSemPend() will take timeout value in ticks(100 ticks = 1 sec) */
#define TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE (0)
#define TEST_GSAMS_SYSTEM_LANG_ISO639_ENG       ("eng")
#define TEST_GSAMS_OPERATION_INVALID_HANDLE     (0)

#define TEST_GSAMS_MJD_01JAN1970                (40587)  /* Modified Julian Date representation */
#define TEST_GSAMS_SECONDS_PER_DAY              (60 * 60 * 24)
#define TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE (0)
#define TEST_GSAMS_MAX_RESULTS_100              (100)
#define TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF       (256)

#if 1 /* URL of CI server */
#define TEST_GSAMS_URL "uuid:d67d75b9-c217-e04b-8351-1619b292c168##http://10.201.148.79:42200/upnp/control/content_directory"
#endif

#if 0 /* Enable this for local testing */
#define TEST_GSAMS_URL "uuid:ec06eb22-68d4-6b43-94eb-936379d4b2ac##http://10.201.77.45:42200/upnp/control/content_directory"
#endif

#define TEST_GSAMS_CONVERT_TO_EPOCH(mjd, time) \
            ((time) + ((mjd - TEST_GSAMS_MJD_01JAN1970) * TEST_GSAMS_SECONDS_PER_DAY))

/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */

/* used for user ctx data from test case to GSA api's for validation in callback */
typedef struct test_gsams_user_ctx_data
{
    uint32_t            testcase_id;            /* test case id */
    uint32_t            exptd_status;           /* expected status for GSA api call */
    uint32_t            received_result_count;  /* result count received from get result count GSA api */
    SYSTEMSTRING_Handle sys_str_handle;         /* sys str handle from sys tr create */

}TEST_GSAMS_USER_CTX_DATA;


/* to configure search input params */
typedef struct test_gsams_search_input_params 
{   
    uint32_t                            testcase_id;                    /* test case id */  
    uint8_t                             num_of_params;                  /* number of params set */
    uint8_t *                           search_str;                     /* search string */
    uint32_t                            asset_flag;                     /* asset flag */
    uint8_t *                           url;                       /* url set */
    uint8_t *                           object_id;                       /* url set */
    GSA_SEARCH_STATUS                   expctd_start_callbk_st;     /* expected search start st in callback func */
    GSA_SEARCH_RESULT_RETRIEVAL_STATUS  expctd_retrieve_callbk_st;  /* expected search retrieve st in callback func */
    GSA_SEARCH_CLOSE_STATUS             expctd_close_callbk_st;     /* expected search close st in callback func */
}TEST_GSAMS_SEARCH_INPUT_PARAMS;


/* STATIC VARIABLE DECLERATIONS */
/* none */


/* GLOBAL VARIABLE DECLERATIONS */
bool     g_test_gsams_disc_status = false;                /* device discovery status */
uint32_t g_test_gsams_device_count = 0;                   /* to hold number of devices discovered s*/
uint32_t g_test_gsams_properties_list = 0;                /* Property count */
char     g_test_gsams_udn_str[NAV_MAX_UDN_LEN] = {0};     /* udn string */

bool g_test_gsams_search_start_flag = false;              /* used for TC validation flag for search start */
bool g_test_gsams_search_retrieve_result_flag = false;    /* used for TC validation flag for search retrieve results */
bool g_test_gsams_search_stop_flag = false;               /* used for TC validation flag for search stop */
bool g_test_gsams_search_close_flag = false;              /* used for TC validation flag for search close */
TEST_GSAMS_USER_CTX_DATA      g_test_gsams_tc_user_ctx;
static uint8_t g_test_gsams_search_buf[TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF] = {0};


TEST_GSAMS_SEARCH_INPUT_PARAMS g_test_gsams_search_input_params[] = 
        {
/* index */ /*-- test case id --|-- num params --|-- search str --|-- Asset flag --|-- url List --|-- start callbck --|-- retrieve callbck --|-- close callbck --*/

                /* search operation with different string field as event title for all source */
/* 00 */  {GSAMS_TESTCASE_001, 3, (uint8_t *)"ci",     GSA_SEARCH_DLNA_ITEM_ALL,                        			     (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 		GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        	 /* search str with valid event title small letter */ 
/* 01 */  {GSAMS_TESTCASE_002, 3, (uint8_t *)"C",     	GSA_SEARCH_DLNA_ITEM_ALL,                        	     (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 				GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},          /* search str with valid event title capital letter */ 
/* 02 */  {GSAMS_TESTCASE_003, 3, (uint8_t *)" MS",    GSA_SEARCH_DLNA_ITEM_ALL,                        			     (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 		GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},       	 /* search str containing space and event title */
/* 03 */  {GSAMS_TESTCASE_004, 3, (uint8_t *)"Copy ",    GSA_SEARCH_DLNA_ITEM_ALL,                  					     (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0/3/597",GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},       	 /* search str containing event title and space */
/* 04 */  {GSAMS_TESTCASE_005, 3, (uint8_t *)" 004 ",   GSA_SEARCH_DLNA_ITEM_IMAGE_PHOTO_ITEM,            			     (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 		GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},      	 /* search str containing space + event title and space */
/* 05 */  {GSAMS_TESTCASE_006, 3, (uint8_t *)"c",  		GSA_SEARCH_DLNA_ITEM_AUDIO_MUSIC_TRACK_ITEM,        		     (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 		GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},          /* search str containing single character as event title */
/* 06 */  {GSAMS_TESTCASE_007, 3, (uint8_t *)"CI_MS_2_2_1_1_AC3",  GSA_SEARCH_DLNA_ITEM_AUDIO_MUSIC_BROADCAST_ITEM,                 (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 		GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},          /* To search audio music broadcast item */
/* 07 */  {GSAMS_TESTCASE_008, 3, (uint8_t *)"CI_MS_2_2_3_1_DTS",   GSA_SEARCH_DLNA_ITEM_AUDIO_BOOK_ITEM,              			     (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 		GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},          /* To search audio book item */
/* 08 */  {GSAMS_TESTCASE_009, 3, (uint8_t *)"CI_MS_1_2_1_1_AVI",       GSA_SEARCH_DLNA_ITEM_VIDEO_BROADCAST_ITEM,              	     (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 		GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},          /* To seach for video broadcast item */
/* 09 */  {GSAMS_TESTCASE_010, 3, (uint8_t *)"CI_MS_1_2_1_1_AVI",     GSA_SEARCH_DLNA_ITEM_VIDEO_MUSICCLIP_ITEM,                       (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 		GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},          /* To search for video music clip item */
/* 10 */  {GSAMS_TESTCASE_011, 3, (uint8_t *)"1_2",      GSA_SEARCH_DLNA_ITEM_IMAGE_ITEM|GSA_SEARCH_DLNA_ITEM_AUDIO_ITEM, (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 		GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},          /* To search for Image item and Audio Item */
/* 11 */  {GSAMS_TESTCASE_012, 3, (uint8_t *)"MS",     GSA_SEARCH_DLNA_ITEM_AUDIO_ITEM|GSA_SEARCH_DLNA_ITEM_VIDEO_ITEM, (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", 		GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},          /* To search for Audio Item and Video item */
/* 12 */  {GSAMS_TESTCASE_013, 3, (uint8_t *)"MS",     GSA_SEARCH_DLNA_ITEM_VIDEO_ITEM|GSA_SEARCH_DLNA_ITEM_IMAGE_PHOTO_ITEM,            	 		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Video Item and Image item */
/* 13 */  {GSAMS_TESTCASE_014, 3, (uint8_t *)"004",     GSA_SEARCH_DLNA_ITEM_IMAGE_PHOTO_ITEM|GSA_SEARCH_DLNA_ITEM_AUDIO_MUSIC_TRACK_ITEM,   		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Image Photo Item and Audio music track item */
/* 14 */  {GSAMS_TESTCASE_015, 3, (uint8_t *)"CI_MS_3_2_1_1_BMP",  GSA_SEARCH_DLNA_ITEM_AUDIO_MUSIC_TRACK_ITEM|GSA_SEARCH_DLNA_ITEM_AUDIO_MUSIC_BROADCAST_ITEM,(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Audio Music track item and Audio music broadcast item */
/* 15 */  {GSAMS_TESTCASE_016, 3, (uint8_t *)"CI_MS_2_2_1_1_AC3",     GSA_SEARCH_DLNA_ITEM_AUDIO_MUSIC_BROADCAST_ITEM|GSA_SEARCH_DLNA_ITEM_AUDIO_BOOK_ITEM,		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Audio music broadcast item and Audio music book item*/
/* 16 */  {GSAMS_TESTCASE_017, 3, (uint8_t *)"CI",     GSA_SEARCH_DLNA_ITEM_AUDIO_BOOK_ITEM|GSA_SEARCH_DLNA_ITEM_VIDEO_BROADCAST_ITEM,      		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Audio bOOK ITEM and VIdeo broadcast item */
/* 17 */  {GSAMS_TESTCASE_018, 3, (uint8_t *)"CI",       GSA_SEARCH_DLNA_ITEM_VIDEO_ITEM,                  									 		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Video item */
/* 18 */  {GSAMS_TESTCASE_019, 3, (uint8_t *)"CI",       GSA_SEARCH_DLNA_ITEM_INVALID,                   									 		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_FAILED,   GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search with invalid search item */
/* 19 */  {GSAMS_TESTCASE_020, 3, (uint8_t *)"MS",   GSA_SEARCH_DLNA_ITEM_VIDEO_BROADCAST_ITEM|GSA_SEARCH_DLNA_ITEM_VIDEO_MUSICCLIP_ITEM, 		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Video broadcast item and Video music clip item */
/* 20 */  {GSAMS_TESTCASE_021, 3, (uint8_t *)"CI",     GSA_SEARCH_DLNA_ITEM_VIDEO_BROADCAST_ITEM|GSA_SEARCH_DLNA_ITEM_VIDEO_MUSICCLIP_ITEM, 		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Video broadcast item and Video music clip item with other search string */
/* 21 */  {GSAMS_TESTCASE_022, 3, (uint8_t *)"CI_MS_1_2_1_1_AVI",  GSA_SEARCH_DLNA_ITEM_VIDEO_ITEM|GSA_SEARCH_DLNA_ITEM_AUDIO_ITEM,                   	 		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* search string to search for video item and audio item */
/* 22 */  {GSAMS_TESTCASE_023, 3, (uint8_t *)"CI_MS_1_2_1_1_AVI",  GSA_SEARCH_DLNA_ITEM_VIDEO_ITEM|GSA_SEARCH_DLNA_ITEM_VIDEO_MUSICCLIP_ITEM,           		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Video item and video music clip item  */
/* 23 */  {GSAMS_TESTCASE_024, 3, (uint8_t *)"CI_MS_1_2_1_2_AVI",  GSA_SEARCH_DLNA_ITEM_VIDEO_BROADCAST_ITEM|GSA_SEARCH_DLNA_ITEM_VIDEO_MUSICCLIP_ITEM, 		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Video broadcast item and video music clip item */
/* 24 */  {GSAMS_TESTCASE_025, 3, (uint8_t *)"CI_MS_1_2_1_2_AVI",     GSA_SEARCH_DLNA_ITEM_VIDEO_BROADCAST_ITEM|GSA_SEARCH_DLNA_ITEM_VIDEO_MUSICCLIP_ITEM, 		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Video broadcast item and video music clip item with different search string */
/* 25 */  {GSAMS_TESTCASE_026, 3, (uint8_t *)"c",     	GSA_SEARCH_DLNA_ITEM_AUDIO_ITEM|GSA_SEARCH_DLNA_ITEM_VIDEO_MUSICCLIP_ITEM,           		(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_INITIATED,GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To search for Audio item and video music clip item and stop search inbetween  */
/* 26 */  {GSAMS_TESTCASE_027, 3, (uint8_t *)"c",     	GSA_SEARCH_DLNA_ITEM_VIDEO_ITEM,            (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, 	GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* To create prallel search sessions */
/* 27 */  {GSAMS_TESTCASE_028, 3, (uint8_t *)"004",     GSA_SEARCH_DLNA_ITEM_ALL,                   (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_FAILED, 	GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* Search without setting server information */
/* 28 */  {GSAMS_TESTCASE_029, 3, (uint8_t *)"004",     GSA_SEARCH_DLNA_ITEM_ALL,                   (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, 	GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* Search with Hebrew language */
/* 29 */  {GSAMS_TESTCASE_030, 3, (uint8_t *)"004",     GSA_SEARCH_DLNA_ITEM_ALL,                   (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, 	GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* Search with collapse enabled option true */
/* 30 */  {GSAMS_TESTCASE_031, 3, (uint8_t *)"CI_MS_3_2_1_1_BMP",   GSA_SEARCH_DLNA_ITEM_ALL,                   (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, 	GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* Search with different server url set */
/* 31 */  {GSAMS_TESTCASE_032, 3, (uint8_t *)"CI_MS_3_2_1_1_BMP",   GSA_SEARCH_DLNA_ITEM_ALL,                   (uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, 	GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* Search with two servers configured */
/* 32 */  {GSAMS_TESTCASE_033, 3, (uint8_t *)"CI_MS_1_2_1_1_AVI",   	GSA_SEARCH_DLNA_ITEM_ALL,                 	(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_TIMEOUT_STOPPED, 	GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* Search in unsupported VOD source */
/* 33 */  {GSAMS_TESTCASE_034, 3, (uint8_t *)"CI_MS_1_2_1_1_AVI",   	GSA_SEARCH_DLNA_ITEM_ALL,                 	(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, 	GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},        /* Search string then sort in descending order */
/* 36 */  {GSAMS_TESTCASE_035, 3, (uint8_t *)"CI",   	GSA_SEARCH_DLNA_ITEM_VIDEO_ITEM,        	(uint8_t *)TEST_GSAMS_URL,(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, 	GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}         /* Search string then sort in descending order */

#if 0 /* GK: Not in the present scope */
/* 34 */  {GSAMS_TESTCASE_035, 3, (uint8_t *)"don",   GSA_SEARCH_DLNA_ITEM_ALL,                 (uint8_t *)"f3babb8c-8132-ae46-a433-66d30f89ab27##http://10.201.94.131:42200/upnp/control/content_directory",(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS},    /* Search string retreival is page wise */
/* 35 */  {GSAMS_TESTCASE_036, 3, (uint8_t *)"don",     GSA_SEARCH_DLNA_ITEM_ALL,               (uint8_t *)"f3babb8c-8132-ae46-a433-66d30f89ab27##http://10.201.94.131:42200/upnp/control/content_directory",(uint8_t *)"0", GSA_SEARCH_STATUS_COMPLETE, GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS, GSA_SEARCH_CLOSE_SUCCESS}    /* Search string retreival is page wise  */
#endif

};


/* STATIC FUNCTION DECLERATIONS */
static void Test_GSAMS_AnalyseSearchNodeData(
                                GSA_RESULT_ELEM * node_data, 
                                GSA_USER_COOKIE user_ctx);


static STATUS Test_GSAMS_SetSearchParamsForEventTitles(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_uri,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);

static STATUS Test_GSAMS_SetSearchParamsWithoutServerInfo(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);

static STATUS Test_GSAMS_SetSearchParamsForHebrewLang(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);

static STATUS Test_GSAMS_SetSearchParamsForCollapseEnabled(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);

static STATUS Test_GSAMS_SetSearchParamsWithTwoServerInfo(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);

static STATUS Test_GSAMS_SetSearchParamsWithVODSource(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);

static STATUS Test_GSAMS_SetSearchParamsForDescendingOrder(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);


static STATUS Test_GSAMS_SetSearchParams(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle         url_str_handle,
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_uri,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag);

static STATUS Test_GSAMS_CloseAndDestroyHandles(
                                            SYSTEMSTRING_Handle sys_str_handle, 
                                            SYSTEMSTRING_Handle url_str_handle, 
                                            SYSTEMSTRING_Handle object_id_handle, 
                                            GSA_OPERATION_HANDLE search_handle,
                                            GSA_PARAMETER_BAG param_bag_handle,
                                            uint16_t indx);

static STATUS Test_GSAMS_CloseInLoopAndDestroyHandles(
                                            SYSTEMSTRING_Handle sys_str_handle, 
                                            SYSTEMSTRING_Handle url_str_handle, 
                                            SYSTEMSTRING_Handle object_id_handle, 
                                            GSA_OPERATION_HANDLE *search_handle,
                                            GSA_PARAMETER_BAG param_bag_handle,
                                            uint16_t indx,
                                            uint32_t search_loop_indx);


static uint8_t * Test_GSAMS_SearchPrintSystemString(GSA_SYSTEM_STRING system_string);

static void Test_GSAMS_SearchPrintImage(GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET* image_asset_prop);

static void Test_GSAMS_SearchPrintImageData(GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT* image_ext);

static void Test_GSAMS_SearchPrintVideo(GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET* video_asset_prop);

static void Test_GSAMS_SearchPrintVideoData(GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT* video_ext);

static void Test_GSAMS_SearchPrintAudioData(GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT* audio_ext);                                
static void Test_GSAMS_SearchPrintAudio(GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET* audio_asset_prop);
static SYSTEMSTRING_Handle Test_GSAMS_SearchCreateSysString(uint8_t* val);
static SYSTEMSTRING_Handle Test_GSAMS_SearchCreateSysStringForHebrew(uint8_t* val);

static PARAMBAG_API_STATUS Test_GSAMS_DiscSetParambagValues(PARAMBAG_PARAMETER_BAG * param_bag);

static NAV_API_STATUS Test_GSAMS_DeviceDiscoveryCallBack(
                            NAV_OPERATION_HANDLE      discovery_session_handle,
                            NAV_ULONG                 device_number,
                            NAV_DEVICE_NOTIFY_TYPE    ntfy_type,
                            NAV_API_TYPE              api_type,
                            NAV_USHORT                upnp_error_code);

static NAV_API_STATUS Test_GSAMS_DiscPropertiesCallBack(
                            NAV_SESSION_TYPE        session_type,
                            NAV_OPERATION_HANDLE    session_handle,
                            NAV_SESSION_PROPERTY    *properties,
                            NAV_USHORT              num_properties_requested);

static STATUS Test_GSAMS_DiscoverMediashareServers(
                            NAV_OPERATION_HANDLE   *discovery_handle,
                            PARAMBAG_PARAMETER_BAG *param_bag);

static STATUS Test_GSAMS_StartDiscoveryAndGetUdnStrFunc(void);

static STATUS Test_GSAMS_StartDiscoveryAndGetUdnStr(void);



/* STATIC FUNCTION IMPLEMENTATIONS */
/*lint -e778*/ /*Constant expression evaluates to 0 in operation '&'*/
/*lint -e717*/ /* This comment is to eliminate the 'do-while(0)' PCLint warning */


/******************************************************************************
 * Function Name : Test_GSAMS_AnalyseSearchNodeData  
 *
 * Description   : Analyse the node_data for search operation
 *
 * Param         : [in] GSA_RESULT_ELEM * node_data
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
static void Test_GSAMS_AnalyseSearchNodeData(
                                GSA_RESULT_ELEM * node_data, 
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSAMS_USER_CTX_DATA    * testcase_user_ctx = NULL;
    
    testcase_user_ctx = (TEST_GSAMS_USER_CTX_DATA *)user_ctx;
    testcase_user_ctx = testcase_user_ctx; /* pclint */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_AnalyseSearchNodeData", 
        "TC_id:[%u], node_data:[0x%x], node_data->type:[%u]--Entry",
        testcase_user_ctx->testcase_id, 
        node_data, node_data->type));
    
    switch(node_data->type)
    {       
        case GSA_RESULT_ELEM_TYPE_DLNA_ASSET:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_AnalyseSearchNodeData", "asset_type:[%u]",
            node_data->elem.dlna_info.asset_type));
            
            switch(node_data->elem.dlna_info.asset_type)
            {    
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO:      
                {
                    Test_GSAMS_SearchPrintAudio(&(node_data->elem.dlna_info.dlna.audio_asset));
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_EXT:      
                {
                    Test_GSAMS_SearchPrintAudioData(&(node_data->elem.dlna_info.dlna.audio_asset_ext));
                    break;
                }                
                case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_TRACK: 
                {
                    Test_GSAMS_SearchPrintAudioData(&(node_data->elem.dlna_info.dlna.aud_music_track.audio_asset_prop));
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BROADCAST:
                {
                    Test_GSAMS_SearchPrintAudioData(&(node_data->elem.dlna_info.dlna.aud_broadcast.audio_asset_prop));
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_BOOK:     
                {
                    Test_GSAMS_SearchPrintAudioData(&(node_data->elem.dlna_info.dlna.aud_book.audio_asset_prop));
                    break;
                }               

                case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO:  
                {
                    Test_GSAMS_SearchPrintVideo(&(node_data->elem.dlna_info.dlna.video_asset));
                    break;
                }                
                
                case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_EXT:  
                {
                    Test_GSAMS_SearchPrintVideoData(&(node_data->elem.dlna_info.dlna.video_asset_ext));
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_MOVIE: 
                {
                    Test_GSAMS_SearchPrintVideoData(&(node_data->elem.dlna_info.dlna.vid_movie.video_asset_prop));
                    break;
                }       
                
                case GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_BROADCAST:
                {
                    Test_GSAMS_SearchPrintVideoData(&(node_data->elem.dlna_info.dlna.vid_video_broadcast.video_asset_prop));
                    break;
                }              
                case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_VIDEO_CLIP:
                {
                    Test_GSAMS_SearchPrintVideoData(&(node_data->elem.dlna_info.dlna.vid_music_video_clip.video_asset_prop));
                    break;
                }

                case GSA_RESULT_DLNA_ASSET_TYPE_IMAGE:       
                {
                    Test_GSAMS_SearchPrintImage(&(node_data->elem.dlna_info.dlna.image_asset));
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_PHOTO:
                {
                    Test_GSAMS_SearchPrintImageData((GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT *)&(node_data->elem.dlna_info.dlna.photo));
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_IMAGE_EXT:       
                {
                    Test_GSAMS_SearchPrintImageData(&(node_data->elem.dlna_info.dlna.image_asset_ext));
                    break;
                }
                
                case GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_ITEM:   
                case GSA_RESULT_DLNA_ASSET_TYPE_TEXT_ITEM:       
                case GSA_RESULT_DLNA_ASSET_TYPE_CONTAINER:    
                case GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_CONTAINER:
                case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_FOLDER:
                case GSA_RESULT_DLNA_ASSET_TYPE_LAST_VALUE:     
                {
                    /* GK: Not in present scope */
                    
                }
                break;
                case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ARTIST:    
                {
                    /* GK: As of now its commented for some timing issues */
                    //Test_GSAMS_SearchPrintAudioData(&(node_data->elem.dlna_info.dlna.person_music_artist.container_prop));
                    break;
                }

                case GSA_RESULT_DLNA_ASSET_TYPE_ALBUM:         
                case GSA_RESULT_DLNA_ASSET_TYPE_PHOTO_ALBUM:                  
                case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ALBUM:   
                {
                    /* GK: As of now its commented for some timing issues */
                    // Test_GSAMS_SearchPrintAudioData(&(node_data->elem.dlna_info.dlna.audio_asset_ext));
                    break;
                }
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_GENRE:   
                {
                    /* GK: As of now its commented for some timing issues */
                    //Test_GSAMS_SearchPrintContainer(&(node_data->elem.dlna_info.dlna.audio_genre_asset));
                    break;
                }

                case GSA_RESULT_DLNA_ASSET_TYPE_UNDEF:
                case GSA_RESULT_DLNA_ASSET_TYPE_PERSON:
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ARTIST:
                case GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ALBUM:
                case GSA_RESULT_DLNA_ASSET_TYPE_GENRE:
                case GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_GENRE:
                case GSA_RESULT_DLNA_ASSET_TYPE_MOVIE_GENRE:
                case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_SYSTEM:
                case GSA_RESULT_DLNA_ASSET_TYPE_STORAGE_VOLUME:
                {
                    /* GK: As of now its commented as not supported as part of this release, just to remove compiler warning */
                    break;
                }
            }
        }               
        break;
        
        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_AnalyseSearchNodeData", 
                "<<<<< default case >>>>>, node_data->type:[%u]",
                node_data->type));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_AnalyseSearchNodeData", "TC_id:[%u]--Exit", 
        testcase_user_ctx->testcase_id));
}



/******************************************************************************
 * Function Name : Test_GSAMS_SearchStartCallbck  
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
void Test_GSAMS_SearchStartCallbck(GSA_OPERATION_HANDLE op_handle,
                                GSA_SEARCH_STATUS search_status, 
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSAMS_USER_CTX_DATA * testcase_user_ctx = NULL;

    param_bag = param_bag; /* PC Lint 715 */
    testcase_user_ctx = (TEST_GSAMS_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SearchStartCallbck", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%u], op_handle:[%u] --Entry",
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status,
        search_status, op_handle));

    switch(search_status)
    {
        case GSA_SEARCH_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_STATUS_INITIATED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_INITIATED"));
        }
        break;

        case GSA_SEARCH_STATUS_IN_PROGRESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_IN_PROGRESS"));
        }
        break;

        case GSA_SEARCH_STATUS_COMPLETE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_COMPLETE"));         
        }
        break;

        case GSA_SEARCH_STATUS_INTERRUPTED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_INTERRUPTED"));
        }
        break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOPPED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_TIMEOUT_STOPPED"));
        }
        break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", 
                "GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED"));
        }
        break;

        case GSA_SEARCH_STATUS_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_FAILED"));
        }
        break;

        case GSA_SEARCH_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_LAST_VALUE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "<<<<< default case >>>>>"));
        }
        break;
    }


    if(search_status == (GSA_SEARCH_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search start Callbck", 
            "<<<<< tc_id:[%u] search start SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        g_test_gsams_search_start_flag = true;
        
        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchStartCallbck", "CoreDroidSemPost called"));
        CoreDroidSemPost();
    }
    else
    {
        /* do not consider initiated and progress status */
        if( (search_status == GSA_SEARCH_STATUS_INITIATED) ||
            (search_status == GSA_SEARCH_STATUS_IN_PROGRESS)
          )
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", 
                "tc_id:[%u] notified INITIATED & IN_PROGRESS",
                testcase_user_ctx->testcase_id));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", 
                "<<<<< tc_id:[%u] search start FAILED >>>>>",
                testcase_user_ctx->testcase_id));

            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchStartCallbck", "CoreDroidSemPost called"));
            CoreDroidSemPost();
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchStartCallbck", "tc_id:[%u] --Exit",
        testcase_user_ctx->testcase_id));   
}


/******************************************************************************
 * Function Name : Test_GSAMS_SearchRetrieveResultsCallbck  
 *
 * Description   : Callback function to search retrieve result api  
 *
 * Param         : [in] GSA_OPERATION_HANDLE search_handle
 *                 [in] GSA_RESULT_SYSTEM_DLIST result_list 
 *                 [in] GSA_SEARCH_RESULT_RETRIEVAL_STATUS status
 *                 [in] uint32_t start_index
 *                 [in] uint32_t nb_elem
 *                 [in] GSA_PARAMETER_BAG param_bag
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_GSAMS_SearchRetrieveResultsCallbck(
                                GSA_OPERATION_HANDLE search_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                                uint32_t start_index,
                                uint32_t nb_elem,
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx)
{
    SYSTEM_STATUS               sys_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t node = {0};
    uint32_t                    num_of_nodes = 0;
    uint32_t                    node_count = 0;
    GSA_RESULT_ELEM             * node_data = NULL;
    TEST_GSAMS_USER_CTX_DATA    * testcase_user_ctx = NULL;

    testcase_user_ctx = (TEST_GSAMS_USER_CTX_DATA *)user_ctx;
    start_index = start_index; /* PC Lint 715 */
    param_bag = param_bag; /* PC Lint 715 */
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SearchRetrieveResultsCallbck", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%u], [user_ctx_rslt_ct - nb_elem]::[%u-%u], search_handle:[%u]--Entry",
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status, status, 
        testcase_user_ctx->received_result_count, nb_elem,
        search_handle));

    switch(status)
    {
        case GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF"));
        }
        break;
        
        case GSA_SEARCH_RESULT_RETRIEVAL_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_FAILED"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt for", 
                "GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE"));
        }
        break;
        
        case GSA_SEARCH_RESULT_RETRIEVAL_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_STATUS_LAST_VALUE"));
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(testcase_user_ctx->exptd_status == (uint32_t)status)
    {
        do
        {
            /* get the number of nodes from SYSTEM DLIST */
            sys_status = SYSTEMUTIL_DLIST_Count(result_list, &num_of_nodes);
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "search retrieve rslt", 
                    "<<<<< SYSTEMUTIL_DLIST_Count FAILED >>>>>, sys_status:[%u]",
                    sys_status));

                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchRetrieveResultsCallbck", "==== RESULT LIST DATA START ===="));
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "SYSTEMUTIL_DLIST_Count, result_list:[0x%x], num_of_nodes:[%u], sys_status:[%u]", 
                result_list, num_of_nodes, sys_status));

            for(node_count = 0; node_count < num_of_nodes; node_count++)
            {
                /* get the node */
                node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(result_list, &node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt", 
                        "<<<<< SYSTEMUTIL_DLIST_RemoveFirst FAILED >>>>>, sys_status:[%u]",
                        sys_status));
                }

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMS_SearchRetrieveResultsCallbck", "---- NODE DATA START ----"));
                
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "search retrieve rslt", 
                    "SYSTEMUTIL_DLIST_RemoveFirst, num_of_nodes:[%u], node_count:[%u], node:[0x%x]",
                    num_of_nodes, node_count, node));               

                /* get the data items associated with node */
                node_data = (GSA_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(node);
                if(node_data != NULL)
                {
                    /* analyse node data */
                    Test_GSAMS_AnalyseSearchNodeData(node_data, user_ctx);

                    /* free memory allocated for result element */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt", "GSA_API_DestroyResultElement, node_data:[0x%x]",
                        node_data));
                    GSA_API_DestroyResultElement(
                                            (void *)node_data,
                                            GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt Callbck", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeGet is NULL >>>>>, node_data:[0x%x]",
                        node_data));
                }
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMS_SearchRetrieveResultsCallbck", "---- NODE DATA END ----"));
                
                /* destroy node */
                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeDestroy FAILED >>>>>, sys_status:[%u]",
                        sys_status));
                }               
            }           

            /* check number of nodes */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "\n[received_result_count - num_of_nodes]::[%u - %u]\n[num_of_nodes - node_count]::[%u - %u]\n[exptd_status - status]::[%u - %u]\n",
                        testcase_user_ctx->received_result_count,
                        num_of_nodes,
                        num_of_nodes,
                        node_count,
                        testcase_user_ctx->exptd_status, 
                        status));

            if( (testcase_user_ctx->received_result_count == num_of_nodes) &&
                (num_of_nodes == node_count) &&
                (testcase_user_ctx->exptd_status == (int32_t)status))                
            {
                g_test_gsams_search_retrieve_result_flag = true;

                /* post semaphore */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMS_SearchRetrieveResultsCallbck", 
                    "CoreDroidSemPost called"));
                CoreDroidSemPost();
            }

            /* destroy the result list */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", "SYSTEMUTIL_DLIST_Destroy, result_list:[0x%x]",
                result_list));
            sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "search retrieve rslt", 
                    "<<<<< SYSTEMUTIL_DLIST_Destroy FAILED >>>>>, sys_status:[%u]",
                    sys_status));
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchRetrieveResultsCallbck", "==== RESULT LIST DATA END ===="));
            
        }while(0);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search retrieve rslt", 
            "<<<<< recieved unwanted status >>>>>, TC_id:[%u], [exptd_st-status]::[%u-%u]",
            testcase_user_ctx->testcase_id,
            testcase_user_ctx->exptd_status,
            status));

        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchRetrieveResultsCallbck", "CoreDroidSemPost called"));
        CoreDroidSemPost();
    }
#if 0 /* disables BB: image crashes if enabled */
    /* destroy the result list */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "search retrieve rslt", 
        "SYSTEMUTIL_DLIST_Destroy, result_list:[0x%x]",
        result_list));
    sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);
    if(sys_status != SYSTEMUTIL_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search retrieve rslt", 
            "<<<<< SYSTEMUTIL_DLIST_Destroy FAILED >>>>>, sys_status:[%u]",
            sys_status));
    }
#endif
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchRetrieveResultsCallbck", "TC_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}


/******************************************************************************
 * Function Name : Test_GSAMS_SearchStopCallbck  
 *
 * Description   : Callback function to search stop api, test case validation 
 *                 flag is made true if configured status and callback status
 *                 are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE search_handle
 *                 [in] GSA_SEARCH_STOP_STATUS stop_status  
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_GSAMS_SearchStopCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_STOP_STATUS stop_status,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSAMS_USER_CTX_DATA * testcase_user_ctx = NULL;

    testcase_user_ctx = (TEST_GSAMS_USER_CTX_DATA *)user_ctx;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchStopCallbck", 
        "[TC_id][expted_st-actual_st]::[%u][%u-%u], search_handle:[%u] --Entry", 
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status, stop_status, 
        search_handle));

    switch(stop_status)
    {
        case GSA_SEARCH_STOP_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "stop Callbck", "GSA_SEARCH_STOP_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_STOP_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "stop Callbck", "GSA_SEARCH_STOP_FAILED"));
        }
        break;

        case GSA_SEARCH_STOP_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "stop Callbck", "GSA_SEARCH_STOP_SUCCESS"));
        }
        break;

        case GSA_SEARCH_STOP_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "stop Callbck", "GSA_SEARCH_STOP_STATUS_LAST_VALUE"));
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "stop Callbck", "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(stop_status == (GSA_SEARCH_STOP_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search stop Callbck", 
            "<<<<< tc_id:[%u] search stop SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        g_test_gsams_search_stop_flag = true;

        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchStopCallbck", "CoreDroidSemPost called"));
        CoreDroidSemPost();
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search stop Callbck", 
            "<<<<< tc_id:[%u] search stop FAILED >>>>>",
            testcase_user_ctx->testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchStopCallbck", "TC_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}

/******************************************************************************
 * Function Name : Test_GSAMS_SearchCloseCallbck  
 *
 * Description   : Callback function to search close api, test case validation 
 *                 flag is made true if configured status and callback status
 *                 are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE op_handle
 *                 [in] GSA_SEARCH_CLOSE_STATUS status  
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_GSAMS_SearchCloseCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_CLOSE_STATUS status,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSAMS_USER_CTX_DATA * testcase_user_ctx = NULL;

    testcase_user_ctx = (TEST_GSAMS_USER_CTX_DATA *)user_ctx;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchCloseCallbck", 
        "[TC_id][expted_st-actual_st]::[%u][%u-%u], search_handle:[%u] --Entry", 
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status, status, 
        search_handle));

    switch(status)
    {
        case GSA_SEARCH_CLOSE_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search close Callbck", "GSA_SEARCH_CLOSE_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_CLOSE_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search close Callbck", "GSA_SEARCH_CLOSE_FAILED"));
        }
        break;

        case GSA_SEARCH_CLOSE_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search close Callbck", "GSA_SEARCH_CLOSE_SUCCESS"));
        }
        break;

        case GSA_SEARCH_CLOSE_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search close Callbck", "GSA_SEARCH_CLOSE_STATUS_LAST_VALUE"));
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search close Callbck", "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(status == (GSA_SEARCH_CLOSE_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search close Callbck", 
            "<<<<< tc_id:[%u] search close SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        g_test_gsams_search_close_flag = true;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search close Callbck", 
            "<<<<< tc_id:[%u] search close FAILED >>>>>",
            testcase_user_ctx->testcase_id));
    }

    /* post semaphore */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchCloseCallbck", "CoreDroidSemPost called"));
    CoreDroidSemPost();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchCloseCallbck", "TC_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}


/******************************************************************************
 * Function Name : Test_GSAMS_SearchStartCallbckForMultiSearch  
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
void Test_GSAMS_SearchStartCallbckForMultiSearch(GSA_OPERATION_HANDLE op_handle,
                                            GSA_SEARCH_STATUS search_status, 
                                            GSA_PARAMETER_BAG param_bag,
                                            GSA_USER_COOKIE user_ctx)
{
    TEST_GSAMS_USER_CTX_DATA * testcase_user_ctx = NULL;

    param_bag = param_bag; /* PC Lint 715 */
    testcase_user_ctx = (TEST_GSAMS_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SearchStartCallbckForMultiSearch", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%u], op_handle:[%u] --Entry",
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status,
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
        /* incase of multiple search terminating the second time search once COMPLETE */ 
        if((GSA_SEARCH_STATUS)testcase_user_ctx->exptd_status == GSA_SEARCH_STATUS_COMPLETE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "multi search start Callbck", 
                "<<<<< tc_id:[%u] for multi search second returning after COMPLETE - SUCCESSFUL >>>>>",
                testcase_user_ctx->testcase_id));

            g_test_gsams_search_start_flag = true;
            
            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchStartCallbckForMultiSearch", 
                "CoreDroidSemPost called"));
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
                "tc_id:[%u] notified INITIATED & IN_PROGRESS",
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
                "Test_GSAMS_SearchStartCallbckForMultiSearch", 
                "CoreDroidSemPost called"));
            CoreDroidSemPost();
        }       
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchStartCallbckForMultiSearch", "tc_id:[%u] --Exit",
        testcase_user_ctx->testcase_id));   
}



/******************************************************************************
 * Function Name : Test_GSAMS_SetSearchParams
 *
 * Description   : configure the search paramters to perfrom search operation with indx.
 *                 
 * Param         : [in][in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle,
 *                 [in]SYSTEMSTRING_Handle  url_str_handle,
 *                 [in]SYSTEMSTRING_Handle  object_id_handle,
 *                 [in]GSA_SERVER_INFO_LIST *server_uri
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        :  STATUS, OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMS_SetSearchParams(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle         url_str_handle,
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_uri,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS  status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParams", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsams_search_input_params[indx].testcase_id));
    
    switch(g_test_gsams_search_input_params[indx].testcase_id)
    {
        case GSAMS_TESTCASE_001:
        case GSAMS_TESTCASE_002:
        case GSAMS_TESTCASE_003:
        case GSAMS_TESTCASE_004:
        case GSAMS_TESTCASE_005:
        case GSAMS_TESTCASE_006:
        case GSAMS_TESTCASE_007:
        case GSAMS_TESTCASE_008:
        case GSAMS_TESTCASE_009:
        case GSAMS_TESTCASE_010:
        case GSAMS_TESTCASE_011:
        case GSAMS_TESTCASE_012:
        case GSAMS_TESTCASE_013:
        case GSAMS_TESTCASE_014:
        case GSAMS_TESTCASE_015:
        case GSAMS_TESTCASE_016:
        case GSAMS_TESTCASE_017:
        case GSAMS_TESTCASE_018:
        case GSAMS_TESTCASE_019:
        case GSAMS_TESTCASE_020:
        case GSAMS_TESTCASE_021:
        case GSAMS_TESTCASE_022:
        case GSAMS_TESTCASE_023:
        case GSAMS_TESTCASE_024:
        case GSAMS_TESTCASE_025:
        case GSAMS_TESTCASE_026:
        case GSAMS_TESTCASE_027:
        case GSAMS_TESTCASE_031:
		case GSAMS_TESTCASE_035:
        {
            status = Test_GSAMS_SetSearchParamsForEventTitles(
                                                        indx,
                                                        sys_str_handle,
                                                        url_str_handle,
                                                        object_id_handle,
                                                        server_uri,
                                                        search_cfg,
                                                        param_bag);
        }
        break;
        
        case GSAMS_TESTCASE_028:
        {
            status = Test_GSAMS_SetSearchParamsWithoutServerInfo(
                                                indx,
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_uri,
                                                search_cfg,
                                                param_bag);
        }
        break;
        
        case GSAMS_TESTCASE_029:
        {
            status = Test_GSAMS_SetSearchParamsForHebrewLang(
                                                indx,
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_uri,
                                                search_cfg,
                                                param_bag);
        }
        break;

        case GSAMS_TESTCASE_030:
        {
            status = Test_GSAMS_SetSearchParamsForCollapseEnabled(
                                                indx,
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_uri,
                                                search_cfg,
                                                param_bag);
        }
        break;

        case GSAMS_TESTCASE_032:
        {
            status = Test_GSAMS_SetSearchParamsWithTwoServerInfo(
                                                indx,
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_uri,
                                                search_cfg,
                                                param_bag);
        }
        break;

        case GSAMS_TESTCASE_033:
        {
            status = Test_GSAMS_SetSearchParamsWithVODSource(
                                                indx,
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_uri,
                                                search_cfg,
                                                param_bag);
        }
        break;

        case GSAMS_TESTCASE_034:
        {
            status = Test_GSAMS_SetSearchParamsForDescendingOrder(
                                                indx,
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_uri,
                                                search_cfg,
                                                param_bag);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "Test_GSAMS_SetSearchParams", 
                "Default Case: Doesn't match any test case"));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParams", 
        "[indx][TC_id]::[%u][%u]--Exit",
        indx, g_test_gsams_search_input_params[indx].testcase_id));
    
    return (status);
}


/******************************************************************************
 * Function Name : Test_GSAMS_SetSearchParamsForEventTitles
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for event title.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle,
 *                 [in]SYSTEMSTRING_Handle  url_str_handle,
 *                 [in]SYSTEMSTRING_Handle  object_id_handle,
 *                 [in]GSA_SERVER_INFO_LIST *server_info
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMS_SetSearchParamsForEventTitles(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    uint32_t            upnp_status = UPNP_E_SUCCESS; 
    UPNP_PARAMETER_INFO parameter = {{0}};
    STATUS              status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsForEventTitles", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsams_search_input_params[indx].testcase_id));      

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 1;

        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DLNA;
        search_cfg->max_results_req                     = 50;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMS_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
		search_cfg->search_type                         = GSA_SEARCH_TYPE_NORMAL_SEARCH;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = GSA_SEARCH_SOURCE_DLNA;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);


        param_bag[1].type           = GSA_PARAM_TYPE_DLNA_ASSET_FLAG;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = g_test_gsams_search_input_params[indx].asset_flag;


        param_bag[2].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[2].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity       = GSA_PARAMETER_VALID;
        
        server_info->num_of_servers = 1;
        server_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DLNA;
        server_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].server_udnurl.string.system_string = url_str_handle;
        server_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].object_id.string.system_string = object_id_handle;
        
        param_bag[2].data.aggr_data.pData       = server_info;
        param_bag[2].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);         
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsForEventTitles",
        "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }
#if 0
    /* 
      * This Function sets the common parameters such as User-Agent, Accept-Language etc.
         * This is done only in TC_001 as only one initialization is enough for each client
      */
    if((GSAMS_TESTCASE_001 == g_test_gsams_search_input_params[indx].testcase_id))
    {
        sleep(30);
        sprintf((char *)(parameter.user_agent),"%s","NDS-Fusion-OS/2.4, UPnP/1.0, Yes MediaShare - NDS, 160-3086718323-56");
        upnp_status = UpnpSetParameter(PARAMETER_TYPE_USER_AGENT, parameter);
        if(upnp_status !=UPNP_E_SUCCESS)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSAMS_SetSearchParamsForEventTitles",
            "<<<<< UpnpSetParameter FAILED >>>>>"));
            
            status = NOT_OK;           
        }
    }
#endif
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_GSAMS_SetSearchParamsForEventTitles",
    "[indx][TC_id][status]::[%u][%u][%u]--Exit",
    indx, g_test_gsams_search_input_params[indx].testcase_id, status));    

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSAMS_SetSearchParamsWithoutServerInfo
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation wihtout server information.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle,
 *                 [in]SYSTEMSTRING_Handle  url_str_handle,
 *                 [in]SYSTEMSTRING_Handle  object_id_handle,
 *                 [in]GSA_SERVER_INFO_LIST *server_info
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMS_SetSearchParamsWithoutServerInfo(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS              status = OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsWithoutServerInfo", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsams_search_input_params[indx].testcase_id));   

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 1;

        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DLNA;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMS_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = GSA_SEARCH_SOURCE_DLNA;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);


        param_bag[1].type           = GSA_PARAM_TYPE_DLNA_ASSET_FLAG;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = g_test_gsams_search_input_params[indx].asset_flag;


        param_bag[2].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[2].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity       = GSA_PARAMETER_VALID;
        
        server_info->num_of_servers = 1;
#if 0
        server_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DLNA;
        server_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].server_udnurl.string.system_string = url_str_handle;
        server_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].object_id.string.system_string = object_id_handle;
#endif      
        param_bag[2].data.aggr_data.pData       = server_info;
        param_bag[2].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);         
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsWithoutServerInfo",
        "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_GSAMS_SetSearchParamsWithoutServerInfo",
    "[indx][TC_id][status]::[%u][%u][%u]--Exit",
    indx, g_test_gsams_search_input_params[indx].testcase_id, status)); 

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSAMS_SetSearchParamsForHebrewLang
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for Hebrew language.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle,
 *                 [in]SYSTEMSTRING_Handle  url_str_handle,
 *                 [in]SYSTEMSTRING_Handle  object_id_handle,
 *                 [in]GSA_SERVER_INFO_LIST *server_info
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMS_SetSearchParamsForHebrewLang(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS              status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsForHebrewLang", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsams_search_input_params[indx].testcase_id));      

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 1;

        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DLNA;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMS_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_HEBREW;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_HEBREW);

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = GSA_SEARCH_SOURCE_DLNA;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);


        param_bag[1].type           = GSA_PARAM_TYPE_DLNA_ASSET_FLAG;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = g_test_gsams_search_input_params[indx].asset_flag;


        param_bag[2].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[2].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity       = GSA_PARAMETER_VALID;
        
        server_info->num_of_servers = 1;
        server_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DLNA;
        server_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].server_udnurl.string.system_string = url_str_handle;
        server_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].object_id.string.system_string = object_id_handle;
        
        param_bag[2].data.aggr_data.pData       = server_info;
        param_bag[2].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);         
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsForHebrewLang",
        "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_GSAMS_SetSearchParamsForHebrewLang",
    "[indx][TC_id][status]::[%u][%u][%u]--Exit",
    indx, g_test_gsams_search_input_params[indx].testcase_id, status));    

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSAMS_SetSearchParamsForCollapseEnabled
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for collapse enabled.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle,
 *                 [in]SYSTEMSTRING_Handle  url_str_handle,
 *                 [in]SYSTEMSTRING_Handle  object_id_handle,
 *                 [in]GSA_SERVER_INFO_LIST *server_info
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMS_SetSearchParamsForCollapseEnabled(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS              status = OK;    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsForCollapseEnabled", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsams_search_input_params[indx].testcase_id));      

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 1;

        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DLNA;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMS_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = true;
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = GSA_SEARCH_SOURCE_DLNA;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);


        param_bag[1].type           = GSA_PARAM_TYPE_DLNA_ASSET_FLAG;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = g_test_gsams_search_input_params[indx].asset_flag;


        param_bag[2].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[2].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity       = GSA_PARAMETER_VALID;
        
        server_info->num_of_servers = 1;
        server_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DLNA;
        server_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].server_udnurl.string.system_string = url_str_handle;
        server_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].object_id.string.system_string = object_id_handle;
        
        param_bag[2].data.aggr_data.pData       = server_info;
        param_bag[2].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);         
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsForCollapseEnabled",
        "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_GSAMS_SetSearchParamsForCollapseEnabled",
    "[indx][TC_id][status]::[%u][%u][%u]--Exit",
    indx, g_test_gsams_search_input_params[indx].testcase_id, status));    

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSAMS_SetSearchParamsWithTwoServerInfo
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation with two server information.
 *
 * Param         : [[in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle,
 *                 [in]SYSTEMSTRING_Handle  url_str_handle,
 *                 [in]SYSTEMSTRING_Handle  object_id_handle,
 *                 [in]GSA_SERVER_INFO_LIST *server_info
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMS_SetSearchParamsWithTwoServerInfo(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    SYSTEMSTRING_Handle url_str_handle2 = NULL;
    uint8_t             *url = (uint8_t *)"uuid:2d5c9213-a8cc-3842-981f-054ad4b80e75##http://10.201.148.183:42200/upnp/control/content_directory";
    STATUS              status = OK;    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsWithTwoServerInfo", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsams_search_input_params[indx].testcase_id));

    url_str_handle2 = Test_GSAMS_SearchCreateSysString(url);

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 1;

        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DLNA;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMS_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = GSA_SEARCH_SOURCE_DLNA;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);


        param_bag[1].type           = GSA_PARAM_TYPE_DLNA_ASSET_FLAG;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = g_test_gsams_search_input_params[indx].asset_flag;


        param_bag[2].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[2].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity       = GSA_PARAMETER_VALID;
        
        server_info->num_of_servers = 2;
        server_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DLNA;
        server_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].server_udnurl.string.system_string = url_str_handle;
        server_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].object_id.string.system_string = object_id_handle;

        server_info->server_info_list[1].search_source = GSA_SEARCH_SOURCE_DLNA;
        server_info->server_info_list[1].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[1].server_udnurl.string.system_string = url_str_handle2;
        server_info->server_info_list[1].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[1].object_id.string.system_string = object_id_handle;
        
        param_bag[2].data.aggr_data.pData       = server_info;
        param_bag[2].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);         
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsWithTwoServerInfo",
        "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_GSAMS_SetSearchParamsForEventTitles",
    "[indx][TC_id][status]::[%u][%u][%u]--Exit",
    indx, g_test_gsams_search_input_params[indx].testcase_id, status));    

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSAMS_SetSearchParamsWithVODSource
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation with VOD source
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle,
 *                 [in]SYSTEMSTRING_Handle  url_str_handle,
 *                 [in]SYSTEMSTRING_Handle  object_id_handle,
 *                 [in]GSA_SERVER_INFO_LIST *server_info
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMS_SetSearchParamsWithVODSource(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS              status = OK;    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsWithVODSource", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsams_search_input_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 1;

        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_VOD;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMS_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = GSA_SEARCH_SOURCE_VOD;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);


        param_bag[1].type           = GSA_PARAM_TYPE_DLNA_ASSET_FLAG;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_VOD;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = g_test_gsams_search_input_params[indx].asset_flag;


        param_bag[2].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[2].sources        = GSA_SEARCH_SOURCE_VOD;
        param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity       = GSA_PARAMETER_VALID;
        
        server_info->num_of_servers = 1;
        server_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_VOD;
        server_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].server_udnurl.string.system_string = url_str_handle;
        server_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].object_id.string.system_string = object_id_handle;
        
        param_bag[2].data.aggr_data.pData       = server_info;
        param_bag[2].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);         
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsWithTwoServerInfo",
        "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_GSAMS_SetSearchParamsForEventTitles",
    "[indx][TC_id][status]::[%u][%u][%u]--Exit",
    indx, g_test_gsams_search_input_params[indx].testcase_id, status));    

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSAMS_SetSearchParamsForDescendingOrder
 *
 * Description   : configure the search paramters to perfrom 
 *                 search operation for descending order
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle,
 *                 [in]SYSTEMSTRING_Handle  url_str_handle,
 *                 [in]SYSTEMSTRING_Handle  object_id_handle,
 *                 [in]GSA_SERVER_INFO_LIST *server_info
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMS_SetSearchParamsForDescendingOrder(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                SYSTEMSTRING_Handle url_str_handle,                                
                                SYSTEMSTRING_Handle  object_id_handle,
                                GSA_SERVER_INFO_LIST *server_info,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag)
{
    STATUS              status = OK;    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsForDescendingOrder", 
        "[indx][TC_id]::[%u][%u]--Entry",
        indx, g_test_gsams_search_input_params[indx].testcase_id));      

    if((search_cfg != NULL) && (param_bag != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.num_sources             = 1;

        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DLNA;
        search_cfg->max_results_req                     = 15;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMS_TIME_OUT_LIMIT;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string = sys_str_handle;     
        search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        search_cfg->is_collapse_disabled                = false;
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);

        param_bag[0].type                   = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                = GSA_SEARCH_SOURCE_DLNA;
        param_bag[0].operator               = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity               = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData   = search_cfg;
        param_bag[0].data.aggr_data.data_len= sizeof(GSA_SEARCH_CONFIGURATIONS);


        param_bag[1].type           = GSA_PARAM_TYPE_DLNA_ASSET_FLAG;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        param_bag[1].data.int_value = g_test_gsams_search_input_params[indx].asset_flag;


        param_bag[2].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[2].sources        = GSA_SEARCH_SOURCE_DLNA;
        param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[2].validity       = GSA_PARAMETER_VALID;
        
        server_info->num_of_servers = 1;
        server_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DLNA;
        server_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].server_udnurl.string.system_string = url_str_handle;
        server_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        server_info->server_info_list[0].object_id.string.system_string = object_id_handle;
        
        param_bag[2].data.aggr_data.pData       = server_info;
        param_bag[2].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);         
        
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_SetSearchParamsForDescendingOrder",
        "<<<<< invalid params for search_cfg & param_bag >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_GSAMS_SetSearchParamsForDescendingOrder",
    "[indx][TC_id][status]::[%u][%u][%u]--Exit",
    indx, g_test_gsams_search_input_params[indx].testcase_id, status));    

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSAMS_CloseAndDestroyHandles  
 *
 * Description   : Modularised function module to close search sessions and destroystring handles
 *                      and param bag handle
 *
 *                  [Steps]:
 *                   1) SYSTEMSTRING_Destroy is used to destroy string handles
 *                   2) GSA_API_SearchClose to close search session
 *                   3) GSA_PARAMMGR_API_ParameterBagDestroy to destroy param_bag_handle
 *
 * Param         : [in]SYSTEMSTRING_Handle sys_str_handle,
 *                          SYSTEMSTRING_Handle url_str_handle,
 *                          SYSTEMSTRING_Handle object_id_handle,
 *                          GSA_OPERATION_HANDLE search_handle,
 *                          GSA_PARAMETER_BAG param_bag_handle,
 *                          uint16_t indx
 * 
 * Return        : STATUS - OK/NOT_OK
 *****************************************************************************/
static STATUS Test_GSAMS_CloseAndDestroyHandles(
                                            SYSTEMSTRING_Handle sys_str_handle, 
                                            SYSTEMSTRING_Handle url_str_handle, 
                                            SYSTEMSTRING_Handle object_id_handle, 
                                            GSA_OPERATION_HANDLE search_handle,
                                            GSA_PARAMETER_BAG param_bag_handle,
                                            uint16_t indx)
{
    GSA_API_STATUS          gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_USER_COOKIE         user_ctx = 0;
    SYSTEM_STATUS           sys_status = 0;
    STATUS                  status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_CloseAndDestroyHandles", 
        "[indx][TC_id]::[%u][%u]--Entry\nsys_str_handle:[%u]\n url_str_handle:[%u]\n object_id_handle:[%u] search_handle:[%u]\nparam_bag_handle:[%u]",
        indx, g_test_gsams_search_input_params[indx].testcase_id,
        sys_str_handle, url_str_handle, object_id_handle, search_handle, param_bag_handle));

    /* destroy system string for sys_str_handle */
    if(SYSTEMSTRING_NULL_HANDLE != sys_str_handle)
    {            
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, sys_str_handle:[%u], sys_status:[%u]",
                sys_str_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* destroy system string for url_string_handle */
    if(SYSTEMSTRING_NULL_HANDLE != url_str_handle)
    {
        sys_status = SYSTEMSTRING_Destroy(url_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, url_str_handle:[%u], sys_status:[%u]",
                url_str_handle, sys_status));
            status = NOT_OK;
        }
    }
    /* destroy system string for object_id_handle */
    if(SYSTEMSTRING_NULL_HANDLE != object_id_handle)
    {
        sys_status = SYSTEMSTRING_Destroy(object_id_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, object_id_handle:[%u], sys_status:[%u]",
                object_id_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* close search */
    if(TEST_GSAMS_OPERATION_INVALID_HANDLE != search_handle)
    {
        /* user ctx for search close */
        g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_CloseAndDestroyHandles", "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(
                        search_handle, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSAMS_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_CloseAndDestroyHandles", 
                "<<<<< search close FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                search_handle,
                gsa_status));
            status = NOT_OK;
        }
        
        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_CloseAndDestroyHandles", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
    }

    /* destroy param bag */
    if(TEST_GSAMS_OPERATION_INVALID_HANDLE != param_bag_handle)
    {        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_CloseAndDestroyHandles", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_CloseAndDestroyHandles", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[%u], gsa_status:[%u]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_CloseAndDestroyHandles", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsams_search_input_params[indx].testcase_id, status));

    return(status);
}


/******************************************************************************
 * Function Name : Test_GSAMS_CloseInLoopAndDestroyHandles  
 *
 * Description   : Modularised function module to close search sessions and destroystring handles
 *                      and param bag handle
 *
 *                  [Steps]:
 *                   1) SYSTEMSTRING_Destroy is used to destroy string handles
 *                   2) GSA_API_SearchClose to close search sessions in loop
 *                   3) GSA_PARAMMGR_API_ParameterBagDestroy to destroy param_bag_handle
 *
 * Param         : [in]SYSTEMSTRING_Handle sys_str_handle,
 *                          SYSTEMSTRING_Handle url_str_handle,
 *                          SYSTEMSTRING_Handle object_id_handle,
 *                          GSA_OPERATION_HANDLE search_handle,
 *                          GSA_PARAMETER_BAG param_bag_handle,
 *                          uint16_t indx
 * 
 * Return        : STATUS - OK/NOT_OK
 *****************************************************************************/
static STATUS Test_GSAMS_CloseInLoopAndDestroyHandles(
                                            SYSTEMSTRING_Handle sys_str_handle, 
                                            SYSTEMSTRING_Handle url_str_handle, 
                                            SYSTEMSTRING_Handle object_id_handle, 
                                            GSA_OPERATION_HANDLE *search_handle,
                                            GSA_PARAMETER_BAG param_bag_handle,
                                            uint16_t indx,
                                            uint32_t search_loop_indx)
{
    GSA_API_STATUS          gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_USER_COOKIE         user_ctx = 0;
    SYSTEM_STATUS           sys_status = 0;
    STATUS                  status = OK;
    uint8_t                 loop_cnt = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_CloseInLoopAndDestroyHandles", 
        "Entry"));

    /* destroy system string for sys_str_handle */
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {            
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_CloseInLoopAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, sys_str_handle:[%u], sys_status:[%u]",
                sys_str_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* destroy system string for url_string_handle */
    if(url_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(url_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_CloseInLoopAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, url_str_handle:[%u], sys_status:[%u]",
                url_str_handle, sys_status));
            status = NOT_OK;
        }
    }
    /* destroy system string for object_id_handle */
    if(object_id_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(object_id_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_CloseInLoopAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, object_id_handle:[%u], sys_status:[%u]",
                object_id_handle, sys_status));
            status = NOT_OK;
        }
    }
    /********************************** CLOSE SEARCH***************************/
    /* user ctx for search close */
    g_test_gsams_tc_user_ctx.testcase_id = 
            g_test_gsams_search_input_params[indx].testcase_id;
    g_test_gsams_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsams_search_input_params[indx].expctd_close_callbk_st;

    user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

    loop_cnt = 0;
    while(loop_cnt < search_loop_indx)
    {
        if(search_handle[loop_cnt] != TEST_GSAMS_OPERATION_INVALID_HANDLE)
        {
            /* close search */
             DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_GSAMS_CloseInLoopAndDestroyHandles", 
             "GSA_API_SearchClose called for search_handle - [%u]",
             search_handle[loop_cnt]));
                               
             gsa_status = GSA_API_SearchClose(
                             search_handle[loop_cnt], 
                             (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSAMS_SearchCloseCallbck, 
                             user_ctx);
             if(gsa_status != GSA_API_STATUS_OK)
             {
                 DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                 "Test_GSAMS_CloseInLoopAndDestroyHandles", 
                 "<<<<< search close FAILED,Iteration [%u] search_handle:[%u], gsa_status:[%u]", 
                 loop_cnt, search_handle[loop_cnt], gsa_status));
                 
                 status = NOT_OK;
                 break;
             }
             /* pend till close callback is called OR till set timeout value */
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
        }
        loop_cnt++;
    }
   
    /* destroy param bag */
    if(param_bag_handle != TEST_GSAMS_OPERATION_INVALID_HANDLE)
    {        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_CloseInLoopAndDestroyHandles", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_CloseAndDestroyHandles", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[%u], gsa_status:[%u]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
     "Test_GSAMS_CloseInLoopAndDestroyHandles", 
     "Exit"));
    return status;
}

/******************************************************************************
 * Function Name : Test_GSAMS_SearchPrintSystemString  
 *
 * Description   : This function gets the system string
 *
 *                  [Steps]:
 *                   1) SYSTEMSTRING_GetBytes API is called with system string handle 
 *                       to get system string appropriate to handle
 *
 * Param         : [in]GSA_SYSTEM_STRING system_string handle,
 * 
 * Return        : Pointer to the system string
 *****************************************************************************/
static uint8_t * Test_GSAMS_SearchPrintSystemString(GSA_SYSTEM_STRING system_string)
{
    uint32_t act_len = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintSystemString", 
        "Entry"));

    memset(g_test_gsams_search_buf,0x0,TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF); 

    SYSTEMSTRING_GetBytes(system_string,
                          SYSTEMSTRING_ENCODING_UNCHANGED,
                          TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF,
                          &act_len,
                          g_test_gsams_search_buf);

    g_test_gsams_search_buf[act_len+1]='\0';

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintSystemString", 
        "Exit"));
    return (g_test_gsams_search_buf);
}

/******************************************************************************
 * Function Name : Test_GSAMS_SearchPrintExtendedInfo  
 *
 * Description   : This function is used to print the param bag fields
 *
 *                  [Steps]:
 *                   1) GSA_PARAMMGR_API_ParameterBagGetParameter is called with properly set 
 *                       param bag values
 *                   2) SYSTEMSTRING_GetBytes pass the required handle to the values set in param bag
 *
 * Param         : [in]GSA_RESULT_EXT_FIELD_PARAMETER_BAG criteria_bag
 * 
 * Return        : Void
 *****************************************************************************/
static void Test_GSAMS_SearchPrintExtendedInfo(GSA_RESULT_EXT_FIELD_PARAMETER_BAG criteria_bag)
{
    uint8_t buf[TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF] = {0};
    GSA_PARAMETER_BAG_PARAMETER param_bag_param = {0};
    GSA_LOCATOR  loc = {0};
    uint32_t act_len = 0, str_len = 0;
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    
    param_bag_param.type = GSA_RESULT_PARAM_TYPE_DLNA_PARENT_ID;
    param_bag_param.validity  = GSA_PARAMETER_INVALID;
    param_bag_param.sources = GSA_SEARCH_SOURCE_DLNA;

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintExtendedInfo", 
        "\tEntry *** FROM PARAM BAG *** \n"));
        
    gsa_status = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &param_bag_param, 1);
    if(gsa_status != GSA_API_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchPrintExtendedInfo", 
            "Parent ID is not set"));
    }
    else
    {
        memset(buf, 0x0, TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF);
        if(param_bag_param.data.string_data.string.system_string != NULL)
        {
            SYSTEMSTRING_GetBytes(param_bag_param.data.string_data.string.system_string,
                                    SYSTEMSTRING_ENCODING_UNCHANGED,
                                    TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF,
                                    &act_len,
                                    buf);
            buf[act_len+1]='\0';
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintExtendedInfo", 
                "Parent ID : %s\n", buf));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintExtendedInfo", 
                "Parent ID system string is NULL"));
        }
    }

    param_bag_param.type = GSA_RESULT_PARAM_TYPE_ICON_URL;
    param_bag_param.validity  = GSA_PARAMETER_INVALID;
    param_bag_param.sources = GSA_SEARCH_SOURCE_DLNA;
    param_bag_param.data.aggr_data.pData = &loc;
    param_bag_param.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        
    gsa_status = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &param_bag_param, 1);
    if(gsa_status != GSA_API_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintExtendedInfo", 
                "ICON URL not set"));
    }
    else
    {
        if(loc.locator.locator_handle != 0)
        {
            if (SYSTEMLOCATOR_GetSize(loc.locator.locator_handle, &str_len)
                    == SYSTEMLOCATOR_STATUS_OK)
            {
                    if (SYSTEMLOCATOR_GetStringProperty(
                            loc.locator.locator_handle,
                            SYSTEMLOCATOR_PROPID_S_URI,
                            str_len,
                            (uint8_t *)buf) == SYSTEMLOCATOR_STATUS_OK)
                    {    
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMS_SearchPrintExtendedInfo", 
                            "ICON URI : %s", buf));
                    }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMS_SearchPrintExtendedInfo", 
                    "SYSTEMLOCATOR_GetSize failed for ICON URI"));
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintExtendedInfo", 
                "ICON URI locator handle is NULL"));
        }
    }

    memset(&loc, 0x00, sizeof(GSA_LOCATOR));
    param_bag_param.type = GSA_RESULT_PARAM_TYPE_ALBUMART_URL;
    param_bag_param.validity  = GSA_PARAMETER_INVALID;
    param_bag_param.sources = GSA_SEARCH_SOURCE_DLNA;
    param_bag_param.data.aggr_data.pData = &loc;
    param_bag_param.data.aggr_data.data_len = sizeof(GSA_LOCATOR);
        
    gsa_status = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &param_bag_param, 1);
    if(gsa_status != GSA_API_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintExtendedInfo", 
                "Thumbnail URL not set"));
    }
    else
    {
        if(loc.locator.locator_handle != 0)
        {
            if (SYSTEMLOCATOR_GetSize(loc.locator.locator_handle, &str_len)
                    == SYSTEMLOCATOR_STATUS_OK)
            {
                if (SYSTEMLOCATOR_GetStringProperty(
                        loc.locator.locator_handle,
                        SYSTEMLOCATOR_PROPID_S_URI,
                        str_len,
                        (uint8_t *)buf) == SYSTEMLOCATOR_STATUS_OK)
                {    
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_GSAMS_SearchPrintExtendedInfo", 
                        "Thumbnail URI : %s\n", buf));
                    
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMS_SearchPrintExtendedInfo", 
                    "SYSTEMLOCATOR_GetSize failed\n"));
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintExtendedInfo", 
                "Thumbnail URI locator handle is NULL"));
        }
    }
    
    param_bag_param.type = GSA_RESULT_PARAM_TYPE_DLNA_TIME;
    param_bag_param.validity  = GSA_PARAMETER_INVALID;
    param_bag_param.sources = GSA_SEARCH_SOURCE_DLNA;
        
    gsa_status = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &param_bag_param, 1);
    if(gsa_status != GSA_API_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchPrintExtendedInfo", "TIME not set"));
    }
    else
    {
        memset(buf, 0x0, TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF);
        if(param_bag_param.data.string_data.string.system_string != NULL)
        {
        SYSTEMSTRING_GetBytes(param_bag_param.data.string_data.string.system_string,
                                SYSTEMSTRING_ENCODING_UNCHANGED,
                                TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF,
                                &act_len,
                                buf);
        buf[act_len+1]='\0';
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
           "Test_GSAMS_SearchPrintExtendedInfo", "TIME : %s", buf));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintExtendedInfo", 
                "TIME system string us NULL"));
        }
    }

     /*Get rating*/
    param_bag_param.type                       = GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT;
    param_bag_param.validity                   = GSA_PARAMETER_VALID;
    param_bag_param.sources                    = GSA_SEARCH_SOURCE_DLNA;
    param_bag_param.data.int_value             = 0;

        
    gsa_status = GSA_PARAMMGR_API_ParameterBagGetParameter(criteria_bag, &param_bag_param, 1);
    if(gsa_status != GSA_API_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchPrintExtendedInfo", 
            "Rating not set"));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintExtendedInfo", 
                "Rating = %u\n",param_bag_param.data.int_value));

    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintExtendedInfo", 
        "Exit"));
}


/******************************************************************************
 * Function Name : Test_GSAMS_SearchPrintImage  
 *
 * Description   : This function is used to print the DLNA image asset properties
 *
 *                  [Steps]:
 *                   1) Test_GSAMS_SearchPrintSystemString is called with proper handle
 *                       to get the required system string values
 *
 * Param         : [in]GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET image_asset_prop
 * 
 * Return        : Void
 *****************************************************************************/
static void Test_GSAMS_SearchPrintImage(GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET* image_asset_prop)
{
    GSA_DLNA_OBJECT_LOCATOR* pLocator = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintImage", 
        "Entry"));
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintImage","Result name:%s",
        Test_GSAMS_SearchPrintSystemString(image_asset_prop->result_name.string.system_string)));
        
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintImage","Sort name:%s\n",
        Test_GSAMS_SearchPrintSystemString(image_asset_prop->sort_name.string.system_string)));
    
    if(image_asset_prop->locator.locator.aggr_id.data_len > 0)
    {
        pLocator = image_asset_prop->locator.locator.aggr_id.pData;
        if(pLocator->object_id.string.system_string != NULL)
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
               "Test_GSAMS_SearchPrintImage","object ID:%s\n",
               Test_GSAMS_SearchPrintSystemString(pLocator->object_id.string.system_string)));
        }
        
        if(pLocator->server_udn.string.system_string != NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintImage","server UDN:%s\n",
                Test_GSAMS_SearchPrintSystemString(pLocator->server_udn.string.system_string)));
        }
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintImage","Date:%u\n", image_asset_prop->date));

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintImage", 
        "Exit"));
}


/******************************************************************************
 * Function Name : Test_GSAMS_SearchPrintImageData  
 *
 * Description   : This function is used to print the DLNA image data
 *
 *                  [Steps]:
 *                   1) It internally makes use of Test_GSAMS_SearchPrintImage 
 *                       Test_GSAMS_SearchPrintExtendedInfo
 *
 * Param         : [in]GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT* image_ext
 * 
 * Return        : Void
 *****************************************************************************/
static void Test_GSAMS_SearchPrintImageData(GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET_EXT* image_ext)
{                                            
    GSA_RESULT_ELEMENT_DLNA_IMAGE_ASSET* image_asset_prop = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintImageData", 
        "Entry"));
    image_asset_prop = &image_ext->image_asset_prop;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintImageData","***** IMAGE DATA START *****"));

    Test_GSAMS_SearchPrintImage(image_asset_prop);
    Test_GSAMS_SearchPrintExtendedInfo(image_ext->extended_info);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintImage","***** IMAGE DATA END *****"));

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintImageData", 
        "Exit"));
}

/******************************************************************************
 * Function Name : Test_GSAMS_SearchPrintVideo  
 *
 * Description   : This function is used to print the DLNA video data
 *
 *                  [Steps]:
 *                   1) It internally makes use of Test_GSAMS_SearchPrintImage 
 *
 * Param         : [in]GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET* video_asset_prop
 *
 * Return        : Void
 *****************************************************************************/
static void Test_GSAMS_SearchPrintVideo(GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET* video_asset_prop)
{
    uint8_t buf[TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF]={0};
    GSA_DLNA_OBJECT_LOCATOR* pLocator = NULL;
    uint8_t loop_cnt = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintVideo", 
        "Entry"));
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
    "Test_GSAMS_SearchPrintVideo","Result name:%s",
    Test_GSAMS_SearchPrintSystemString(video_asset_prop->result_name.string.system_string)));
        
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
      "Test_GSAMS_SearchPrintVideo","Sort name:%s",
      Test_GSAMS_SearchPrintSystemString(video_asset_prop->sort_name.string.system_string)));
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintVideo","No of directors:%u", 
        video_asset_prop->nb_directors));
    
    for(loop_cnt = 0; loop_cnt < video_asset_prop->nb_directors; loop_cnt++)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
          "Test_GSAMS_SearchPrintVideo","Director[%u] name: %s",
          loop_cnt,Test_GSAMS_SearchPrintSystemString(video_asset_prop->pDirectors[loop_cnt].string.system_string)));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
      "Test_GSAMS_SearchPrintVideo","Nb of actors:%u", 
      video_asset_prop->nb_actors));
    for(loop_cnt = 0; loop_cnt < video_asset_prop->nb_actors; loop_cnt++)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
          "Test_GSAMS_SearchPrintVideo","Actor[%u] name: %s",
          loop_cnt,Test_GSAMS_SearchPrintSystemString(video_asset_prop->pActors[loop_cnt].string.system_string)));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
    "Test_GSAMS_SearchPrintVideo","Nb of Genres:%u", video_asset_prop->nb_genres));
    for(loop_cnt = 0; loop_cnt < video_asset_prop->nb_genres; loop_cnt++)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
          "Test_GSAMS_SearchPrintVideo","Actor[%u] name: %s",
          loop_cnt,Test_GSAMS_SearchPrintSystemString(video_asset_prop->pGenres[loop_cnt].string.system_string)));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
    "Test_GSAMS_SearchPrintVideo","Episode:%u", video_asset_prop->episode));


    SYSTEMLOCATOR_GetStringProperty(video_asset_prop->thumbnail.locator.locator_handle,
                                                      SYSTEMLOCATOR_PROPID_S_URI,
                                                      TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF,
                                                      buf);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
    "Test_GSAMS_SearchPrintVideo","Thumbnail URI:%s", buf));
   
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
    "Test_GSAMS_SearchPrintVideo","Synopsis:%s",
    Test_GSAMS_SearchPrintSystemString(video_asset_prop->synopsis.string.system_string)));
  
    if(video_asset_prop->locator.locator.aggr_id.data_len > 0)
    {
        pLocator = video_asset_prop->locator.locator.aggr_id.pData;
        if(pLocator->object_id.string.system_string != NULL)
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
             "Test_GSAMS_SearchPrintVideo","object ID:%s",
             Test_GSAMS_SearchPrintSystemString(pLocator->object_id.string.system_string)));
        }
        
        if(pLocator->server_udn.string.system_string != NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchPrintVideo","server UDN:%s",
            Test_GSAMS_SearchPrintSystemString(pLocator->server_udn.string.system_string)));
        }
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
    "Test_GSAMS_SearchPrintVideo","Duration:%u \t Date:%u\n", 
    video_asset_prop->duration, video_asset_prop->date));

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintVideo", 
        "Exit"));
}

/******************************************************************************
 * Function Name : Test_GSAMS_SearchPrintVideoData  
 *
 * Description   : This function is used to print the DLNA video data
 *
 *                  [Steps]:
 *                   1) It internally makes use of 
 *                       Test_GSAMS_SearchPrintVideo
 *                       Test_GSAMS_SearchPrintExtendedInfo 
 *
 * Param         : [in]GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT* video_ext
 *
 * Return        : Void
 *****************************************************************************/
static void Test_GSAMS_SearchPrintVideoData(GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET_EXT* video_ext)
{                                            
    GSA_RESULT_ELEMENT_DLNA_VIDEO_ASSET* video_asset_prop = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintVideoData", 
        "Entry"));
    video_asset_prop = &video_ext->video_asset_prop;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
    "Test_GSAMS_SearchPrintVideoData","******** VIDEO DATA START ********"));

    Test_GSAMS_SearchPrintVideo(video_asset_prop);
    Test_GSAMS_SearchPrintExtendedInfo(video_ext->extended_info);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
    "Test_GSAMS_SearchPrintVideoData","******** VIDEO DATA END *********"));

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintVideoData", 
        "Exit"));
}

/******************************************************************************
 * Function Name : Test_GSAMS_SearchPrintAudioData  
 *
 * Description   : This function is used to print the DLNA Audio data
 *
 *                  [Steps]:
 *                   1) It internally makes use of 
 *                       Test_GSAMS_SearchPrintAudio
 *                       Test_GSAMS_SearchPrintExtendedInfo 
 *
 * Param         : [in]GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT* audio_ext
 *
 * Return        : Void
 *****************************************************************************/
static void Test_GSAMS_SearchPrintAudioData(GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET_EXT* audio_ext)
{                               
    GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET* audio_asset_prop = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudioData", 
        "Entry"));
    audio_asset_prop = &audio_ext->audio_asset_prop;

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudioData","******** AUDIO DATA START ********"));

    Test_GSAMS_SearchPrintAudio(audio_asset_prop);    
    Test_GSAMS_SearchPrintExtendedInfo(audio_ext->extended_info);

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudioData","******** AUDIO DATA END ********"));

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudioData", 
        "Exit"));
}

/******************************************************************************
 * Function Name : Test_GSAMS_SearchPrintAudio
 *
 * Description   : This function is used to print the DLNA Audio asset 
 *
 *                  [Steps]:
 *                   1) It internally makes use of 
 *                       Test_GSAMS_SearchPrintSystemString
 *
 * Param         : [in]GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET* audio_asset_prop
 *
 * Return        : Void
 *****************************************************************************/
static void Test_GSAMS_SearchPrintAudio(GSA_RESULT_ELEMENT_DLNA_AUDIO_ASSET* audio_asset_prop)
{
    uint8_t buf[TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF]={0};
    GSA_DLNA_OBJECT_LOCATOR* pLocator = NULL;
    uint8_t loop_cnt = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio", 
        "Entry"));
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio","Result name:%s\n",
        Test_GSAMS_SearchPrintSystemString(audio_asset_prop->title.string.system_string)));

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio","Sort name:%s",
        Test_GSAMS_SearchPrintSystemString(audio_asset_prop->sort_name.string.system_string)));
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio","Composer:%s",
        Test_GSAMS_SearchPrintSystemString(audio_asset_prop->composer.string.system_string)));
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio","No of albums:%u", 
        audio_asset_prop->nb_albums));
    
    for(loop_cnt = 0; loop_cnt < audio_asset_prop->nb_albums; loop_cnt++)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchPrintAudio","Album[%u] name: %s",
            loop_cnt,Test_GSAMS_SearchPrintSystemString(audio_asset_prop->pAlbums[loop_cnt].string.system_string)));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio","Nb of Artists:%u", 
        audio_asset_prop->nb_artists));
    
    for(loop_cnt = 0; loop_cnt < audio_asset_prop->nb_artists; loop_cnt++)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchPrintAudio","Artists[%u] name: %s",
            loop_cnt,
            Test_GSAMS_SearchPrintSystemString(audio_asset_prop->pArtists[loop_cnt].string.system_string)));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio","Nb of Genres:%u", 
        audio_asset_prop->nb_genres));
    for(loop_cnt = 0; loop_cnt < audio_asset_prop->nb_genres; loop_cnt++)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchPrintAudio","Actor[%u] name: %s",
            loop_cnt,
            Test_GSAMS_SearchPrintSystemString(audio_asset_prop->pGenres[loop_cnt].string.system_string)));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio","Nb of Songs:%u\n", 
        audio_asset_prop->nb_songs));
    
    for(loop_cnt = 0; loop_cnt < audio_asset_prop->nb_songs; loop_cnt++)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_SearchPrintAudio","songs[%u] name: %s",
            loop_cnt,
            Test_GSAMS_SearchPrintSystemString(audio_asset_prop->pSongs[loop_cnt].string.system_string)));
    }              

    SYSTEMLOCATOR_GetStringProperty(audio_asset_prop->album_art.locator.locator_handle,
                                                      SYSTEMLOCATOR_PROPID_S_URI,
                                                      TEST_GSAMS_NO_ELEMENTS_SEARCH_BUF,
                                                      buf);

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio","ALBUM ART URI:%s", buf));

    if(audio_asset_prop->locator.locator.aggr_id.data_len > 0)
    {
        pLocator = audio_asset_prop->locator.locator.aggr_id.pData;
        if(pLocator->object_id.string.system_string != NULL)
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
               "Test_GSAMS_SearchPrintAudio","object ID:%s",
               Test_GSAMS_SearchPrintSystemString(pLocator->object_id.string.system_string)));
        }
        
        if(pLocator->server_udn.string.system_string != NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintAudio","server UDN:%s",
                Test_GSAMS_SearchPrintSystemString(pLocator->server_udn.string.system_string)));
        }
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio","Duration:%u and Date:%u", 
        audio_asset_prop->duration, audio_asset_prop->date));

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintAudio", 
        "Exit"));
}

#if 0 /* GK: Not used at present */
/******************************************************************************
 * Function Name : Test_GSAMS_SearchPrintContainer
 *
 * Description   : This function is used to print the DLNA container
 *
 *                  [Steps]:
 *                   1) It internally makes use of 
 *                       Test_GSAMS_SearchPrintSystemString
 *
 * Param         : [in]GSA_RESULT_ELEMENT_DLNA_CONTAINER* container_asset_prop
 *
 * Return        : Void
 *****************************************************************************/
static void Test_GSAMS_SearchPrintContainer(GSA_RESULT_ELEMENT_DLNA_CONTAINER* container_asset_prop)
{
    GSA_DLNA_OBJECT_LOCATOR* pLocator = NULL;
	container_asset_prop = container_asset_prop;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintContainer", 
        "Entry"));
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintContainer","******** CONTAINER DATA START ********"));

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintContainer","Result name:%s",
        Test_GSAMS_SearchPrintSystemString(container_asset_prop->result_name.string.system_string)));
        
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintContainer","Sort name:%s",
        Test_GSAMS_SearchPrintSystemString(container_asset_prop->sort_name.string.system_string)));
         
    if(container_asset_prop->locator.locator.aggr_id.data_len > 0)
    {
        pLocator = container_asset_prop->locator.locator.aggr_id.pData;
        if(pLocator->object_id.string.system_string != NULL)
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
               "Test_GSAMS_SearchPrintContainer","object ID:%s",
               Test_GSAMS_SearchPrintSystemString(pLocator->object_id.string.system_string)));
        }
        
        if(pLocator->server_udn.string.system_string != NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_SearchPrintContainer","server UDN:%s",
                Test_GSAMS_SearchPrintSystemString(pLocator->server_udn.string.system_string)));
        }
        #if 0
        if(pLocator->res_url.string.system_string != NULL)
        {
            printf("Resource URL:%s\n",Test_GSAMS_SearchPrintSystemString(pLocator->res_url.string.system_string));
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
    "Test_GSAMS_SearchPrintContainer","******** CONTAINER DATA START ********"));
        }
        #endif
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintContainer","child_count:%u and searchable:%u", 
        container_asset_prop->child_count,container_asset_prop->searchable));

     Test_GSAMS_SearchPrintExtendedInfo(container_asset_prop->extended_info);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintContainer","******** CONTAINER DATA END ********"));

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchPrintContainer", 
        "Exit"));
}
#endif

/******************************************************************************
 * Function Name : Test_GSAMS_SearchCreateSysString
 *
 * Description   : This function is for creating the system string for ENG language
 *
 *                  [Steps]:
 *                   
 * Param         : [in]uint8_t *
 *
 * Return        : SYSTEMSTRING_Handle
 *****************************************************************************/
static SYSTEMSTRING_Handle Test_GSAMS_SearchCreateSysString(uint8_t* val)
{
    GSA_SYSTEM_STRING sys_str = NULL;
    uint32_t str_actual_length = 0;
    uint8_t  buff[100] = {0};
    uint8_t  loop_cnt = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchCreateSysString", 
        "Entry"));
    SYSTEMSTRING_Create(val, strlen((const char *)val), SYSTEMSTRING_ENCODING_UTF8, SYSTEMLANG_TO_NUMBER('e', 'n', 'g'), true, &sys_str);
    SYSTEMSTRING_GetBytes(sys_str,SYSTEMSTRING_ENCODING_UNCHANGED, strlen((const char *)val),
                                        &str_actual_length, 
                                        buff);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_SearchSystemStringCreate", 
        "SYSTEMSTRING_GetBytes for I/P str,, str len:[%u], str_actual_length:[%u], buff:[",
        strlen((const char *)val), str_actual_length));
    for(loop_cnt = 0; loop_cnt < 100; loop_cnt++)
    {
        printf("%c", buff[loop_cnt]);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchCreateSysString", 
        "Created System String is:[0x%x]",sys_str));

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchCreateSysString", 
        "Exit"));
    return (sys_str);
}

/******************************************************************************
 * Function Name : Test_GSAMS_SearchCreateSysStringForHebrew
 *
 * Description   : This function is for creating the system string for HEBREW language
 *
 *                  [Steps]:
 *                   
 *
 * Param         : [in]uint8_t *
 *
 * Return        : SYSTEMSTRING_Handle
 *****************************************************************************/
static SYSTEMSTRING_Handle Test_GSAMS_SearchCreateSysStringForHebrew(uint8_t* val)
{
    GSA_SYSTEM_STRING sys_str = NULL;
    uint32_t str_actual_length = 0;
    uint8_t  buff[100] = {0};
    uint8_t  loop_cnt = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchCreateSysStringForHebrew", 
        "Entry"));
    
    SYSTEMSTRING_Create(val, strlen((const char *)val), SYSTEMSTRING_ENCODING_UTF8, 
                        SYSTEMLANG_TO_NUMBER('h', 'e', 'b'), true, &sys_str);
    SYSTEMSTRING_GetBytes(sys_str,SYSTEMSTRING_ENCODING_UNCHANGED, 
                          strlen((const char *)val),
                          &str_actual_length, 
                          buff);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMS_SearchCreateSysStringForHebrew", 
        "SYSTEMSTRING_GetBytes for I/P str,, str len:[%u], str_actual_length:[%u], buff:[",
        strlen((const char *)val), str_actual_length));
    for(loop_cnt = 0; loop_cnt < 100; loop_cnt++)
    {
        printf("%c", buff[loop_cnt]);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "Test_GSAMS_SearchCreateSysStringForHebrew", 
    "Created System String is:[%s]",sys_str));

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_SearchCreateSysStringForHebrew", 
        "Exit"));
    return (sys_str);
}

/******************************************************************************
* Function Name : Test_GSAMS_DiscSetParambagValues
*
* Description   : Set parameters for device discovery                
*
* Param         : [OUT]PARAMBAG_PARAMETER_BAG *param_bag
*
* Return        : PARAMBAG_STATUS_OK / PARAMBAG_STATUS_NOT_OK
*
*****************************************************************************/
static PARAMBAG_API_STATUS Test_GSAMS_DiscSetParambagValues(PARAMBAG_PARAMETER_BAG * param_bag)
{
    PARAMBAG_API_STATUS     parambag_status     = PARAMBAG_STATUS_NOT_OK;
    UBYTE                   indx                = 0;
    PARAMBAG_BAG_PARAMETER  discovery_params[4] = {{0}};
    NAV_DEVICE_FILTER       device_filter       = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_DiscSetParambagValues", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMS_DiscSetParambagValues",
                "!!!!!PASSING NULL param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMS_DiscSetParambagValues",
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]",
                parambag_status));
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        device_filter.number_of_device_filters        = 1;
        memcpy(device_filter.device_filters[0].string, TEST_GSAMS_FILTER_STRING, sizeof(TEST_GSAMS_FILTER_STRING));
        device_filter.device_filters[0].string_len    = sizeof(TEST_GSAMS_FILTER_STRING);

        /* add the device type */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = (PARAMBAG_ULONG)DLNA_DISCOVER_DMS;
        indx++;

        /* add the device type */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* add the timeout value */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = TEST_GSAMS_DISCOVERY_DELAY / 100;
        indx++;

        /* add the timeout value */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        discovery_params[indx].data.aggr_data.data     = (void *)&device_filter;
        discovery_params[indx].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
        indx++;

        /* Set the parambag with device discovery params */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag,
                                                    discovery_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMS_DiscSetParambagValues",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]",
                parambag_status));
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_DiscSetParambagValues",
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_GSAMS_DeviceDiscoveryCallBack()
*
*  Description     : Call function for device discovery
*
*  Parameters      : [OUT]  NAV_OPERATION_HANDLE      discovery_session_handle
*                    [OUT]  NAV_ULONG                 device_number
*                    [OUT]  NAV_DEVICE_NOTIFY_TYPE    ntfy_type
*                    [OUT]  NAV_API_TYPE              api_type
*                    [OUT]  NAV_USHORT                upnp_error_code
*
*  Returns         : None
*
*******************************************************************************/
static NAV_API_STATUS Test_GSAMS_DeviceDiscoveryCallBack(
                            NAV_OPERATION_HANDLE      discovery_session_handle,
                            NAV_ULONG                 device_number,
                            NAV_DEVICE_NOTIFY_TYPE    ntfy_type,
                            NAV_API_TYPE              api_type,
                            NAV_USHORT                upnp_error_code)
{
    if(device_number != 0)
    {
        g_test_gsams_device_count++;
    }

    printf("\n<<<<<<<<<<<<<<<<<<<<<<<< DISCOVERY CALL BACK FUNC >>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
    printf("\t discovery_session_handle = [%lu]\n", discovery_session_handle);
    printf("\t device_number            = [%lu]\n", device_number);
    printf("\t api_type                 = [%u]\n",  api_type);
    printf("\t ntfy_type                = [%u]\n",  ntfy_type);
    printf("\t upnp_error_code          = [%u]\n",  upnp_error_code);
    printf("<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
}

/*******************************************************************************
*
*  Function Name   : Test_GSAMS_DiscPropertiesCallBack()
*
*  Description     : Callback function to get session props for list request
*
*  Parameters      : [OUT]  NAV_SESSION_TYPE        session_type,
*                    [OUT]  NAV_OPERATION_HANDLE    session_handle,
*                    [OUT]  NAV_SESSION_PROPERTY    *properties,
*                    [OUT]  NAV_USHORT              num_properties_requested
*
*  Returns         : None
*
*******************************************************************************/
static NAV_API_STATUS Test_GSAMS_DiscPropertiesCallBack(
                            NAV_SESSION_TYPE        session_type,
                            NAV_OPERATION_HANDLE    session_handle,
                            NAV_SESSION_PROPERTY    *properties,
                            NAV_USHORT              num_properties_requested)
{
    g_test_gsams_properties_list =  num_properties_requested;

    if(NULL != properties)
    {
        printf("\n<<<<<<<<<<<<<<<<<<<<<<<< PROPERTIES CALL BACK FUNC >>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
        printf("\t session_type             = [%u]\n",  session_type);
        printf("\t session_handle           = [%lu]\n", session_handle);
        printf("\t num_properties_requested = [%u]\n",  num_properties_requested);
        printf("\t query_status             = [%u]\n",  properties->status);
        printf("<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
    }

    CoreDroidSemPost();
}

/*******************************************************************************
*
*  Function Name   : Test_GSAMS_DiscoverMediashareServers()
*
*  Description     : Function to start device discovery
*
*  Parameters      : [IN] NAV_OPERATION_HANDLE     *discovery_handle,
*                    [IN] PARAMBAG_PARAMETER_BAG   *param_bag
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_GSAMS_DiscoverMediashareServers(
                                     NAV_OPERATION_HANDLE   *discovery_handle,
                                     PARAMBAG_PARAMETER_BAG *param_bag)
{
    STATUS                 status            = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_DiscoverMediashareServers", "ENTRY"));

    do
    {
        if(NULL == discovery_handle)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMS_DiscoverMediashareServers",
                "!!!!!NULL discovery_handle"));
            break;
        }

        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_GSAMS_DiscSetParambagValues(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_GSAMS_DiscoverMediashareServers",
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>> --- NAVIGATOR_API_DeviceDiscoveryStart()"));

        /* API to start the MS device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                        discovery_handle,
                                        *param_bag,
                                        Test_GSAMS_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMS_DiscoverMediashareServers",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart--FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        /* Delay to get server lists */
        OSTimeDly(TEST_GSAMS_DISCOVERY_DELAY);

        /* break from the loop if doesn't get the server enabled CB */
        if(g_test_gsams_device_count == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMS_DiscoverMediashareServers",
                "!!!!!NO DEVICES DISCOVERED, f_test_device_count=[%u]",
                g_test_gsams_device_count));
            break;
        }

        status = OK;

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_DiscoverMediashareServers", "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_GSAMS_StartDiscoveryAndGetUdnStrFunc()
*
*  Description     : Func to discover the Meadishare devices & to get the
*                    Partial device information of a particular device
*
*  Parameters      : None
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_GSAMS_StartDiscoveryAndGetUdnStrFunc()
{
    STATUS                      status            = NOT_OK;
    STATUS                      ret_status        = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_DEVICE_LIST_REQUEST     device_info       = {0};
    NAV_DEVICE_LIST_REQUEST     *tmp_dev_info     = NULL;
    NAV_PARTIAL_DEVICE_INFO     *tmp_ptr          = NULL;
    NAV_UBYTE                   count             = 0;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    NAV_SESSION_PROPERTY        session_properties = {0};
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMS_StartDiscoveryAndGetUdnStrFunc", "ENTRY"));

    do
    {
        /* Func to discover the Mediashare servers */
        status = Test_GSAMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        device_info.starting_index  = 0;
        device_info.requested_count = g_test_gsams_device_count;
        device_info.type_of_request = NAV_DEVICE_INFO_PARTIAL;
        device_info.application_mem.allocate_size = (sizeof(NAV_PARTIAL_DEVICE_INFO) * g_test_gsams_device_count);
        device_info.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * g_test_gsams_device_count);

        if(NULL == device_info.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_StartDiscoveryAndGetUdnStrFunc",
                "!!!!!MEMORY ALLOCATION FAILED---(list_req_ptr->application_mem.allocated_memory)"));
            break;
        }
        memset((device_info.application_mem).allocated_memory, 0x00, sizeof(NAV_PARTIAL_DEVICE_INFO) * g_test_gsams_device_count);

        session_properties.type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties.data.aggr_data.data     = (void *)&device_info;
        session_properties.data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_StartDiscoveryAndGetUdnStrFunc",
            "NAVIGATOR_API_GetSessionProperties() CALLED"));

        /* To get partail device information for all devices */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                      NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                      discovery_handle,
                                      &session_properties,
                                      1,
                                      Test_GSAMS_DiscPropertiesCallBack);

        CoreDroidSemPend(TEST_GSAMS_DISCOVERY_DELAY);

        if((NAV_STATUS_ASYNC    != navigator_status)          ||
           (NAV_QUERY_STATUS_OK != session_properties.status) ||
           (0                   == g_test_gsams_properties_list))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMS_StartDiscoveryAndGetUdnStrFunc",
                "!!!!! NAVIGATOR_API_GetSessionProperties --- navigator_status=[%u], session_properties.status=[%u], prop_list=[%u]",
                navigator_status, session_properties.status, g_test_gsams_properties_list));
            break;
        }

        tmp_dev_info = (NAV_DEVICE_LIST_REQUEST *)(session_properties.data.aggr_data.data);
        tmp_ptr  = (NAV_PARTIAL_DEVICE_INFO *)tmp_dev_info->application_mem.allocated_memory;

        for(count = 0; count < g_test_gsams_properties_list; count++)
        {	
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMS_StartDiscoveryAndGetUdnStrFunc",
                "FRIENDLY-NAME==> Actual=[%s], Exp=[%s]",
                tmp_ptr->friendly_name, TEST_GSAMS_SERVER_NAME));

            if(!strcmp((char *)tmp_ptr->friendly_name, (char *)TEST_GSAMS_SERVER_NAME))
            {
            	memset(g_test_gsams_udn_str, 0x00, NAV_MAX_UDN_LEN);
                strcpy((char *)g_test_gsams_udn_str, (char *)tmp_ptr->udn);
                
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_GSAMS_StartDiscoveryAndGetUdnStrFunc",
                    "<<< REQUIRED DEVICE FOUND AND UDN IS COPIED >>>, friendly_name:%s, udn:%s",
                    tmp_ptr->friendly_name, g_test_gsams_udn_str));

                ret_status = OK;
                g_test_gsams_disc_status = true;
                break;
            }
            tmp_ptr++;
        }

        if(OK != ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMS_StartDiscoveryAndGetUdnStrFunc",
                "!!!!! Required device not present"));
        }

    }while(0);

    g_test_gsams_device_count = 0;

    PARAMBAG_API_ParameterBagDestroy(param_bag);

	if(OK != ret_status)
    {
        NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
    }

    if(NULL != device_info.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info.application_mem.allocated_memory);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMS_StartDiscoveryAndGetUdnStrFunc",
        "EXIT, ret_status=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : Test_GSAMS_StartDiscoveryAndGetUdnStr()
*
*  Description     : Func to start discovery in miltiple times 
*
*  Parameters      : None
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_GSAMS_StartDiscoveryAndGetUdnStr()
{
	uint32_t  disc_count = 0;
	STATUS    status     = NOT_OK;

	if(g_test_gsams_disc_status == true)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMS_StartDiscoveryAndGetUdnStrFunc",
            "<<<< Devices are already discovered >>>>"));
        status = OK;
    }
	else
	{
		for(disc_count = 0; disc_count < 5; disc_count++)
		{
			DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	        "Test_GSAMS_StartDiscoveryAndGetUdnStr", 
	        "<<<<<< Device Discovery started %d th time >>>>", disc_count));
			
			status = Test_GSAMS_StartDiscoveryAndGetUdnStrFunc();
			if(OK == status)
			{
				break;
			}
		}
	}

	return(status);
}

/******************************************************************************
 * Function Name : GSAMS_001_SearchWithDiffStr  
 *
 * Description   : This test case to provide search operation with different 
 *                 search strings in all srcs from
 *                 g_test_gsams_search_input_params.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsams_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMS_001_SearchWithDiffStr(uint16_t indx)
{
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMS_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    uint32_t                    partial_data = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         url_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         object_id_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_SERVER_INFO_LIST        *server_info = NULL;
    GSA_USER_COOKIE             user_ctx = 0;
    STATUS                      status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "GSAMS_001_SearchWithDiffStr", "--Entry"));
        
    do
    {
    	status = Test_GSAMS_StartDiscoveryAndGetUdnStr();
    	if(OK != status)
    	{
        	break;
    	}
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMS_001_SearchWithDiffStr", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsams_search_input_params[indx].testcase_id,
        g_test_gsams_search_input_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    g_test_gsams_search_start_flag = false;
    g_test_gsams_search_retrieve_result_flag = false;
    g_test_gsams_search_close_flag = false;
    
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", 
            "GSA_PARAMMGR_API_ParameterBagCreate called"));
        
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_001_SearchWithDiffStr", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;
            break;  
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", 
            "retrieved param_bag_handle - [%u]", param_bag_handle));

        if(GSAMS_TESTCASE_029 == g_test_gsams_search_input_params[indx].testcase_id)
        {
            sys_str_handle = Test_GSAMS_SearchCreateSysStringForHebrew(
                             g_test_gsams_search_input_params[indx].search_str);
            url_str_handle = Test_GSAMS_SearchCreateSysStringForHebrew(
                             g_test_gsams_udn_str);
            object_id_handle = Test_GSAMS_SearchCreateSysStringForHebrew(
                             g_test_gsams_search_input_params[indx].object_id);
        }
        else
        {
            sys_str_handle = Test_GSAMS_SearchCreateSysString(
                             g_test_gsams_search_input_params[indx].search_str);
            url_str_handle = Test_GSAMS_SearchCreateSysString(
                             g_test_gsams_udn_str);
            object_id_handle = Test_GSAMS_SearchCreateSysString(
                             g_test_gsams_search_input_params[indx].object_id);
        }

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        server_info = (GSA_SERVER_INFO_LIST *)APIMalloc(sizeof(GSA_SERVER_INFO_LIST));

        if((search_cfg == NULL) || (param_bag == NULL) || (server_info == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_001_SearchWithDiffStr", 
                "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%u][%u]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;
            break;
        }       
        memset(server_info,0x0,sizeof(GSA_SERVER_INFO_LIST));
        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSAMS_SetSearchParams(indx, 
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_info,
                                                search_cfg,
                                                param_bag);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_001_SearchWithDiffStr", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));
                
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", 
            "GSA_PARAMMGR_API_ParameterBagSetParameter for param handle [%u]",
            param_bag_handle));
            
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsams_search_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", 
            "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
            gsa_status));
            
            status = NOT_OK;
            break;
        }

        /********************************** START SEARCH***************************/
        /* user ctx for search start */
        g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;
        
        /* start the search */
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMS_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", 
            "<<<<< search start FAILED >>>>>, gsa_status:[%u]", 
            gsa_status));
            
            status = NOT_OK;
            break;
        }
        /* pend till search start callback is called OR till set timeout value */
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", 
            "GSA_API_SearchGetResultCount called with search_handle [%u]", search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_001_SearchWithDiffStr", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;
 
            break;
        }
 
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", 
            "search get result count, result_count:[%u]", result_count));
        if(result_count > 0)
        {
            /* Ask for 100 results at a time, navigator plug-in constraint */
            if(result_count > TEST_GSAMS_MAX_RESULTS_100)
            {                    
                partial_data = TEST_GSAMS_MAX_RESULTS_100;
            }
            else
            {
                partial_data = result_count;                    
            }
            
            /********************************** RETRIEVE RESULT **************************/                                
            /* user ctx for search retrieve result */
            g_test_gsams_tc_user_ctx.testcase_id = 
                    g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsams_tc_user_ctx.received_result_count = partial_data;
            g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_001_SearchWithDiffStr", 
                "GSA_API_SearchRetrieveResults called with search_handle [%u]", 
                search_handle));  
                
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            partial_data, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_001_SearchWithDiffStr", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }
            /* pend till search retrieve result callback is called OR till set timeout value */
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_001_SearchWithDiffStr", 
                "result count is 0... No retreival done"));
            g_test_gsams_search_retrieve_result_flag = true;
        }

        /* Local static function used to destroy handles, close search session and to destroy param bag handle */
        status = Test_GSAMS_CloseAndDestroyHandles(sys_str_handle, 
                                                    url_str_handle, 
                                                    object_id_handle, 
                                                    search_handle, 
                                                    param_bag_handle, 
                                                    indx);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_001_SearchWithDiffStr", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));

            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            url_str_handle = SYSTEMSTRING_NULL_HANDLE;
            object_id_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMS_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;
        }
        status = OK;
    }while(0);
    
    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", 
            "Test_GSA_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        status = Test_GSAMS_CloseAndDestroyHandles(sys_str_handle, 
                                                    url_str_handle, 
                                                    object_id_handle, 
                                                    search_handle, 
                                                    param_bag_handle, 
                                                    indx);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_001_SearchWithDiffStr", 
                "<<<<< Test_GSAMS_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));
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
    if(server_info != NULL)
    {
        APIFree(server_info);
    }  

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_001_SearchWithDiffStr", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%u-%u-%u], status:[%u], result_cnt [%u]",
        indx,
        g_test_gsams_search_input_params[indx].testcase_id,
        g_test_gsams_search_start_flag,
        g_test_gsams_search_retrieve_result_flag,
        g_test_gsams_search_close_flag,
        status, result_count));
    
    if( (g_test_gsams_search_start_flag == true) &&
        (g_test_gsams_search_retrieve_result_flag == true) &&
        (g_test_gsams_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
    }
	else if( (g_test_gsams_search_start_flag == true) &&
             ((g_test_gsams_search_retrieve_result_flag == false) && result_count <= 0) &&
             (g_test_gsams_search_close_flag == true) &&
             (status == OK))
    {
    
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));

    }
    else 
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_001_SearchWithDiffStr", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMS_001_SearchWithDiffStr", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsams_search_input_params[indx].testcase_id, status));
    
    return (status);
}

/******************************************************************************
 * Function Name : GSAMS_026_SearchStopInBetween  
 *
 * Description   : This test case to provide search operation with different 
 *                 search strings in all srcs and stopping search when in progress
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) When search progress status is received STOP the search
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsams_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMS_026_SearchStopInBetween(uint16_t indx)
{
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMS_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         url_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         object_id_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_SERVER_INFO_LIST        *server_info = NULL;
    GSA_USER_COOKIE             user_ctx = 0;
    uint32_t                    partial_data = 0;
    STATUS                      status = NOT_OK;
                    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMS_026_SearchStopInBetween", "--Entry"));
        
    do
    {
        status = Test_GSAMS_StartDiscoveryAndGetUdnStr();
        if(OK != status)
        {
            break;
        }
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMS_026_SearchStopInBetween", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx, g_test_gsams_search_input_params[indx].testcase_id,
        g_test_gsams_search_input_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    g_test_gsams_search_start_flag = false;
    g_test_gsams_search_retrieve_result_flag = false;
    g_test_gsams_search_close_flag = false;
	g_test_gsams_search_stop_flag = false;
    
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_026_SearchStopInBetween", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_026_SearchStopInBetween", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
			status = NOT_OK;
            break;  
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", 
            "retrieved param_bag_handle - [%u]", param_bag_handle));
        
        sys_str_handle = Test_GSAMS_SearchCreateSysString(g_test_gsams_search_input_params[indx].search_str);
        url_str_handle = Test_GSAMS_SearchCreateSysString(g_test_gsams_udn_str);
        object_id_handle = Test_GSAMS_SearchCreateSysString(g_test_gsams_search_input_params[indx].object_id);

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        server_info = (GSA_SERVER_INFO_LIST *)APIMalloc(sizeof(GSA_SERVER_INFO_LIST));

        if((search_cfg == NULL) || (param_bag == NULL) || (server_info == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_026_SearchStopInBetween", "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%u][%u], addr_of[0x%x][0x%x]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER),
                search_cfg,
                param_bag));
            status = NOT_OK;
            break;
        }       

        memset(server_info,0x0,sizeof(GSA_SERVER_INFO_LIST));
        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSAMS_SetSearchParams(indx, 
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_info,
                                                search_cfg,
                                                param_bag);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_026_SearchStopInBetween", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
          "GSAMS_026_SearchStopInBetween", 
          "GSA_PARAMMGR_API_ParameterBagSetParameter called with handle [%u]", 
          param_bag_handle));
            
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsams_search_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;
            break;
        }

        /********************************** START SEARCH***************************/    
        /* user ctx for search start */
        g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;
        
        /* start the search */
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMS_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", "<<<<< search start FAILED >>>>>, gsa_status:[%u]", 
            gsa_status));
            status = NOT_OK;
            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

        /* user ctx for search stop  */
        g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = (uint32_t )GSA_SEARCH_STOP_SUCCESS;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

        /* stop search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_026_SearchStopInBetween", 
        "GSA_API_Searchstop called for search_handle [%u]", search_handle));
        
        gsa_status = GSA_API_SearchStop(
                        search_handle, 
                        (GSA_SEARCH_STOP_CALLBACK_FN)Test_GSAMS_SearchStopCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", 
            "<<<<< search stop FAILED for first time >>>>>, search_handle:[%u], gsa_status:[%u]", 
            search_handle, gsa_status));
            
            status = NOT_OK;
            break;
        }

        /* pend till search stop callback is called OR till set timeout value */
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);

        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_026_SearchStopInBetween", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;
            break;
        }
 
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* Ask for 100 results at a time, navigator plug-in constraint */
            if(result_count > TEST_GSAMS_MAX_RESULTS_100)
            {                    
                partial_data = TEST_GSAMS_MAX_RESULTS_100;
            }
            else
            {
                partial_data = result_count;                    
            }
            
            /********************************** RETRIEVE RESULT **************************/                                
            /* user ctx for search retrieve result */
            g_test_gsams_tc_user_ctx.testcase_id = 
                    g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsams_tc_user_ctx.received_result_count = partial_data;
            g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_026_SearchStopInBetween", "GSA_API_SearchRetrieveResults called"));  
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            partial_data, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_026_SearchStopInBetween", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                
                status = NOT_OK;
                break;
            }
            else
            {
                /* pend till search retrieve result callback is called OR till set timeout value */
                CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", "result count is 0... No retreival done"));
            g_test_gsams_search_retrieve_result_flag = true;
        }

        /* Local static function used to destroy handles, close search session and to destroy param bag handle */
        status = Test_GSAMS_CloseAndDestroyHandles(sys_str_handle, 
                                                    url_str_handle, 
                                                    object_id_handle, 
                                                    search_handle, 
                                                    param_bag_handle, 
                                                    indx);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_026_SearchStopInBetween", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));

            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            url_str_handle = SYSTEMSTRING_NULL_HANDLE;
            object_id_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMS_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;
        }
        status = OK;
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", 
            "Test_GSAMS_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        status = Test_GSAMS_CloseAndDestroyHandles(sys_str_handle, 
                                                    url_str_handle, 
                                                    object_id_handle, 
                                                    search_handle, 
                                                    param_bag_handle, 
                                                    indx);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_026_SearchStopInBetween", 
                "<<<<< Test_GSAMS_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));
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
    if(server_info != NULL)
    {
        APIFree(server_info);
    }  

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_026_SearchStopInBetween", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%u-%u-%u], status:[%u], result_cnt [%u]",
        indx,
        g_test_gsams_search_input_params[indx].testcase_id,
        g_test_gsams_search_start_flag,
        g_test_gsams_search_retrieve_result_flag,
        g_test_gsams_search_close_flag,
        status, result_count));
    
    if( (g_test_gsams_search_start_flag == true) &&
        (g_test_gsams_search_retrieve_result_flag == true) &&
        (g_test_gsams_search_close_flag == true) &&
        (g_test_gsams_search_stop_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
    }
	else if( (g_test_gsams_search_start_flag == true) &&
             ((g_test_gsams_search_retrieve_result_flag == false) && result_count <= 0) &&
             (g_test_gsams_search_close_flag == true) &&
             (g_test_gsams_search_stop_flag == true) &&
             (status == OK))
    {
    
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));

    }
    else 
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_026_SearchStopInBetween", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMS_026_SearchStopInBetween", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsams_search_input_params[indx].testcase_id, status));
    
    return (status);
}

/******************************************************************************
 * Function Name : GSAMS_027_SearchInLoop  
 *
 * Description   : This test case to provide search operation with different 
 *                 search strings in all srcs from
 *                 g_test_gsams_search_input_params.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsams_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMS_027_SearchInLoop(uint16_t indx)
{
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle[10] = {TEST_GSAMS_OPERATION_INVALID_HANDLE};
    uint32_t                    result_count = 0;
    uint32_t                    partial_data = 0;
    uint32_t                    search_loop_indx = 0;
    uint32_t                    loop_cnt = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         url_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         object_id_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_SERVER_INFO_LIST        *server_info = NULL;
    GSA_USER_COOKIE             user_ctx = 0;
    STATUS                      status = NOT_OK;
                    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMS_027_SearchInLoop", "--Entry"));
        
    do
    {
        status = Test_GSAMS_StartDiscoveryAndGetUdnStr();
        if(OK != status)
        {
            break;
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMS_027_SearchInLoop", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsams_search_input_params[indx].testcase_id,
        g_test_gsams_search_input_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    g_test_gsams_search_start_flag = false;
    g_test_gsams_search_retrieve_result_flag = false;
    g_test_gsams_search_close_flag = false;
    
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_027_SearchInLoop", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_027_SearchInLoop", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
			status = NOT_OK;
            break;  
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_027_SearchInLoop", 
            "retrieved param_bag_handle - [%u]", param_bag_handle));

        sys_str_handle = Test_GSAMS_SearchCreateSysString(g_test_gsams_search_input_params[indx].search_str);
        url_str_handle = Test_GSAMS_SearchCreateSysString(g_test_gsams_udn_str);
        object_id_handle = Test_GSAMS_SearchCreateSysString(g_test_gsams_search_input_params[indx].object_id);

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        server_info = (GSA_SERVER_INFO_LIST *)APIMalloc(sizeof(GSA_SERVER_INFO_LIST));

        if((search_cfg == NULL) || (param_bag == NULL) || (server_info == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_027_SearchInLoop", 
                "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>, [search_cfg][param_bag] - sizeof[%u][%u]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;
            break;
        }       

        memset(server_info,0x0,sizeof(GSA_SERVER_INFO_LIST));
        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSAMS_SetSearchParams(indx, 
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_info,
                                                search_cfg,
                                                param_bag);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_027_SearchInLoop", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_027_SearchInLoop", 
            "GSA_PARAMMGR_API_ParameterBagSetParameter called with param_bag_handle [%u]",
            param_bag_handle));
            
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsams_search_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_027_SearchInLoop", 
            "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
            gsa_status));
            
            status = NOT_OK;
            break;
        }

        /********************************** START SEARCH***************************/
        /* ad-hoc scenario to test for maximum number of search sessions */
        for(search_loop_indx = 0; search_loop_indx < GSA_MAX_SEARCH_SESSIONS; search_loop_indx++) 
        {
            /* user ctx for search start */
            g_test_gsams_tc_user_ctx.testcase_id = 
                    g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsams_search_input_params[indx].expctd_start_callbk_st;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;
            
            /* start the search */
            gsa_status = GSA_API_SearchStart(
                            param_bag_handle,
                            &search_handle[search_loop_indx], 
                            (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMS_SearchStartCallbck,
                            user_ctx);
            
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_027_SearchInLoop", "<<<<< search start FAILED for iteration [%u], gsa_status:[%u]", 
                search_loop_indx, gsa_status));
                status = NOT_OK;

                break;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_027_SearchInLoop", 
                "GSA_API_SearchStart returns search_handle [%u], indx [%u]",
                search_handle[search_loop_indx], search_loop_indx));

            /* pend till search start callback is called OR till set timeout value */
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

        }
        if(search_loop_indx < GSA_MAX_SEARCH_SESSIONS)
        {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_027_SearchInLoop", 
                "Creation of Max Number of search sessions failed at iteration[%u]", 
                search_loop_indx));
                
                status = NOT_OK;
                break;
        }
        while(loop_cnt < search_loop_indx)
        {
            /* get the result count */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_027_SearchInLoop", 
                "GSA_API_SearchGetResultCount for search_handle [%u]",
                search_handle[loop_cnt]));
            
            gsa_status = GSA_API_SearchGetResultCount(search_handle[loop_cnt], 
                                                    &result_count);

            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_027_SearchInLoop", 
                    "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                    gsa_status));
                status = NOT_OK;
     
                break;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_027_SearchInLoop", 
                "search get result count, result_count:[%u]", 
                result_count));

            if(result_count > 0)
            {
                /* Ask for 100 results at a time, navigator plug-in constarint */
                if(result_count > TEST_GSAMS_MAX_RESULTS_100)
                {                    
                    partial_data = TEST_GSAMS_MAX_RESULTS_100;
                }
                else
                {
                    partial_data = result_count;                    
                }
                
                /********************************** RETRIEVE RESULT **************************/                                
                /* user ctx for search retrieve result */
                g_test_gsams_tc_user_ctx.testcase_id = 
                        g_test_gsams_search_input_params[indx].testcase_id;
                g_test_gsams_tc_user_ctx.exptd_status = 
                        (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsams_tc_user_ctx.received_result_count = partial_data;
                g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_027_SearchInLoop", 
                    "GSA_API_SearchRetrieveResults called"));  
                    
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle[loop_cnt], 
                                partial_data, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSAMS_027_SearchInLoop", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                        search_handle[loop_cnt],
                        gsa_status));
                    status = NOT_OK;

                    break;
                }
                /* pend till search retrieve result callback is called OR till set timeout value */
                CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

            }
            loop_cnt++;
        }

        /* 
                * Local static function used to destroy handles, close search sessions in loop 
                * and to destroy param bag handle 
                */
        status = Test_GSAMS_CloseInLoopAndDestroyHandles(sys_str_handle, 
                                                        url_str_handle, 
                                                        object_id_handle, 
                                                        search_handle, 
                                                        param_bag_handle, 
                                                        indx, 
                                                        search_loop_indx);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_027_SearchInLoop", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));

            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            url_str_handle = SYSTEMSTRING_NULL_HANDLE;
            object_id_handle = SYSTEMSTRING_NULL_HANDLE;
            param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;

            loop_cnt = 0;
            while(loop_cnt < search_loop_indx)
            {
                search_handle[loop_cnt] = TEST_GSAMS_OPERATION_INVALID_HANDLE;
                loop_cnt++;
            }
        }
        status = OK;
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_027_SearchInLoop", 
            "Test_GSAMS_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        status = Test_GSAMS_CloseInLoopAndDestroyHandles(sys_str_handle, 
                                                        url_str_handle, 
                                                        object_id_handle, 
                                                        search_handle, 
                                                        param_bag_handle, 
                                                        indx, 
                                                        search_loop_indx);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_027_SearchInLoop", 
                "<<<<< Test_GSAMS_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));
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
    if(server_info != NULL)
    {
        APIFree(server_info);
    }  

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_027_SearchInLoop", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%u-%u-%u], status:[%u], result_cnt [%u]",
        indx,
        g_test_gsams_search_input_params[indx].testcase_id,
        g_test_gsams_search_start_flag,
        g_test_gsams_search_retrieve_result_flag,
        g_test_gsams_search_close_flag,
        status, result_count));
    
    if( (g_test_gsams_search_start_flag == true) &&
        (g_test_gsams_search_retrieve_result_flag == true) &&
        (g_test_gsams_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_027_SearchInLoop", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
    }
	else if( (g_test_gsams_search_start_flag == true) &&
             ((g_test_gsams_search_retrieve_result_flag == false) && result_count <= 0) &&
             (g_test_gsams_search_close_flag == true) &&
             (status == OK))
    {
    
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_027_SearchInLoop", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));

    }
    else 
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_027_SearchInLoop", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMS_027_SearchInLoop", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsams_search_input_params[indx].testcase_id, status));
    
    return (status);
}

#if 0 /* GK: Not in the present scope */

/******************************************************************************
 * Function Name : GSAMS_035_SearchForLastNextPgAndPrevPg  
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsams_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMS_035_SearchForLastNextPgAndPrevPg(uint16_t indx)
{
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMS_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    uint32_t                    partial_data = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         url_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         object_id_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_SERVER_INFO_LIST         *server_info = NULL;
    GSA_USER_COOKIE             user_ctx = 0;
    uint32_t                    count = 0;
    STATUS                      status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_001_SearchWithDiffStr", "\n\n**** Starting TC [%u]****\n\n",
        g_test_gsams_search_input_params[indx].testcase_id));

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "GSAMS_001_SearchWithDiffStr", "--Entry"));
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "MediaShare_Search", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
                      indx,
                      g_test_gsams_search_input_params[indx].testcase_id,
                      g_test_gsams_search_input_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    g_test_gsams_search_start_flag = false;
    g_test_gsams_search_retrieve_result_flag = false;
    g_test_gsams_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "MediaShare_Search", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MediaShare_Search", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
                
            break;  
        }      

        sys_str_handle = Test_GSAMS_SearchCreateSysString(
                         g_test_gsams_search_input_params[indx].search_str);
        url_str_handle = Test_GSAMS_SearchCreateSysString(
                         g_test_gsams_search_input_params[indx].url);
        object_id_handle = Test_GSAMS_SearchCreateSysString(
                         g_test_gsams_search_input_params[indx].object_id);

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        server_info = (GSA_SERVER_INFO_LIST *)APIMalloc(sizeof(GSA_SERVER_INFO_LIST));

        if((search_cfg == NULL) || (param_bag == NULL) || (server_info == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MediaShare_Search", "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%u][%u], addr_of[0x%x][0x%x]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER),
                search_cfg,
                param_bag));
            status = NOT_OK;

            break;
        }       

        memset(server_info,0x0,sizeof(GSA_SERVER_INFO_LIST));
        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSAMS_SetSearchParams(indx, 
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_info,
                                                search_cfg,
                                                param_bag);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MediaShare_Search", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));
                
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MediaShare_Search", "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
            
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsams_search_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MediaShare_Search", "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;
            break;
        }

        /********************************** START SEARCH***************************/
    
        /* user ctx for search start */
        g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;
        
        /* start the search */
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMS_SearchStartCallbck,
                        user_ctx);
        
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MediaShare_Search", "<<<<< search start FAILED >>>>>, gsa_status:[%u]", 
            gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);


        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MediaShare_Search", "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);


        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MediaShare_Search", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;
 
            break;
        }
 
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "MediaShare_Search", "search get result count, result_count:[%u]", 
                          result_count));


        /* this is done becoz if result_count=0, retrieve result api returns with invalid status */
        if(result_count == 0)
        {
            /* this is done purposefully to get retrieve result even if result_count=0 */
            result_count = 5;
        }
        else
        {
            /* pass result_count to retrieve result api whatever got from result count api */ 
        }

        if(result_count > 0)
        {
            count = result_count;
            /* here go for NEXT Pg till count >= 5, here 5 results are considered as one page */
            do
            {
                /* user ctx for search retrieve result */
                g_test_gsams_tc_user_ctx.testcase_id = 
                            g_test_gsams_search_input_params[indx].testcase_id;
                g_test_gsams_tc_user_ctx.exptd_status = 
                            (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsams_tc_user_ctx.received_result_count = 5;
                g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

                /* search retrieve results */
                g_test_gsams_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                    "GSA_API_SearchRetrieveResults called with NEXT PAGE"));        
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                              * till set timeout value 
                              */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                    "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
                
            }while((count = count - 5) >= 5);
        }

        /* if count < 5, here go for last Pg(for count results), NEXT Pg(resutls will be zero here)
                * and do PREV Pg(come back to last Pg, should get count results that are remained in last pg) 
                */
        if(count > 0) 
        {
            /* user ctx for search retrieve result */
            g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsams_tc_user_ctx.received_result_count = count;
            g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;
        
            /* this retrieve result call is for last page for results < 5(for count value),  
                       * here results should be retrieved(for count value)  
                       */
            /* search retrieve results */
            g_test_gsams_search_retrieve_result_flag = false;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "GSA_API_SearchRetrieveResults called with NEXT PAGE i,e for last Pg"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
                       * till set timeout value 
                       */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
            
            /* user ctx for search retrieve result */
            g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsams_tc_user_ctx.received_result_count = 0;
            g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

            /* this retrieve result is called for next to last page,
                       * we should not receive any result for this retrieve result call
                       */
            /* search retrieve results */
            g_test_gsams_search_retrieve_result_flag = false;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "GSA_API_SearchRetrieveResults called with NEXT Pg i,e after last Pg"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            5, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
                       * till set timeout value 
                       */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
        
            /* user ctx for search retrieve result */
            g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsams_tc_user_ctx.received_result_count = count;
            g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

            /* this retrieve result call(PREV) is for last page, 
                       * here results should be retrieved(for count value) 
                       */
            /* search retrieve results */
            g_test_gsams_search_retrieve_result_flag = false;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "GSA_API_SearchRetrieveResults called with PREV Pg i,e back to last Pg"));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
                       * till set timeout value 
                       */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
        }
        /* if count == 0, here go for NEXT Pg(resutls will be zero here) and 
                * PREV Pg(should get count results i,e last Pg results)
                */
        else 
        {
            /* user ctx for search retrieve result */
            g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsams_tc_user_ctx.received_result_count = 0;
            g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

            /* this retrieve result is called for next to last page,
                       * we should not receive any result for this retrieve result call
                       */
            /* search retrieve results */
            g_test_gsams_search_retrieve_result_flag = false;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "GSA_API_SearchRetrieveResults called with NEXT Pg i,e after last Pg"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            5, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
                       * till set timeout value 
                       */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

            /* user ctx for search retrieve result */
            g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsams_tc_user_ctx.received_result_count = count;
            g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

            /* this retrieve result call(PREV) is for last page, 
                       * here results should be retrieved(for count value) 
                       */
            /* search retrieve results */
            g_test_gsams_search_retrieve_result_flag = false;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "GSA_API_SearchRetrieveResults called with PREV Pg i,e back to last Pg"));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
                       * till set timeout value 
                       */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
        }

        /* user ctx for search close */
        g_test_gsams_tc_user_ctx.testcase_id = 
            g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsams_search_input_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

        /* close search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_035_SearchForLastNextPgAndPrevPg", 
            "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(
                        search_handle, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSAMS_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "<<<<< search close FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                search_handle,
                gsa_status));
            status = NOT_OK;
        
            break;
        }
        else
        {
            /* search closed succesfully */
            search_handle = TEST_GSAMS_OPERATION_INVALID_HANDLE;
        }

        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_035_SearchForLastNextPgAndPrevPg", 
            "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

        /* destroy param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_035_SearchForLastNextPgAndPrevPg", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[%u], gsa_status:[%u]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        
            break;
        }
        /* making param_bag_handle to invalid after destroy */
        param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        if(search_handle != TEST_GSAMS_OPERATION_INVALID_HANDLE)
        {
            /* user ctx for search close */
            g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_close_callbk_st;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

            /* close search */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "GSA_API_SearchClose called becoz of incorrect behaviour"));
            gsa_status = GSA_API_SearchClose(
                            search_handle, 
                            (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSAMS_SearchCloseCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                    "<<<<< search close FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;
            }

            /* pend till close callback is called OR till set timeout value */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_035_SearchForLastNextPgAndPrevPg", 
                "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
        }
        if(param_bag_handle != TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE)
        {
            gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
            param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;         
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
        "GSAMS_035_SearchForLastNextPgAndPrevPg", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%u-%u-%u], status:[%u], result_count:[%u]",
        indx,
        g_test_gsams_search_input_params[indx].testcase_id,
        g_test_gsams_search_start_flag,
        g_test_gsams_search_retrieve_result_flag,
        g_test_gsams_search_close_flag,
        status,
        result_count));
    
    /* for this test case validation, result_count > 0 is considered becoz 
         * parameter is set for max parental rating(15) so alteast one event 
         * should be listed in retrieve result api 
         */
    if( (g_test_gsams_search_start_flag == true) &&
        (g_test_gsams_search_retrieve_result_flag == true) &&
        (g_test_gsams_search_close_flag == true) &&
        (status == OK) &&
        (result_count > 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_035_SearchForLastNextPgAndPrevPg", 
            "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
    }
	else if( (g_test_gsams_search_start_flag == true) &&
             ((g_test_gsams_search_retrieve_result_flag == false) && result_count <= 0) &&
             (g_test_gsams_search_close_flag == true) &&
             (status == OK))
    {
    
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_035_SearchForLastNextPgAndPrevPg", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));

    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_035_SearchForLastNextPgAndPrevPg", 
            "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMS_035_SearchForLastNextPgAndPrevPg", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsams_search_input_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg  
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsams_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg(uint16_t indx)
{
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMS_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    uint32_t                    partial_data = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         url_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         object_id_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_SERVER_INFO_LIST         *server_info = NULL;
    GSA_USER_COOKIE             user_ctx = 0;
    uint32_t                    count = 0;
    uint32_t                    prev_count = 0;
    uint32_t                    prev_loop = 0;
    uint16_t                    results_per_page = 0;
    STATUS                      status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
        "\n\n**** Starting TC [%u]****\n\n",
        g_test_gsams_search_input_params[indx].testcase_id));

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
       "--Entry"));
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "MediaShare_Search", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
                      indx,
                      g_test_gsams_search_input_params[indx].testcase_id,
                      g_test_gsams_search_input_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    g_test_gsams_search_start_flag = false;
    g_test_gsams_search_retrieve_result_flag = false;
    g_test_gsams_search_close_flag = false;
    
    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
        "GSA_PARAMMGR_API_ParameterBagCreate called"));
        
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
                
            break;  
        }      

        sys_str_handle = Test_GSAMS_SearchCreateSysString(
                         g_test_gsams_search_input_params[indx].search_str);
        url_str_handle = Test_GSAMS_SearchCreateSysString(
                         g_test_gsams_search_input_params[indx].url);
        object_id_handle = Test_GSAMS_SearchCreateSysString(
                         g_test_gsams_search_input_params[indx].object_id);

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        server_info = (GSA_SERVER_INFO_LIST *)APIMalloc(sizeof(GSA_SERVER_INFO_LIST));

        if((search_cfg == NULL) || (param_bag == NULL) || (server_info == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%u][%u], addr_of[0x%x][0x%x]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER),
                search_cfg,
                param_bag));
            status = NOT_OK;

            break;
        }       

        memset(server_info,0x0,sizeof(GSA_SERVER_INFO_LIST));
        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSAMS_SetSearchParams(indx, 
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_info,
                                                search_cfg,
                                                param_bag);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));
                
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
            "GSA_PARAMMGR_API_ParameterBagSetParameter called"));
            
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsams_search_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
            "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
            gsa_status));
            status = NOT_OK;
            break;
        }

        /********************************** START SEARCH***************************/
    
        /* user ctx for search start */
        g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;
        
        /* start the search */
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMS_SearchStartCallbck,
                        user_ctx);
        
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
            "<<<<< search start FAILED >>>>>, gsa_status:[%u]", 
            gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);


        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "GSA_API_SearchGetResultCount called"));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);


        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;
 
            break;
        }
 
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
            "search get result count, result_count:[%u]", 
            result_count));

        /* this is done becoz if result_count=0, retrieve result api returns with invalid status */
        if(result_count == 0)
        {
            /* this is done purposefully to get retrieve result even if result_count=0 */
            result_count = 5;
        }
        else
        {
            /* pass result_count to retrieve result api whatever got from result count api */ 
        }
        
        if(result_count > 0)
        {
            count = result_count;
            /* here go for NEXT Pg till count >= 5, here 5 results are considered as one page */
            do
            {
                /* user ctx for search retrieve result */
                g_test_gsams_tc_user_ctx.testcase_id = 
                    g_test_gsams_search_input_params[indx].testcase_id;
                g_test_gsams_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
                g_test_gsams_tc_user_ctx.received_result_count = 5;
                g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

                user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

                /* search retrieve results */
                g_test_gsams_search_retrieve_result_flag = false;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                    "GSA_API_SearchRetrieveResults called with NEXT PAGE"));
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                5, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSA_036", 
                        "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                        search_handle,
                        gsa_status));
                    status = NOT_OK;

                    break;
                }

                /* pend till search retrieve result callback is called OR 
                              * till set timeout value 
                              */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                    "CoreDroidSemPend called"));
                CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

                prev_count++;
            }while((count = count - 5) >= 5);
        }

        /* if count < 5, here go for last Pg(for count results) */
        if(count > 0) 
        {
            prev_count++;           
            
            /* user ctx for search retrieve result */
            g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsams_tc_user_ctx.received_result_count = count;
            g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;
        
            /* this retrieve result call is for last page for results < 5(for count value),  
                       * here results should be retrieved(for count value)  
                       */
            /* search retrieve results */
            g_test_gsams_search_retrieve_result_flag = false;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "GSA_API_SearchRetrieveResults called with NEXT PAGE i,e for last Pg"));        
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
                       * till set timeout value 
                       */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
        }

        for(prev_loop = 0; prev_loop < prev_count; prev_loop++)
        {
            if(prev_loop == (prev_count -1))
            {
                /* iam at first page */
                /* in this case one extra PREV_PAGE done being on first page,
                              * here retrieve result should be zero
                              */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                    "========= one extra PREV done being on first page retrieve results should be ZERO ========"));     
                 
                results_per_page = 0;   
            }
            else
            {
                results_per_page = 5;
            }
            
            /* user ctx for search retrieve result */
            g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsams_tc_user_ctx.received_result_count = results_per_page;
            g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

            /* search retrieve results */
            g_test_gsams_search_retrieve_result_flag = false;
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "GSA_API_SearchRetrieveResults called with PREV PAGE"));     
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            5, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
                       * till set timeout value 
                       */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
        }
        

        /* user ctx for search close */
        g_test_gsams_tc_user_ctx.testcase_id = 
            g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = 
            (uint32_t)g_test_gsams_search_input_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

        /* close search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
            "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(
                        search_handle, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSAMS_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "<<<<< search close FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                search_handle,
                gsa_status));
            status = NOT_OK;
        
            break;
        }
        else
        {
            /* search closed succesfully */
            search_handle = TEST_GSAMS_OPERATION_INVALID_HANDLE;
        }

        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
            "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

        /* destroy param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[%u], gsa_status:[%u]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        
            break;
        }
        /* making param_bag_handle to invalid after destroy */
        param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        if(search_handle != TEST_GSAMS_OPERATION_INVALID_HANDLE)
        {
            /* user ctx for search close */
            g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_close_callbk_st;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

            /* close search */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "GSA_API_SearchClose called becoz of incorrect behaviour"));
            gsa_status = GSA_API_SearchClose(
                            search_handle, 
                            (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSAMS_SearchCloseCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                    "<<<<< search close FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;
            }

            /* pend till close callback is called OR till set timeout value */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
                "CoreDroidSemPend called"));
            CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
        }
        if(param_bag_handle != TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE)
        {
            gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
            param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;         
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
        "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%u-%u-%u], status:[%u], result_count:[%u]",
        indx,
        g_test_gsams_search_input_params[indx].testcase_id,
        g_test_gsams_search_start_flag,
        g_test_gsams_search_retrieve_result_flag,
        g_test_gsams_search_close_flag,
        status,
        result_count));
    
    /* for this test case validation, result_count > 0 is considered becoz 
         * parameter is set for max parental rating(15) so alteast one event 
         * should be listed in retrieve result api 
         */
    if( (g_test_gsams_search_start_flag == true) &&
        (g_test_gsams_search_retrieve_result_flag == true) &&
        (g_test_gsams_search_close_flag == true) &&
        (status == OK) &&
        (result_count > 0))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
            "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
    }
	else if( (g_test_gsams_search_start_flag == true) &&
             ((g_test_gsams_search_retrieve_result_flag == false) && result_count <= 0) &&
             (g_test_gsams_search_close_flag == true) &&
             (status == OK))
    {
    
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
            "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));

    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
            "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsams_search_input_params[indx].testcase_id, status));

    return (status);
}
#endif


/******************************************************************************
 * Function Name : GSAMS_037_SearchStopAfterCompletion 
 *
 * Description   : This test case to provide search operation with different 
 *                 search strings in all srcs and stopping search after search complete
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) When search complete status is received STOP the search, stop should FAIL
 *
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsams_search_input_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMS_037_SearchStopAfterCompletion(uint16_t indx)
{
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMS_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         url_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         object_id_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_SERVER_INFO_LIST        *server_info = NULL;
    GSA_USER_COOKIE             user_ctx = 0;
    uint32_t                    partial_data = 0;
    STATUS                      status = NOT_OK;
                    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMS_037_SearchStopAfterCompletion", "--Entry"));
        
    do
    {
        status = Test_GSAMS_StartDiscoveryAndGetUdnStr();
        if(OK != status)
        {
            break;
        }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMS_037_SearchStopAfterCompletion", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx, g_test_gsams_search_input_params[indx].testcase_id,
        g_test_gsams_search_input_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    g_test_gsams_search_start_flag = false;
    g_test_gsams_search_retrieve_result_flag = false;
    g_test_gsams_search_close_flag = false;
	g_test_gsams_search_stop_flag = false;
    
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_037_SearchStopAfterCompletion", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
			status = NOT_OK;
            break;  
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_037_SearchStopAfterCompletion", 
            "retrieved param_bag_handle - [%u]", param_bag_handle));
        
        sys_str_handle = Test_GSAMS_SearchCreateSysString(g_test_gsams_search_input_params[indx].search_str);
        url_str_handle = Test_GSAMS_SearchCreateSysString(g_test_gsams_udn_str);
        object_id_handle = Test_GSAMS_SearchCreateSysString(g_test_gsams_search_input_params[indx].object_id);

        /* configure the search params */
        search_cfg = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        server_info = (GSA_SERVER_INFO_LIST *)APIMalloc(sizeof(GSA_SERVER_INFO_LIST));

        if((search_cfg == NULL) || (param_bag == NULL) || (server_info == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "<<<<< APIMalloc for search_cfg & param_cfg FAILED >>>>>, [search_cfg][param_bag] - sizeof[%u][%u]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            status = NOT_OK;
            break;
        }       

        memset(server_info,0x0,sizeof(GSA_SERVER_INFO_LIST));
        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, g_test_gsams_search_input_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));

        status = Test_GSAMS_SetSearchParams(indx, 
                                                sys_str_handle,
                                                url_str_handle,
                                                object_id_handle,
                                                server_info,
                                                search_cfg,
                                                param_bag);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
          "GSAMS_037_SearchStopAfterCompletion", 
          "GSA_PARAMMGR_API_ParameterBagSetParameter called with handle [%u]", 
          param_bag_handle));
            
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsams_search_input_params[indx].num_of_params);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;
            break;
        }

        /********************************** START SEARCH***************************/    
        /* user ctx for search start */
        g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsams_search_input_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;
        
        /* start the search */
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMS_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "<<<<< search start FAILED >>>>>, gsa_status:[%u]", 
                gsa_status));
            status = NOT_OK;
            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

        /* user ctx for search stop  */
        g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = (uint32_t )GSA_SEARCH_STOP_SUCCESS;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

        /* stop search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_037_SearchStopAfterCompletion", 
            "GSA_API_Searchstop called for search_handle [%u]", search_handle));
        
        gsa_status = GSA_API_SearchStop(
                        search_handle, 
                        (GSA_SEARCH_STOP_CALLBACK_FN)Test_GSAMS_SearchStopCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "<<<<< search stop FAILED for first time >>>>>, search_handle:[%u], gsa_status:[%u]", 
                search_handle, gsa_status));
            
            status = NOT_OK;
            break;
        }

        /* pend till search stop callback is called OR till set timeout value */
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

		/* Again Stopping, in this case STOP should FAIL */
		/* user ctx for search stop  */
        g_test_gsams_tc_user_ctx.testcase_id = 
                g_test_gsams_search_input_params[indx].testcase_id;
        g_test_gsams_tc_user_ctx.exptd_status = (uint32_t )GSA_SEARCH_STOP_FAILED;

        user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

        /* stop search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_037_SearchStopAfterCompletion", 
            "GSA_API_Searchstop again called for search_handle [%u]", search_handle));
        
        gsa_status = GSA_API_SearchStop(
                        search_handle, 
                        (GSA_SEARCH_STOP_CALLBACK_FN)Test_GSAMS_SearchStopCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "<<<<< search stop FAILED for 2nd time EXPECTED>>>>>, search_handle:[%u], gsa_status:[%u]", 
                search_handle, gsa_status));
            
            status = NOT_OK;
            break;
        }

        /* pend till search stop callback is called OR till set timeout value */
        CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_037_SearchStopAfterCompletion", 
            "GSA_API_SearchGetResultCount called"));

        gsa_status = GSA_API_SearchGetResultCount(search_handle, 
                                                &result_count);

        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[%u]",
                gsa_status));
            status = NOT_OK;
            break;
        }
 
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_037_SearchStopAfterCompletion", 
            "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* Ask for 100 results at a time, navigator plug-in constraint */
            if(result_count > TEST_GSAMS_MAX_RESULTS_100)
            {                    
                partial_data = TEST_GSAMS_MAX_RESULTS_100;
            }
            else
            {
                partial_data = result_count;                    
            }
            
            /********************************** RETRIEVE RESULT **************************/                                
            /* user ctx for search retrieve result */
            g_test_gsams_tc_user_ctx.testcase_id = 
                    g_test_gsams_search_input_params[indx].testcase_id;
            g_test_gsams_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsams_search_input_params[indx].expctd_retrieve_callbk_st;
            g_test_gsams_tc_user_ctx.received_result_count = partial_data;
            g_test_gsams_tc_user_ctx.sys_str_handle = sys_str_handle;

            user_ctx = (GSA_USER_COOKIE)&g_test_gsams_tc_user_ctx;

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "GSA_API_SearchRetrieveResults called"));  
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            partial_data, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMS_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMS_037_SearchStopAfterCompletion", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[%u], gsa_status:[%u]", 
                    search_handle,
                    gsa_status));
                
                status = NOT_OK;
                break;
            }
            else
            {
                /* pend till search retrieve result callback is called OR till set timeout value */
                CoreDroidSemPend(TEST_GSAMS_SEM_OS_TIMEDELAY);
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "result count is 0... No retreival done"));
            g_test_gsams_search_retrieve_result_flag = true;
        }

        /* Local static function used to destroy handles, close search session and to destroy param bag handle */
        status = Test_GSAMS_CloseAndDestroyHandles(sys_str_handle, 
                                                    url_str_handle, 
                                                    object_id_handle, 
                                                    search_handle, 
                                                    param_bag_handle, 
                                                    indx);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "<<<<< Test_GSA_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));

            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            url_str_handle = SYSTEMSTRING_NULL_HANDLE;
            object_id_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMS_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMS_PARAMETER_BAG_INVALID_HANDLE;
        }
        status = OK;
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_037_SearchStopAfterCompletion", 
            "Test_GSAMS_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        status = Test_GSAMS_CloseAndDestroyHandles(sys_str_handle, 
                                                    url_str_handle, 
                                                    object_id_handle, 
                                                    search_handle, 
                                                    param_bag_handle, 
                                                    indx);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMS_037_SearchStopAfterCompletion", 
                "<<<<< Test_GSAMS_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                status));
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
    if(server_info != NULL)
    {
        APIFree(server_info);
    }  

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMS_037_SearchStopAfterCompletion", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%u-%u-%u], status:[%u], result_cnt [%u]",
        indx,
        g_test_gsams_search_input_params[indx].testcase_id,
        g_test_gsams_search_start_flag,
        g_test_gsams_search_retrieve_result_flag,
        g_test_gsams_search_close_flag,
        status, result_count));
    
    if( (g_test_gsams_search_start_flag == true) &&
        (g_test_gsams_search_retrieve_result_flag == true) &&
        (g_test_gsams_search_close_flag == true) &&
        (g_test_gsams_search_stop_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_037_SearchStopAfterCompletion", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
    }
	else if( (g_test_gsams_search_start_flag == true) &&
             ((g_test_gsams_search_retrieve_result_flag == false) && result_count <= 0) &&
             (g_test_gsams_search_close_flag == true) &&
             (g_test_gsams_search_stop_flag == true) &&
             (status == OK))
    {
    
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_037_SearchStopAfterCompletion", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));

    }
    else 
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMS_037_SearchStopAfterCompletion", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsams_search_input_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMS_037_SearchStopAfterCompletion", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsams_search_input_params[indx].testcase_id, status));
    
    return (status);
}




