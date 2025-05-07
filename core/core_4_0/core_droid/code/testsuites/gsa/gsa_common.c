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
*  File Name           : gsa_common.c
*  Author              : Sandesh Reddy
*  Originated          : 06/08/2012
*
*  Description         : This file contains GSA common funtions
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

/* Intramodule includes */
#include "gsa_testcase.h"

/* MACRO DECLERATIONS */
/* none */


/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */


/* STATIC VARIABLE DECLERATIONS */
/* none */


/* GLOBAL VARIABLE DECLERATIONS */
extern bool g_test_gsa_search_start_flag;               /* used for TC validation flag for search start */
extern bool g_test_gsa_search_retrieve_result_flag;     /* used for TC validation flag for search retrieve */
extern bool g_test_gsa_search_close_flag;               /* used for TC validation flag for search close */
extern bool g_test_gsa_search_stop_flag;                /* used for TC validation flag for search stop */
extern bool g_test_gsa_autocomp_create_sess_flag;      /* used for TC validation flag for autocomp create */
extern bool g_test_gsa_autocomp_start_flag;            /* used for TC validation flag for autocomp start */
extern bool g_test_gsa_autocomp_destroy_sess_flag;     /* used for TC validation flag for autocomp destroy */
extern bool g_test_gsa_autocomp_stop_flag;             /* used for TC validation flag for autocomp stop */

/* STATIC FUNCTION DECLERATIONS */

static void Test_GSA_SysStringCompAndGetBytes(GSA_STRING_TYPE string_type,
                                    GSA_SYSTEM_STRING system_string,
                                    GSA_USER_COOKIE user_ctx);
static void Test_GSA_SysStringGetBytes(GSA_SYSTEM_STRING system_string);
static void Test_GSA_GetResultElemsForDVREvent(GSA_RESULT_ELEM *node_data,
                                 GSA_USER_COOKIE user_ctx);
static void Test_GSA_GetResultElemsForSIEvent(GSA_RESULT_ELEM *node_data,
                                 GSA_USER_COOKIE user_ctx);
static void Test_GSA_GetResultElemsForVODAsset(GSA_RESULT_ELEM *node_data,
                                 GSA_USER_COOKIE user_ctx);
static void Test_GSA_AnalyseSearchNodeData(GSA_RESULT_ELEM * node_data, 
                                    GSA_USER_COOKIE user_ctx);
static void Test_GSA_AnalyseAutocompNodeData(
                                    GSA_AUTOCOMPLETE_RESULT_ELEMENT * node_data, 
                                    GSA_USER_COOKIE user_ctx);


/* GLOBAL FUNCTION DECLERATIONS */
/*none */

/* STATIC FUNCTION IMPLEMENTATIONS */
/******************************************************************************
 * Function Name : Test_GSA_SysStringCompAndGetBytes
 *
 * Description   : system string get bytes for system string handle
 *
 * Param         : [in]GSA_STRING_TYPE string_type,
 *                 [in]GSA_SYSTEM_STRING system_string
 *
 * Return        :  NONE
 *****************************************************************************/
static void Test_GSA_SysStringCompAndGetBytes(GSA_STRING_TYPE string_type,
                                            GSA_SYSTEM_STRING system_string,
                                            GSA_USER_COOKIE user_ctx)
{
    SYSTEM_STATUS               sys_status;
    SYSTEMSTRING_CompareResult  sys_str_compare_rslt;
    uint32_t                    actual_length = 0;
    uint8_t                     buffer[20] = {0}; 
    SYSTEMLANG_ISO639           language;
    TEST_GSA_USER_CTX_DATA * testcase_user_ctx; 
    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SysStringCompAndGetBytes", 
        "string_type = [%u], system_string = [%u] =  --Entry",
        string_type,system_string));

    if(string_type == GSA_STRING_TYPE_SYSTEM_STRING)
    {
        /* compare strings */
        sys_status = SYSTEMSTRING_Compare(
                    testcase_user_ctx->sys_str_handle, 
                    system_string, 
                    language, 
                    &sys_str_compare_rslt);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_SysStringCompAndGetBytes from DVR", 
                "<<<<< SYSTEMSTRING_Compare failed  >>>>>, sys_status:[0x%x]",
                sys_status));
        }

        /* get bytes */
        actual_length = 0;
        memset(buffer, 0x00, 20);
        sys_status = SYSTEMSTRING_GetBytes( 
                    system_string, 
                    SYSTEMSTRING_ENCODING_UNCHANGED, 
                    sizeof(buffer), 
                    &actual_length, 
                    buffer);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_SysStringCompAndGetBytes from DVR", 
                "<<<<< SYSTEMSTRING_GetBytes >>>>>, sys_status:[0x%x]",
                sys_status));
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SysStringCompAndGetBytes from DVR", 
            "SYSTEMSTRING_GetBytes for O/P str, sys_status:[0x%x], actual_length:[%d], string_name:[%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c]",
            sys_status,
            actual_length,
            buffer[0], buffer[1], buffer[2], buffer[3], buffer[4],
            buffer[5], buffer[6], buffer[7], buffer[8], buffer[9],
            buffer[10], buffer[11], buffer[12], buffer[13], buffer[14],
            buffer[15], buffer[16], buffer[17], buffer[18], buffer[19]));         
    }
}

/******************************************************************************
 * Function Name : Test_GSA_SysStringGetBytes
 *
 * Description   : system string get bytes for system string handle
 *
 * Param         : [in]GSA_SYSTEM_STRING system_string
 *
 * Return        :  NONE
 *****************************************************************************/
static void Test_GSA_SysStringGetBytes(GSA_SYSTEM_STRING system_string)
{
    SYSTEM_STATUS               sys_status;
    uint32_t                    actual_length = 0;
    uint8_t                     buffer[20] = {0}; /* BB: check the array size */    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SysStringGetBytes", 
        "system_string = [%u] =  --Entry",
        system_string));


        /* get bytes */
        actual_length = 0;
        memset(buffer, 0x00, 20);
        sys_status = SYSTEMSTRING_GetBytes( 
                    system_string, 
                    SYSTEMSTRING_ENCODING_UNCHANGED, 
                    sizeof(buffer), 
                    &actual_length, 
                    buffer);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_SysStringGetBytes from DVR", 
                "<<<<< SYSTEMSTRING_GetBytes for collapse_title >>>>>, sys_status:[0x%x]",
                sys_status));
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SysStringGetBytes from DVR", 
            "SYSTEMSTRING_GetBytes for O/P str for collapse_title, sys_status:[0x%x], actual_length:[%d], collapse_title:[%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c]",
            sys_status,
            actual_length,
            buffer[0], buffer[1], buffer[2], buffer[3], buffer[4],
            buffer[5], buffer[6], buffer[7], buffer[8], buffer[9],
            buffer[10], buffer[11], buffer[12], buffer[13], buffer[14],
            buffer[15], buffer[16], buffer[17], buffer[18], buffer[19]));
}
/******************************************************************************
 * Function Name : Test_GSA_GetResultElemsForDVREvent  
 *
 * Description   : get result element for node data of DVR event
 *
 * Param         : [in] GSA_RESULT_ELEM * node_data
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
static void Test_GSA_GetResultElemsForDVREvent(GSA_RESULT_ELEM * node_data,
                                 GSA_USER_COOKIE user_ctx)
{

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent", "from DVR EVENT Entry"));

    /* system string get bytes for result name */ 
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
           "Test_GSA_GetResultElemsForDVREvent", 
           "Test_GSA_SysStringCompAndGetBytes for result name called"));    
    Test_GSA_SysStringCompAndGetBytes(node_data->elem.dvr_info.result_name.string_type,
                                node_data->elem.dvr_info.result_name.string.system_string,
                                user_ctx);

     /* system string get bytes for sort name */ 
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
           "Test_GSA_GetResultElemsForDVREvent", 
           "Test_GSA_SysStringCompAndGetBytes for sort name called"));
    Test_GSA_SysStringCompAndGetBytes(node_data->elem.dvr_info.sort_name.string_type,
                                node_data->elem.dvr_info.sort_name.string.system_string,
                                user_ctx);
    /* locator */
    /* BB: to be updated */

    /* recorded_time */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent from DVR", "recorded_time:[%u]",
        node_data->elem.dvr_info.recorded_time));

    /* dvr_flag */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent from DVR", "dvr_flag:[%u]",
        node_data->elem.dvr_info.dvr_flag));

    /* series_id */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent from DVR", "series_id:[%u]",
        node_data->elem.dvr_info.series_id));

    /* duration */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent from DVR", "duration:[%u]",
        node_data->elem.dvr_info.duration));

    /* price */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent from DVR", "price:[%u]",
        node_data->elem.dvr_info.price));

    /* epg_info_bits */
    /* BB: to be updated */

    /* genre */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent from DVR", "genre:[%u]",
        node_data->elem.dvr_info.genre));

    /* sub_genre */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent from DVR", "sub_genre:[%u]",
        node_data->elem.dvr_info.sub_genre));

    /* content */
    /* BB: to be updated */

    /* parental_rating */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent from DVR", 
        "parental_rating:[%u]",
        node_data->elem.dvr_info.parental_rating));

    /* star_rating */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent from DVR", "star_rating:[%u]",
        node_data->elem.dvr_info.star_rating));

    /* year_of_release */
    /* BB: to be updated */

    /* season_num */
    /* BB: to be updated */

    /* episode_num */
    /* BB: to be updated */

    /* date */
    /* BB: to be updated */

    /* thumbnail_url */
    /* BB: to be updated */

    /* recording_state */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent from DVR", 
        "recording_state:[%u]",
        node_data->elem.dvr_info.recording_state));

    /* extended_info */
    /* BB: to be updated */

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForDVREvent", "from DVR EVENT xit"));

}

/******************************************************************************
 * Function Name : Test_GSA_GetResultElemsForSIEvent  
 *
 * Description   : get result element for node data of SI event
 *
 * Param         : [in] GSA_RESULT_ELEM * node_data
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
static void Test_GSA_GetResultElemsForSIEvent(GSA_RESULT_ELEM * node_data,
                                 GSA_USER_COOKIE user_ctx)
{

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent", "from SI EVENT Entry"));

    /* system string get bytes for result name */ 
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
           "Test_GSA_GetResultElemsForSIEvent", 
           "Test_GSA_SysStringCompAndGetBytes for result name called"));    
    Test_GSA_SysStringCompAndGetBytes(node_data->elem.si_info.result_name.string_type,
                                node_data->elem.si_info.result_name.string.system_string,
                                user_ctx);

     /* system string get bytes for sort name */ 
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
           "Test_GSA_GetResultElemsForSIEvent", 
           "Test_GSA_SysStringCompAndGetBytes for sort name called"));
    Test_GSA_SysStringCompAndGetBytes(node_data->elem.si_info.sort_name.string_type,
                                node_data->elem.si_info.sort_name.string.system_string,
                                user_ctx);

    /* locator type */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", "type:[%u]",
        node_data->elem.si_info.locator.type));

    /* locator */
    /* BB: need to update */

    /* start time */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", 
        "start_time:[%u]",
        node_data->elem.si_info.start_time));

    /* event_flag */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", 
        "event_flag:[%u]",
        node_data->elem.si_info.event_flag));

    /* duration */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", "duration:[%u]",
            node_data->elem.si_info.duration));

    /* price */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", "price:[%u]",
        node_data->elem.si_info.price));

    /* series_id */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", "series_id:[%u]",
        node_data->elem.si_info.series_id));

    /* epg_info_bits */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", 
        "epg_info_bits:[%u]",
        node_data->elem.si_info.epg_info_bits));

    /* genre */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", "genre:[%u]",
        node_data->elem.si_info.genre));

    /* sub_genre */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", "sub_genre:[%u]",
        node_data->elem.si_info.sub_genre));

    /* content */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", "content:[%u]",
        node_data->elem.si_info.content));

    /* parental_rating */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", 
        "parental_rating:[%u]",
        node_data->elem.si_info.parental_rating));

    /* star_rating */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", 
        "star_rating:[%u]",
        node_data->elem.si_info.star_rating));

    /* year_of_release */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", 
        "year_of_release:[%u]",
        node_data->elem.si_info.year_of_release));          

    /* season_num */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", "season_num:[%u]",
        node_data->elem.si_info.season_num));

    /* episode_num */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", 
        "episode_num:[%u]",
        node_data->elem.si_info.episode_num));

    /* date */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent from SI", "date:[0x%x]",
        node_data->elem.si_info.date));

   /* system string get bytes for Thumbnail URL */ 
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
           "Test_GSA_GetResultElemsForSIEvent", 
           "Test_GSA_SysStringCompAndGetBytes for Thumbnail url called"));
    Test_GSA_SysStringGetBytes(node_data->elem.si_info.thumbnail_url);

    /* extended_info */
    /* BB: need to update */

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_GetResultElemsForSIEvent", "from SI EVENT Exit"));
}

/******************************************************************************
 * Function Name : Test_GSA_GetResultElemsForVODAsset  
 *
 * Description   : get result element for node data of VOD asset
 *
 * Param         : [in] GSA_RESULT_ELEM * node_data
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
static void Test_GSA_GetResultElemsForVODAsset(GSA_RESULT_ELEM * node_data,
                                 GSA_USER_COOKIE user_ctx)
{

   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset", "from VOD ASSET Entry"));

   /* content identifier */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
      "Test_GSA_GetResultElemsForVODAsset from VOD", "content_identifier:[%s]",
       node_data->content_identifier));

   /* system string get bytes for result name */ 
   DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
          "Test_GSA_GetResultElemsForVODAsset", 
          "Test_GSA_SysStringCompAndGetBytes for result name called"));    
   Test_GSA_SysStringCompAndGetBytes(node_data->elem.vod_info.result_name.string_type,
                               node_data->elem.vod_info.result_name.string.system_string,
                               user_ctx);

    /* system string get bytes for sort name */ 
   DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
          "Test_GSA_GetResultElemsForVODAsset", 
          "Test_GSA_SysStringCompAndGetBytes for sort name called"));
   Test_GSA_SysStringCompAndGetBytes(node_data->elem.vod_info.sort_name.string_type,
                               node_data->elem.vod_info.sort_name.string.system_string,
                               user_ctx);

   /* locator type */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "type:[%u]",
       node_data->elem.vod_info.locator.type));

   /* locator */
   /* BB: need to update */

   /* catalogue_id */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", 
       "catalogue_id:[%u]",
       node_data->elem.vod_info.catalogue_id));

   /* group_id */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", 
       "group_id:[%u]",
       node_data->elem.vod_info.group_id));
   
   /* start time */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", 
       "start_time:[%u]",
       node_data->elem.vod_info.start_time));

   /* end time */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", 
       "end_time:[%u]",
       node_data->elem.vod_info.end_time));

   /* duration */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "duration:[%u]",
        node_data->elem.vod_info.duration));

   /* price */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "price:[%u]",
        node_data->elem.vod_info.price));

   /* star_rating */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "star_rating:[%u]",
        node_data->elem.vod_info.star_rating));

   /* rank */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "rank:[%u]",
        node_data->elem.vod_info.rank));

   /* epg_info_bits */
   /* BB: to be updated */
   
   /* genre */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "genre:[%u]",
        node_data->elem.vod_info.genre));

   /* sub_genre */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "sub_genre:[%u]",
        node_data->elem.vod_info.sub_genre));

   /* content */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "content:[%u]",
        node_data->elem.vod_info.content));

   /* parental_rating */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", 
       "parental_rating:[%u]",
        node_data->elem.vod_info.parental_rating));

   /* year_of_release */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", 
       "year_of_release:[%u]",
        node_data->elem.vod_info.year_of_release));

   /* group_type */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "group_type:[%u]",
        node_data->elem.vod_info.group_type));

   /* epg_info_bits_length */
   /* BB: to be updated */

   /* added_time */
   /* BB: to be updated */
   
   /* season_num */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "season_num:[%u]",
        node_data->elem.vod_info.season_num));

   /* episode_num */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "episode_num:[%u]",
        node_data->elem.vod_info.episode_num));

   /* date */
   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset from VOD", "date:[%u]",
        node_data->elem.vod_info.date));

   /* thumbnail_url */
   /* BB: to be updated */

   /* extended_info */
   /* BB: to be updated */

   DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
       "Test_GSA_GetResultElemsForVODAsset", "from VOD ASSET Exit"));
}



/******************************************************************************
 * Function Name : Test_GSA_AnalyseSearchNodeData  
 *
 * Description   : get result element for node data
 *
 * Param         : [in] GSA_RESULT_ELEM * node_data
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
static void Test_GSA_AnalyseSearchNodeData(GSA_RESULT_ELEM * node_data, 
                                            GSA_USER_COOKIE user_ctx)
{
    TEST_GSA_USER_CTX_DATA      * testcase_user_ctx;  
    
    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_AnalyseSearchNodeData", 
        "TC_id:[%u], node_data:[0x%x], node_data->type:[%u]--Entry",
        testcase_user_ctx->testcase_id, node_data, node_data->type));
    
    switch(node_data->type)
    {
        /* Get result node data for DVR event */
        case GSA_RESULT_ELEM_TYPE_DVR_EVENT:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_AnalyseSearchNodeData",
            "Test_GSA_GetResultElemsForDVREvent called"));
            Test_GSA_GetResultElemsForDVREvent(node_data,
                                user_ctx);
        }
        break;

        /* Get result node data for SI event */
        case GSA_RESULT_ELEM_TYPE_SI_EVENT:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_AnalyseSearchNodeData",
            "Test_GSA_GetResultElemsForSIEvent called"));
            Test_GSA_GetResultElemsForSIEvent(node_data,
                                user_ctx);
        }
        break;

        /* Get result node data for VOD asset */
        case GSA_RESULT_ELEM_TYPE_VOD_ASSET:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_AnalyseSearchNodeData",
            "Test_GSA_GetResultElemsForVOSAsset called"));
            Test_GSA_GetResultElemsForVODAsset(node_data,
                                user_ctx);
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_AnalyseSearchNodeData", 
                "<<<<< default case >>>>>, node_data->type:[%u]",
                node_data->type));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_AnalyseSearchNodeData", "TC_id:[%u]--Exit", 
        testcase_user_ctx->testcase_id));
}

/* GLOBAL FUNCTION IMPLEMENTATIONS */
/******************************************************************************
 * Function Name : Test_GSA_SearchStartCallbck  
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
void Test_GSA_SearchStartCallbck(GSA_OPERATION_HANDLE op_handle,
                                GSA_SEARCH_STATUS search_status, 
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSA_USER_CTX_DATA * testcase_user_ctx;

    //param_bag = param_bag; /* PC Lint 715 */
    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SearchStartCallbck", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%u], op_handle:[0x%x] --Entry",
        testcase_user_ctx->testcase_id, testcase_user_ctx->exptd_status,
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

        g_test_gsa_search_start_flag = true;
        
        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SearchStartCallbck", 
            "CoreDroidSemPost called on SearchStart"));
        CoreDroidSemPost();
    }
    else
    {
        /* do not consider initiated and progress status */
        if( (search_status == GSA_SEARCH_STATUS_INITIATED) ||
            (search_status == GSA_SEARCH_STATUS_IN_PROGRESS)
          )
        {
            /* do nothing */
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", 
                "<<<<< tc_id:[%u] search start FAILED >>>>>",
                testcase_user_ctx->testcase_id));

            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_SearchStartCallbck", 
                "CoreDroidSemPost called on SearchStart"));
            CoreDroidSemPost();
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_SearchStartCallbck", "tc_id:[%u] --Exit",
        testcase_user_ctx->testcase_id));   
}


/******************************************************************************
 * Function Name : Test_GSA_SearchRetrieveResultsCallbck  
 *
 * Description   : Callback function to search retrieve result api, test case  
 *                 validation flag is made true if configured status and 
 *                 callback status are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE search_handle
 *                 [in] GSA_RESULT_SYSTEM_DLIST result_list 
 *                 [in] GSA_SEARCH_RESULT_RETRIEVAL_STATUS status
 *                 [in] uint32_t start_indx
 *                 [in] uint32_t nb_elem
 *                 [in] GSA_PARAMETER_BAG param_bag
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_GSA_SearchRetrieveResultsCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                                uint32_t start_indx,
                                uint32_t nb_elem,
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx)
{
    SYSTEM_STATUS               sys_status;
    uint32_t                    num_of_nodes;
    uint32_t                    node_count = 0;
    SYSTEMUTIL_DLIST_ListNode_t node;
    GSA_RESULT_ELEM             * node_data = NULL;
    TEST_GSA_USER_CTX_DATA      * testcase_user_ctx;


    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;
    start_indx = start_indx; /* PC Lint 715 */
    //param_bag = param_bag; /* PC Lint 715 */
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SearchRetrieveResultsCallbck", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%u], [user_ctx_rslt_ct - nb_elem]::[%u-%u], search_handle:[0x%x]--Entry",
        testcase_user_ctx->testcase_id, testcase_user_ctx->exptd_status, status, 
        testcase_user_ctx->received_result_count, nb_elem, search_handle));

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
                "search retrieve rslt", "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(testcase_user_ctx->exptd_status == (uint32_t)status)
    {
        do
        {
            if(nb_elem == 0)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "search retrieve rslt", 
                    "<<<<< number of element is equal zero. No need to fetch node data >>>>>"));
                
                g_test_gsa_search_retrieve_result_flag = true;

                /* post semaphore */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSA_SearchRetrieveResultsCallbck",
                    "For nb_elem equal to zero, CoreDroidSemPost called"));
                CoreDroidSemPost();
                
                break;
            }
            /* get the number of nodes from SYSTEM DLIST */
            sys_status = SYSTEMUTIL_DLIST_Count(result_list, &num_of_nodes);
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "search retrieve rslt", 
                    "<<<<< SYSTEMUTIL_DLIST_Count FAILED >>>>>, sys_status:[0x%x]",
                    sys_status));

                break;
            }

            printf("\n============================ RESULT LIST DATA START ============================\n");
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "SYSTEMUTIL_DLIST_Count, result_list:[0x%x], num_of_nodes:[%u], sys_status:[0x%x]", 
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
                        "<<<<< SYSTEMUTIL_DLIST_RemoveFirst FAILED >>>>>, sys_status:[0x%x]",
                        sys_status));
                }

                printf("\n---------------------------- NODE DATA START ----------------------------\n");
            
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "search retrieve rslt", 
                    "SYSTEMUTIL_DLIST_RemoveFirst, num_of_nodes:[%u], node_count:[%u], node:[0x%x]",
                    num_of_nodes, node_count, node));               

                /* get the data items associated with node */
                node_data = (GSA_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(node);
                if(node_data != NULL)
                {
                    /* analyse node data */
                    Test_GSA_AnalyseSearchNodeData(node_data, user_ctx);

                    /* free memory allocated for result element */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt", "GSA_API_DestroyResultElement, node_data:[0x%x]",
                        node_data));
                    GSA_API_DestroyResultElement((void *)node_data,
                                            GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt Callbck", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeGet is NULL >>>>>, node_data:[0x%x]",
                        node_data));
                }
                printf("\n---------------------------- NODE DATA END ----------------------------\n");
                /* destroy node */
                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeDestroy FAILED >>>>>, sys_status:[0x%x]",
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
                g_test_gsa_search_retrieve_result_flag = true;
            }
            
            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_SearchRetrieveResults", 
                "CoreDroidSemPost called on SearchRetrieveResults"));
            CoreDroidSemPost();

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
                    "<<<<< SYSTEMUTIL_DLIST_Destroy FAILED >>>>>, sys_status:[0x%x]",
                    sys_status));
            }
            printf("\n============================ RESULT LIST DATA END ============================\n");
            
        }while(0);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search retrieve rslt", 
            "<<<<< recieved unwanted status >>>>>, TC_id:[%u], [exptd_st-status]::[%u-%u]",
            testcase_user_ctx->testcase_id, testcase_user_ctx->exptd_status,
            status));

        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SearchRetrieveResultsCallbck", 
            "CoreDroidSemPost called on SearchRetrieveResults"));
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
            "<<<<< SYSTEMUTIL_DLIST_Destroy FAILED >>>>>, sys_status:[0x%x]",
            sys_status));
    }
#endif

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_SearchRetrieveResultsCallbck", "TC_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}


/******************************************************************************
 * Function Name : Test_GSA_SearchCloseCallbck  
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
void Test_GSA_SearchCloseCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_CLOSE_STATUS status,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSA_USER_CTX_DATA * testcase_user_ctx;


    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_SearchCloseCallbck", 
        "[TC_id][expted_st-actual_st]::[%u][%u-%u], search_handle:[0x%x] --Entry", 
        testcase_user_ctx->testcase_id, testcase_user_ctx->exptd_status, status, 
        search_handle));

    switch(status)
    {
        case GSA_SEARCH_CLOSE_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "close Callbck", "GSA_SEARCH_CLOSE_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_CLOSE_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "close Callbck", "GSA_SEARCH_CLOSE_FAILED"));
        }
        break;

        case GSA_SEARCH_CLOSE_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "close Callbck", "GSA_SEARCH_CLOSE_SUCCESS"));
        }
        break;

        case GSA_SEARCH_CLOSE_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "close Callbck", "GSA_SEARCH_CLOSE_STATUS_LAST_VALUE"));
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "clos Callbck", "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(status == (GSA_SEARCH_CLOSE_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search close Callbck", 
            "<<<<< tc_id:[%u] search close SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        g_test_gsa_search_close_flag = true;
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
        "Test_GSA_SearchCloseCallbck", 
        "CoreDroidSemPost called on SearchClose"));
    CoreDroidSemPost();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_SearchCloseCallbck", "TC_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}


/******************************************************************************
 * Function Name : Test_GSA_SysStrCreate
 *
 * Description   : Create the system string for the search string provided 
 *                 and return the system string handle.
 *
 * Param         : [in]uint8_t *search_str,
 *                 [out]SYSTEMSTRING_Handle *sys_str_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS Test_GSA_SysStrCreate(uint8_t *search_str,
                            SYSTEMSTRING_Handle *sys_str_handle)
{
    SYSTEM_STATUS   sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    uint32_t        str_actual_length = 0;
    uint8_t         buff[70] = {0}; 
    uint16_t        i = 0;
    STATUS          status = OK;
    SYSTEMLANG_ISO639 language;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SysStrCreate", "--Entry"));

    /* map the language to be used in system string create */
    sys_status = SYSTEMLANG_MapIso639((uint8_t*)TEST_GSA_SYSTEM_LANG_ISO639_ENG,
                                        &language);
    if(sys_status != SYSTEMLANG_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SysStrCreate", 
            "<<<<< SYSTEMLANG_MapIso639 FAILED >>>>>, sys_status:[0x%x]", 
            sys_status));

        status = NOT_OK;
    }

    /* get system string handle from system string create */
    sys_status = SYSTEMSTRING_Create(search_str,
                                    (uint8_t)strlen((const int8_t *)search_str),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    true, 
                                    sys_str_handle);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SysStrCreate", 
            "<<<<< SYSTEMSTRING_Create FAILED >>>>>, *sys_str_handle:[0x%x], sys_status:[0x%x]", 
            *sys_str_handle, sys_status));

        status = NOT_OK;
    }

#if 1 /* enable it for debug purpose only */
    /* Get a byte representation of the string in a given encoding,
     * without null terminator 
     */
    sys_status = SYSTEMSTRING_GetBytes(*sys_str_handle, 
                                        SYSTEMSTRING_ENCODING_UNCHANGED, 
                                        strlen((const int8_t *)search_str),
                                        &str_actual_length, 
                                        buff);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SysStrCreate", 
            "<<<<< SYSTEMSTRING_GetBytes FAILED >>>>>, *sys_str_handle:[0x%x], sys_status:[0x%x]",
            *sys_str_handle, sys_status));
        
        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_SysStrCreate", 
        "SYSTEMSTRING_GetBytes for I/P str, sys_status:[0x%x], str len:[%u], str_actual_length:[%u], buff:[",
        sys_status, strlen((const int8_t *)search_str), str_actual_length));
    for(i = 0; i < 70; i++)
    {
        printf("%c", buff[i]);
    }
    printf("]\n");
#endif

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SysStrCreate", 
        "*sys_str_handle:[0x%x], sys_status:[0x%x], status:[%u] --Exit", 
        *sys_str_handle, sys_status, status));
    
    return (status);
}



/******************************************************************************
 * Function Name : Test_GSA_SystemStrCreate
 *
 * Description   : Create the system string for the search string provided 
 *                 and return the system string handle.
 *
 * Param         : [in]uint8_t *search_str,
 *                 [out]SYSTEMSTRING_Handle *sys_str_handle
 *                 [in]uint8_t *iso_lang
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS Test_GSA_SystemStrCreate(uint8_t *search_str,
                                    SYSTEMSTRING_Handle *sys_str_handle,
                                    uint8_t *iso_lang)
{
    SYSTEM_STATUS   sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    uint32_t        str_actual_length = 0;
    uint8_t         buff[70] = {0};
    uint16_t        i = 0;
    STATUS          status = OK;
    SYSTEMLANG_ISO639 language;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SystemStrCreate", "--Entry"));

    /* map the language to be used in system string create */
    sys_status = SYSTEMLANG_MapIso639((uint8_t*)iso_lang, &language);
    if(sys_status != SYSTEMLANG_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SystemStrCreate", 
            "<<<<< SYSTEMLANG_MapIso639 FAILED >>>>>, sys_status:[0x%x]", 
            sys_status));

        status = NOT_OK;
    }

    /* get system string handle from system string create */
    sys_status = SYSTEMSTRING_Create(search_str,
                                    (uint8_t)strlen((const int8_t *)search_str),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    true, 
                                    sys_str_handle);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SystemStrCreate", 
            "<<<<< SYSTEMSTRING_Create FAILED >>>>>, *sys_str_handle:[0x%x], sys_status:[0x%x]", 
            *sys_str_handle, sys_status));

        status = NOT_OK;
    }

#if 1 /* enable it for debug purpose only */
    /* Get a byte representation of the string in a given encoding,
     * without null terminator 
     */
    sys_status = SYSTEMSTRING_GetBytes(*sys_str_handle, 
                                        SYSTEMSTRING_ENCODING_UNCHANGED, 
                                        strlen((const int8_t *)search_str),
                                        &str_actual_length, 
                                        buff);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SystemStrCreate", 
            "<<<<< SYSTEMSTRING_GetBytes FAILED >>>>>, *sys_str_handle:[0x%x], sys_status:[0x%x]",
            *sys_str_handle, sys_status));
        
        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_SystemStrCreate", 
        "SYSTEMSTRING_GetBytes for I/P str, sys_status:[0x%x], str len:[%u], str_actual_length:[%u], buff:[",
        sys_status, strlen((const int8_t *)search_str), str_actual_length));
    for(i = 0; i < 70; i++)
    {
        printf("%c", buff[i]);
    }
    printf("]\n");
#endif

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_SystemStrCreate", 
        "*sys_str_handle:[0x%x], sys_status:[0x%x], status:[%u] --Exit", 
        *sys_str_handle, sys_status, status));
    
    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_CreateSysLocatorAndSetProp
 *
 * Description   : Create the system locator and set property id
 *
 * Param         : [in]SYSTEMLOCATOR_Protocol sys_loc_protocol,
 *                 [in]SYSTEMLOCATOR_Type sys_loc_type,
 *                 [out]SYSTEMLOCATOR_Handle *sys_loc_handle,
 *                 [in]SYSTEMLOCATOR_Propid sys_loc_prop_id,
 *                 [in]uint8_t *property_value
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS Test_GSA_CreateSysLocatorAndSetProp(
                                    SYSTEMLOCATOR_Protocol sys_loc_protocol,
                                    SYSTEMLOCATOR_Type sys_loc_type,
                                    SYSTEMLOCATOR_Handle *sys_loc_handle,
                                    SYSTEMLOCATOR_Propid sys_loc_prop_id,
                                    uint8_t *property_value)
{
    STATUS status = OK;
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_GSA_CreateSysLocatorAndSetProp",
        "sys_loc_protocol:[%u], sys_loc_type:[%u],\nsys_loc_prop_id:[0x%x], property_value:[%s] ------ Entry", 
        sys_loc_protocol, sys_loc_type, sys_loc_prop_id, property_value));

    do
    {
        sys_status = SYSTEMLOCATOR_CreateEmpty(sys_loc_protocol, 
                                                sys_loc_type, 
                                                sys_loc_handle);
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_GSA_CreateSysLocatorAndSetProp",
                "SYSTEMLOCATOR_CreateEmpty failed with sys_loc_handle:[0x%x], sys_status:[0x%x]", 
                *sys_loc_handle, sys_status));

            status = NOT_OK;
            break;
        }

        sys_status = SYSTEMLOCATOR_SetStringProperty(*sys_loc_handle, 
                                                    sys_loc_prop_id, 
                                                    property_value);
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_GSA_CreateSysLocatorAndSetProp",
                "SYSTEMLOCATOR_SetStringProperty failed sys_status:[0x%x]", 
                sys_status));

            status = NOT_OK;
            break;
        }
    }
    while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_GSA_CreateSysLocatorAndSetProp",
        "status:[%u]------ Exit", status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_GSA_SearchStopCallbck  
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
void Test_GSA_SearchStopCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_STOP_STATUS stop_status,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSA_USER_CTX_DATA * testcase_user_ctx;


    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_SearchStopCallbck", 
        "[TC_id][expted_st-actual_st]::[%u][%u-%u], search_handle:[0x%x] --Entry", 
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

        g_test_gsa_search_stop_flag = true;

        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSA_SearchStopCallbck", "CoreDroidSemPost called"));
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
        "Test_GSA_SearchStopCallbck", "TC_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}
/*lint -e778*/ /*Constant expression evaluates to 0 in operation '&'*/
/******************************************************************************
 * Function Name : Test_GSA_AutocompRetrieveResults
 *
 * Description   : Callback function to autocomp retrieve result api, test case  
 *                 validation flag is made true if configured status and 
 *                 callback status are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE autocomp_handle
 *                 [in] GSA_RESULT_SYSTEM_DLIST result_list
 *                 [in] uint32_t num_result_elems
 *                 [in] GSA_SYSTEM_STRING next_char_set
 *                 [in] uint32_t max_available_results
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : STATUS, OK on success
 *                         NOT_OK on FAILURE    
 *                  
 *****************************************************************************/
static void Test_GSA_AutocompRetrieveResults(GSA_OPERATION_HANDLE autocomp_handle,
                                        GSA_RESULT_SYSTEM_DLIST result_list,
                                        uint32_t num_result_elems,
                                        GSA_SYSTEM_STRING next_char_set,
                                        uint32_t max_available_results,
                                        GSA_USER_COOKIE user_ctx)
{
    SYSTEM_STATUS                   sys_status;
    uint32_t                        num_of_nodes;
    uint32_t                        node_count = 0;
    SYSTEMUTIL_DLIST_ListNode_t     node;
    TEST_GSA_USER_CTX_DATA          * testcase_user_ctx;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT * node_data = NULL;


    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;
    next_char_set = next_char_set; /* PC Lint 715 warning */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_AutocompRetrieveResults", 
        "[tc_id][num_result_elems][max_available_results]::[%u][%u][%u], [autocomp_handle]:[0x%x]--Entry",
        testcase_user_ctx->testcase_id, 
        num_result_elems, max_available_results, autocomp_handle));

    do
    {
        if(result_list != NULL)
        {
            /* get the number of nodes from SYSTEM DLIST */
            sys_status = SYSTEMUTIL_DLIST_Count(result_list, &num_of_nodes);
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "autocomp retrieve rslt", 
                    "<<<<< SYSTEMUTIL_DLIST_Count FAILED >>>>>, sys_status:[0x%x]",
                    sys_status));

                break;
            }

            printf("\n============================ RESULT LIST DATA START ============================\n");
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp retrieve rslt", 
                "SYSTEMUTIL_DLIST_Count, result_list:[0x%x], num_of_nodes:[%u], num_result_elems:[%u], sys_status:[0x%x]", 
                result_list, num_of_nodes, num_result_elems, sys_status));

            for(node_count = 0; node_count < num_of_nodes; node_count++)
            {
                /* get the node */
                node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(result_list, &node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "autocomp retrieve rslt", 
                        "<<<<< SYSTEMUTIL_DLIST_RemoveFirst FAILED >>>>>, sys_status:[0x%x]",
                        sys_status));
                }

                printf("\n---------------------------- NODE DATA START ----------------------------\n");
            
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "autocomp retrieve rslt", 
                    "SYSTEMUTIL_DLIST_RemoveFirst, num_of_nodes:[%u], node_count:[%u], node:[0x%x]",
                    num_of_nodes, node_count, node));               

                /* get the data items associated with node */
                node_data = (GSA_AUTOCOMPLETE_RESULT_ELEMENT *)SYSTEMUTIL_DLIST_NodeGet(node);
                if(node_data == NULL)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "autocomp retrieve rslt Callbck", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeGet is NULL >>>>>, node_data:[0x%x]",
                        node_data));
                }       

                /* analyse node data */
                Test_GSA_AnalyseAutocompNodeData(node_data, user_ctx);

                /* free memory allocated for result element */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "autocomp retrieve rslt", "GSA_API_DestroyResultElement, node_data:[0x%x]",
                    node_data));
                GSA_API_DestroyResultElement(
                                        (void *)node_data,
                                        GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);  
                printf("\n---------------------------- NODE DATA END ----------------------------\n");

                /* destroy node */
                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "autocomp retrieve rslt", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeDestroy FAILED >>>>>, sys_status:[0x%x]",
                        sys_status));
                }   
            }           

            /* destroy the result list */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp retrieve rslt", "SYSTEMUTIL_DLIST_Destroy, result_list:[0x%x]",
                result_list));
            sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "autocomp retrieve rslt", 
                    "<<<<< SYSTEMUTIL_DLIST_Destroy FAILED >>>>>, sys_status:[0x%x]",
                    sys_status));
            }
            printf("\n============================ RESULT LIST DATA END ============================\n");
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp retrieve rslt", 
                "<<<<< result_list is NULL >>>>>"));
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_AutocompRetrieveResults", "TC_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}


/******************************************************************************
 * Function Name : Test_GSA_AnalyseAutocompNodeData  
 *
 * Description   : Analyse the autocomp node_data
 *
 * Param         : [in] GSA_AUTOCOMPLETE_RESULT_ELEMENT * node_data
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
static void Test_GSA_AnalyseAutocompNodeData(
                                GSA_AUTOCOMPLETE_RESULT_ELEMENT * node_data, 
                                GSA_USER_COOKIE user_ctx)
{
    SYSTEM_STATUS               sys_status;
    TEST_GSA_USER_CTX_DATA      * testcase_user_ctx;
    uint32_t                    actual_length = 0;
    uint8_t                     buffer[20] = {0};    
    

    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_AnalyseAutocompNodeData", 
        "TC_id:[%u], node_data:[0x%x] --Entry",
        testcase_user_ctx->testcase_id, node_data));

    if(node_data != NULL)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "autocomp node_data", 
        "TC_id:[%u], string_type:[%u]", 
        testcase_user_ctx->testcase_id, 
        node_data->result_name.string_type));   

        if( node_data->result_name.string_type == 
            GSA_STRING_TYPE_SYSTEM_STRING)
        {
            /* get bytes */
            sys_status = SYSTEMSTRING_GetBytes(
                        node_data->result_name.string.system_string, 
                        SYSTEMSTRING_ENCODING_UNCHANGED, 
                        sizeof(buffer), 
                        &actual_length, 
                        buffer);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "autocomp node data", 
                    "<<<<< SYSTEMSTRING_GetBytes >>>>>, sys_status:[0x%x]",
                    sys_status));
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp node data", 
                "SYSTEMSTRING_GetBytes for O/P str, sys_status:[0x%x], actual_length:[%u], buff:[%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c]",
                sys_status,
                actual_length,
                buffer[0], buffer[1], buffer[2], buffer[3], buffer[4],
                buffer[5], buffer[6], buffer[7], buffer[8], buffer[9],
                buffer[10], buffer[11], buffer[12], buffer[13], buffer[14],
                buffer[15], buffer[16], buffer[17], buffer[18], buffer[19]));

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp node data", "result_source:[0x%x]",
                node_data->result_source));
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp node data", "nb_results:[%u]",
                node_data->nb_results));
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp node data", "result_attributes:[%u]",
                node_data->result_attributes));
        }
        else if(node_data->result_name.string_type == 
                GSA_STRING_TYPE_PLAIN_STRING)
        {
            /* plain string type */
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "autocomp node_data", 
                "<<<<< plain string_type >>>>> TC_id:[%u], string_type:[%u]", 
                testcase_user_ctx->testcase_id, 
                node_data->result_name.string_type));   
        }
        else
        {
            /* wrong string type */
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "autocomp node_data", 
                "<<<<< wrong string_type >>>>> TC_id:[%u], string_type:[%u]", 
                testcase_user_ctx->testcase_id, 
                node_data->result_name.string_type));   
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "autocomp node_data", 
            "<<<<< node_data is NULL >>>>> TC_id:[%u], node_data:[0x%x]", 
            testcase_user_ctx->testcase_id, node_data));    
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_AnalyseAutocompNodeData", "TC_id:[%u]--Exit", 
        testcase_user_ctx->testcase_id));
}



/******************************************************************************
 * Function Name : Test_GSA_AutocompCreateSessionCallbck  
 *
 * Description   : Callback function to create session api, test case validation 
 *                 flag is made true if configured status and callback status
 *                 are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE autocomp_handle
 *                 [in] GSA_AUTOCOMPLETE_CREATE_STATUS create_status
 *                 [in] GSA_USER_COOKIE user_cxt
 * 
 * Return        : none
 *                  
 *****************************************************************************/                     
void Test_GSA_AutocompCreateSessionCallbck(
                                GSA_OPERATION_HANDLE autocomp_handle,
                                GSA_AUTOCOMPLETE_CREATE_STATUS create_status,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSA_USER_CTX_DATA * testcase_user_ctx;


    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_AutocompCreateSessionCallbck", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%u], autocomp_handle:[0x%x] --Entry",
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status,
        create_status, autocomp_handle));

    switch(create_status)
    {
        case GSA_AUTOCOMPLETE_CREATE_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "create sess callbck", 
                "GSA_AUTOCOMPLETE_CREATE_STATUS_UNDEF"));
        }
        break;

        case GSA_AUTOCOMPLETE_CREATE_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "create sess callbck", "GSA_AUTOCOMPLETE_CREATE_FAILED"));
        }
        break;

        case GSA_AUTOCOMPLETE_CREATE_SUCCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "create sess callbck", "GSA_AUTOCOMPLETE_CREATE_SUCCCESS"));
        }
        break;

        case GSA_AUTOCOMPLETE_CREATE_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "create sess callbck", 
                "GSA_AUTOCOMPLETE_CREATE_STATUS_LAST_VALUE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "create sess callbck", 
                "create_status:[%u] <<<<< default case >>>>>",
                create_status));
        }
        break;
    }

    if(create_status == (GSA_AUTOCOMPLETE_CREATE_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "create sess callbck", 
            "<<<<< tc_id:[%u] create session SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        g_test_gsa_autocomp_create_sess_flag = true;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "create sess callbck", 
            "<<<<< tc_id:[%u] create session FAILED >>>>>",
            testcase_user_ctx->testcase_id));       
    }
    
    /* release semaphore */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_AutocompCreateSessionCallbck", 
        "CoreDroidSemPost called"));
    CoreDroidSemPost();
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_AutocompCreateSessionCallbck", 
        "tc_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}


/******************************************************************************
 * Function Name : Test_GSA_AutocompStartCallbck
 *
 * Description   : Callback function to start autocomp api, test case validation 
 *                 flag is made true if configured status and callback status
 *                 are same.  
 *                  
 * Param         : [in] GSA_OPERATION_HANDLE autocomp_handle
 *                 [in] GSA_RESULT_SYSTEM_DLIST result_list
 *                 [in] uint32_t num_result_elems
 *                 [in] GSA_SYSTEM_STRING next_char_set
 *                 [in] uint32_t max_available_results
 *                 [in] GSA_AUTOCOMPLETE_START_STATUS auto_comp_start_status
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_GSA_AutocompStartCallbck(GSA_OPERATION_HANDLE autocomp_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                uint32_t num_result_elems,
                                GSA_SYSTEM_STRING next_char_set,
                                uint32_t max_available_results,
                                GSA_AUTOCOMPLETE_START_STATUS autocomp_start_status,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSA_USER_CTX_DATA * testcase_user_ctx;


    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_AutocompStartCallbck", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%u], autocomp_handle:[0x%x] --Entry",
        testcase_user_ctx->testcase_id, /* BB: unsigned data type should be printed using %u and %d for signed data type - update in all functions */
        testcase_user_ctx->exptd_status, autocomp_start_status, 
        autocomp_handle));

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_AutocompStartCallbck", 
        "[tc_id][num_result_elems][max_available_results]::[%u][%u][%u]",
        testcase_user_ctx->testcase_id, 
        num_result_elems, max_available_results));

    switch(autocomp_start_status)
    {
        case GSA_AUTOCOMPLETE_START_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp start callbck", 
                "GSA_AUTOCOMPLETE_START_STATUS_UNDEF"));
        }
        break;

        case GSA_AUTOCOMPLETE_START_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp start callbck", "GSA_AUTOCOMPLETE_START_FAILED"));
        }
        break;

        case GSA_AUTOCOMPLETE_START_SUCCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp start callbck", "GSA_AUTOCOMPLETE_START_SUCCCESS"));
        }
        break;

        case GSA_AUTOCOMPLETE_TIME_OUT:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp start callbck", "GSA_AUTOCOMPLETE_TIME_OUT"));
        }
        break;

        case GSA_AUTOCOMPLETE_START_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp start callbck", 
                "GSA_AUTOCOMPLETE_START_STATUS_LAST_VALUE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp start callbck", 
                "autocomp_start_status:[%u] <<<<< default case >>>>>",
                autocomp_start_status));
        }
        break;
    }

    /* retrieve autocomp results */
    Test_GSA_AutocompRetrieveResults(autocomp_handle,
                                    result_list,
                                    num_result_elems,
                                    next_char_set,
                                    max_available_results,
                                    user_ctx);

    if(autocomp_start_status == (GSA_AUTOCOMPLETE_START_STATUS)testcase_user_ctx->exptd_status)
    {
        /* this check added for GSA_TESTCASE_319, num_result_elems
         * should be zero for less time_out limit params set
         */
        if(testcase_user_ctx->testcase_id == GSA_TESTCASE_319)
        {
            if(num_result_elems == 0)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "autocomp start callbck", 
                    "<<<<< tc_id:[%u] autocomp start SUCCESSFUL >>>>>",
                    testcase_user_ctx->testcase_id));

                g_test_gsa_autocomp_start_flag = true;
            }
            else
            {
                /* GSA_TESTCASE_319 fail case */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "autocomp start callbck", 
                    "<<<<< tc_id:[%u] autocomp start FAILED num_result_elems is non zero:[%u] >>>>>",
                    testcase_user_ctx->testcase_id,
                    num_result_elems));
            }

            /* release semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_AutocompStartCallbck", "CoreDroidSemPost called"));
            CoreDroidSemPost();
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp start callbck", 
                "<<<<< tc_id:[%u] autocomp start SUCCESSFUL >>>>>",
                testcase_user_ctx->testcase_id));

            g_test_gsa_autocomp_start_flag = true;

            /* release semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSA_AutocompStartCallbck", "CoreDroidSemPost called"));
            CoreDroidSemPost();
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "autocomp start callbck", 
            "<<<<< tc_id:[%u] autocomp start FAILED >>>>>",
            testcase_user_ctx->testcase_id));       
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_AutocompStartCallbck", 
        "tc_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}


/******************************************************************************
 * Function Name : Test_GSA_AutocompDestroySessionCallbck
 *
 * Description   : Callback function to destroy session api, test case  
 *                 validation flag is made true if configured status and 
 *                 callback status are same.  
 *                  
 * Param         : [in] GSA_OPERATION_HANDLE autocomp_handle
 *                 [in] GSA_AUTOCOMPLETE_DESTROY_STATUS destroy_status
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_GSA_AutocompDestroySessionCallbck(
                                GSA_OPERATION_HANDLE autocomp_handle,
                                GSA_AUTOCOMPLETE_DESTROY_STATUS destroy_status,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSA_USER_CTX_DATA * testcase_user_ctx;


    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_AutocompDestroySessionCallbck", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%u], autocomp_handle:[0x%x] --Entry",
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status,
        destroy_status, autocomp_handle));

    switch(destroy_status)
    {
        case GSA_AUTOCOMPLETE_DESTROY_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "destroy sess callbck", 
                "GSA_AUTOCOMPLETE_DESTROY_STATUS_UNDEF"));
        }
        break;

        case GSA_AUTOCOMPLETE_DESTROY_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "destroy sess callbck", "GSA_AUTOCOMPLETE_DESTROY_FAILED"));
        }
        break;

        case GSA_AUTOCOMPLETE_DESTROY_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "destroy sess callbck", 
                "GSA_AUTOCOMPLETE_DESTROY_SUCCESS"));
        }
        break;

        case GSA_AUTOCOMPLETE_DESTROY_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "destroy sess callbck", 
                "GSA_AUTOCOMPLETE_DESTROY_LAST_VALUE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "destroy sess callbck", 
                "destroy_status:[%u] <<<<< default case >>>>>",
                destroy_status));
        }
        break;
    }

    if(destroy_status == (GSA_AUTOCOMPLETE_DESTROY_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "destroy sess callbck", 
            "<<<<< tc_id:[%u] destroy sess SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        g_test_gsa_autocomp_destroy_sess_flag = true;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "destroy sess callbck", 
            "<<<<< tc_id:[%u] destroy sess FAILED >>>>>",
            testcase_user_ctx->testcase_id));       
    }

    /* release semaphore */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSA_AutocompDestroySessionCallbck", "CoreDroidSemPost called"));
    CoreDroidSemPost();
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_AutocompDestroySessionCallbck", 
        "tc_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}


/******************************************************************************
 * Function Name : Test_GSA_AutoCompStopCallbck
 *
 * Description   : Callback function to stop session api, test case  
 *                 validation flag is made true if configured status and 
 *                 callback status are same.  
 *                  
 * Param         : [in] GSA_OPERATION_HANDLE autocomp_handle
 *                 [in] GSA_AUTOCOMPLETE_DESTROY_STATUS destroy_status
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_GSA_AutoCompStopCallbck(GSA_OPERATION_HANDLE autocomp_handle,
                                    GSA_AUTOCOMPLETE_STOP_STATUS stop_status,
                                    GSA_USER_COOKIE user_ctx)
{
    TEST_GSA_USER_CTX_DATA * testcase_user_ctx;


    testcase_user_ctx = (TEST_GSA_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSA_AutoCompStopCallbck", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%u], autocomp_handle:[0x%x] --Entry",
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status,
        stop_status, autocomp_handle));

    switch(stop_status)
    {
        case GSA_AUTOCOMPLETE_STOP_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp stop callback", 
                "GSA_AUTOCOMPLETE_STOP_STATUS_UNDEF"));
        }
        break;

        case GSA_AUTOCOMPLETE_STOP_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp stop callback", "GSA_AUTOCOMPLETE_STOP_FAILED"));
        }
        break;

        case GSA_AUTOCOMPLETE_STOP_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp stop callback", "GSA_AUTOCOMPLETE_STOP_SUCCESS"));
        }
        break;

        case GSA_AUTOCOMPLETE_STOP_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp stop callback", 
                "GSA_AUTOCOMPLETE_STOP_STATUS_LAST_VALUE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "autocomp stop callback", 
                "stop_status:[%u] <<<<< default case >>>>>",
                stop_status));
        }
        break;
    }

    if(stop_status == (GSA_AUTOCOMPLETE_STOP_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "autocomp stop callback", 
            "<<<<< tc_id:[%u] Stop SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        g_test_gsa_autocomp_stop_flag = true;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "autocomp stop callback", 
            "<<<<< tc_id:[%u] stop  FAILED >>>>>",
            testcase_user_ctx->testcase_id));       
    }

    /* release semaphore */
    CoreDroidSemPost();
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSA_AutoCompStopCallbck", 
        "tc_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}


