/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : MDM API Implementation
*  File Name            : mdm_mock_pcdb.c
*  Author               : Mahind PG
*  Originated           : 26/11/12
*
*  Description          : This file will have stubs for PCDB APIs.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/

/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <nds/xstd.h>
#include <stdlib.h>


/*General  Include */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "systemutil_xml.h"

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"
#include "parambagtypes.h"
#include "parambagapi.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"
#include "sqlite3.h"

/* MDM External Includes */
#include "content_util.h"
#include "xtvtypes.h"
#include "x37_client.h"
#include "deviceman.h"
#include "x37_deviceman.h"
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdbif_rmd.h"
#include "sam.h"

/* MDM External Includes */
#include "content_util.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "apiofs.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_mda_mrdvr.h"
#include "mdm_mda_pcdb.h"
#include "mdm_mda_http.h"
#include "mdm_storage.h"
#include "mdm_chl_cm_client.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_mock_download.h"
#include "mdm_test_internal.h"
#include "mdm_mock_pcdb.h"

SYSTEMSTRING_Handle     g_pcdb_sysstr_handle;


/* PCDB Client Handle */
XULONG  g_mdm_mock_pcdb_client_handle    = MDM_TEST_PCDB_CLIENT_HANDLE;

/* PCDB Session Handle */
XULONG  g_mdm_mock_pcdb_session_handle   = MDM_TEST_PCDB_SESSION_HANDLE;

uint8_t *mdm_test_PCDB_Credit_Personal_Title[]         =   {"Pandurang Mahind", "Ram Gopal Varma", "Dipika", "Jeniffer"};

uint8_t *mdm_test_PCDB_Credit_Personal_Given_Title[]   =   {"Pandu", "Ramu", "Dipu", "Jeni"};

uint8_t *mdm_test_PCDB_Credit_Personal_Family_Title[]  =   {"Bhau", "Ramu", "Pappu", "Jinee"};

uint8_t *mdm_test_PCDB_Credit_Organisation[]           =   {"CISCO", "RGV Pvt Ltd", "Kingfisher", "BigBoss Pvt Ltd"};

uint8_t *mdm_test_PCDB_Audio_list[]                    = {"ENG", "HINDI", "MARATHI","TAMIL", "PANJABI", "ORIA", "TELAGU", "GUJARATHI", "MALYALUM"};

uint8_t *mdm_test_PCDB_Sustitle_list[]                 = {"MARATHI", "ENGLISH", "PANJABI","GUJARATHI", "JAPANIS", "URDU", "ITALIAN"};

uint8_t *mdm_test_PCDB_CriticsReview_list[]            = {"Very Good", "Ecellent", "Story is Fantanstics","Too Lengthy", "Nice", "One time to Watch"};

uint8_t *mdm_test_PCDB_Awards_list[]                   = {"OSCAR- Best Actor", "OSCAR- best Director", "STARTDUST- Best Film","SCREEN  AWARD- Best Actor", "SCREEN  AWARD- Best Film", "SCREEN  AWARD- Best Dialogue"};

uint8_t *mdm_test_PCDB_MarketingMsg_list[]             = {"Gold Movie Pack", "Game Offers", "Cartoon Pack","Sport Pack", "Diwali Offers", "Crieck Boster Pack"};

uint8_t *mdm_test_PCDB_Keywords_list[]                 = {"AAAA", "BBBB", "CCCC","DDDD", "EEEE", "FFFF", "GGGG"};


typedef struct _TEST_PCDB_PROPERTIES_
{
    PCDB_PROP       prop_type;
    uint8_t         prop_string[50];
}TEST_PCDB_PROPERTIES;

/* GLOBAL VARIABLE DECLERATIONS */

TEST_PCDB_PROPERTIES test_pcdb_prop[]=
{
    {E_PCDB_PROP_UNDEF,                     "UNDEF"},
    {E_PCDB_PROP_LOCATOR_EVENT,             "LOCATOR_EVENT"},
    {E_PCDB_PROP_LOGICAL_CHANNEL,           "LOGICAL_CHANNEL"},
    {E_PCDB_PROP_CHANNEL_NAME,              "CHANNEL_NAME"},
    {E_PCDB_PROP_EVENT_NAME,                "EVENT_NAME"},
    {E_PCDB_PROP_EXT_EVENT_DESCR,           "EXT_EVENT_DESCR"},
    {E_PCDB_PROP_GENRE,                     "GENRE"},
    {E_PCDB_PROP_SUBGENRE,                  "SUBGENRE"},
    {E_PCDB_PROP_RATING,                    "RATING"},
    {E_PCDB_PROP_SERIES_ID,                 "SERIES_ID"},
    {E_PCDB_PROP_START_TIME,                "START_TIME"},
    {E_PCDB_PROP_END_TIME,                  "END_TIME"},
    {E_PCDB_PROP_DURATION,                  "DURATION"},
    {E_PCDB_PROP_PROP_FLAGS,                "PROP_FLAGS"},
    {E_PCDB_PROP_STREAM_DEFINITION_TYPE,    "STREAM_DEFINITION_TYPE"},
    {E_PCDB_PROP_ADDED_AS_LINKED,           "ADDED_AS_LINKED"},
    {E_PCDB_PROP_STRATEGY_SERIES,           "STRATEGY_SERIES"},
    {E_PCDB_PROP_IPPV,                      "IPPV"},
    {E_PCDB_PROP_OPPV,                      "OPPV"},
    {E_PCDB_PROP_VIEWED,                    "VIEWED"},
    {E_PCDB_PROP_FULLY_VIEWED,              "FULLY_VIEWED"},
    {E_PCDB_PROP_KEEP,                      "KEEP"},
    {E_PCDB_PROP_BOOKING_TIME,              "BOOKING_TIME"},
    {E_PCDB_PROP_DISK_QUOTA_ID,             "DISK_QUOTA_ID"},
    {E_PCDB_PROP_LOCK_STATUS,               "LOCK_STATUS"},
    {E_PCDB_PROP_START_TIME_EXTENSION,      "START_TIME_EXTENSION"},
    {E_PCDB_PROP_RECORDED_START_TIME,       "RECORDED_START_TIME"},
    {E_PCDB_PROP_DURATION_REAL,             "DURATION_REAL"},
    {E_PCDB_PROP_PROGRAM_SIZE_KB,           "PROGRAM_SIZE_KB"},
    {E_PCDB_PROP_RECORD_REASON,             "RECORD_REASON"},
    {E_PCDB_PROP_RECORD_STATE,              "RECORD_STATE"},
    {E_PCDB_PROP_LAST_POSITION,             "LAST_POSITION"},
    {E_PCDB_PROP_SERVICE_TYPE,              "SERVICE_TYPE"},
    {E_PCDB_PROP_IS_PLAYING,                "IS_PLAYING"},
    {E_PCDB_PROP_FOLDER_NAME,               "FOLDER_NAME"},
    {E_PCDB_PROP_SIGNUP_ID,                 "SIGNUP_ID"},
    {E_PCDB_PROP_FED,                       "FED"},
    {E_PCDB_PROP_USER_SHAREABLE,            "USER_SHAREABLE"},
    {E_PCDB_PROP_SYSTEM_SHAREABLE,          "SYSTEM_SHAREABLE"},
    {E_PCDB_PROP_UTC_OFFSET,                "UTC_OFFSET"},
    {E_PCDB_PROP_MANUAL_RECORD,             "MANUAL_RECORD"},
    {E_PCDB_PROP_PROGRAM_ID,                "PROGRAM_ID"},
    {E_PCDB_PROP_BOOKING_TYPE,              "BOOKING_TYPE"},
    {E_PCDB_PROP_BASE_BOOKING_TYPE,         "BASE_BOOKING_TYPE"},
    {E_PCDB_PROP_BOOKING_SOURCE,            "BOOKING_SOURCE"},
    {E_PCDB_PROP_RECORD_STATUS,             "RECORD_STATUS"},
    {E_PCDB_PROP_PDL_DOWNLOAD_STATUS,       "PDL_DOWNLOAD_STATUS"},
    {E_PCDB_PROP_REMINDER_STATUS,           "REMINDER_STATUS"},
    {E_PCDB_PROP_CONTENT_STATUS,            "CONTENT_STATUS"},
    {E_PCDB_PROP_PDL_CONTENT_TYPE,          "PDL_CONTENT_TYPE"},
    {E_PCDB_PROP_RELEVANCY_SCORE,           "RELEVANCY_SCORE"},
    {E_PCDB_PROP_IS_COLLAPSED,              "IS_COLLAPSED"},
    {E_PCDB_PROP_EXT_EVENT_INFO,            "EXT_EVENT_INFO"},
    {E_PCDB_PROP_SERIES_NAME,               "SERIES_NAME"},
    {E_PCDB_PROP_UCRID,                     "UCRID"},
    {E_PCDB_PROP_EXPIRATION_TIME,           "EXPIRATION_TIME"},
    {E_PCDB_PROP_PVOD_EXP_TIME,             "PVOD_EXP_TIME"},
    {E_PCDB_PROP_MED,                       "MED"},
    {E_PCDB_PROP_IPVOD_EXP_DATE,            "IPVOD_EXP_DATE"},
    {E_PCDB_PROP_FECM_ID,                   "FECM_ID"},
    {E_PCDB_PROP_PURCHASE_PACKET,           "PURCHASE_PACKET"},
    {E_PCDB_PROP_PURCHASE_PACKET_VALID,     "PURCHASE_PACKET_VALID"},
    {E_PCDB_PROP_OFFER_ID,                  "OFFER_ID"},
    {E_PCDB_PROP_DISK_ESTIMATED_SIZE,       "DISK_ESTIMATED_SIZE"},
    {E_PCDB_PROP_EPG_PRIVATE_DATA,          "EPG_PRIVATE_DATA"},
    {E_PCDB_PROP_OPPV_CODE,                 "OPPV_CODE"},
    {E_PCDB_PROP_ASSET_ID,                  "ASSET_ID"},
    {E_PCDB_PROP_CONTENT_SRC_URL,           "CONTENT_SRC_URL"},
    {E_PCDB_PROP_GROUP_PROGRAM_ID,          "GROUP_PROGRAM_ID"},
    {E_PCDB_PROP_CLIENT_PLAY_POSITION,      "CLIENT_PLAY_POSITION"},
    {E_PCDB_PROP_HEP_PURCHASED,             "HEP"},
    {E_PCDB_PROP_SIGNUP_BOOKING_SAVE,       "SIGNUP_BOOKING_SAVE"},
    {E_PCDB_PROP_SUBSCRIPTION,              "SUBSCRIPTION"},
    {E_PCDB_PROP_CLEAR,                     "CLEAR"},
    {E_PCDB_PROP_DOWNLOAD_END_TIME,         "DOWNLOAD_END_TIME"},
    {E_PCDB_PROP_LAST,                      "LAST"},
    {E_PCDB_PROP_RMD_MEDIA_URI,             "MEDIA_URI"},
    {E_PCDB_PROP_RMD_MEDIA_TYPE,            "MEDIA_TYPE"},
    {E_PCDB_PROP_RMD_STAR_RATING,           "STAR_RATING"},
    {E_PCDB_PROP_RMD_EPISODE_NUMBER,        "EPISODE_NUMBER"},
    {E_PCDB_PROP_RMD_SEASON_NUMBER,         "SEASON_NUMBER"},
    {E_PCDB_PROP_RMD_AUDIO_LANGUAGE,        "AUDIO_LANGUAGE"},
    {E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE,     "SUBTITLE_LANGUAGE"},
    {E_PCDB_PROP_RMD_AUDIO_FORMAT,          "AUDIO_FORMAT"},
    {E_PCDB_PROP_RMD_ASPECT_RATIO,          "ASPECT_RATIO"},
    {E_PCDB_PROP_RMD_YEAR_OF_RELEASE,       "YEAR_OF_RELEASE"},
    {E_PCDB_PROP_RMD_COUNTRY_OF_RELEASE,    "COUNTRY_OF_RELEASE"},
    {E_PCDB_PROP_RMD_CRITIC_REVIEW,         "CRITIC_REVIEW"},
    {E_PCDB_PROP_RMD_AWARD_INFO,            "AWARD_INFO"},
    {E_PCDB_PROP_RMD_MARKET_MESSAGE,        "MARKET_MESSAGE"},
    {E_PCDB_PROP_RMD_KEYWORD_TAG,           "KEYWORD_TAG"},
    {E_PCDB_PROP_RMD_CREDIT_TYPE,           "CREDIT_TYPE"},
    {E_PCDB_PROP_RMD_PERSON_TITLE,          "PERSON_TITLE"},
    {E_PCDB_PROP_RMD_PERSON_GIVEN_NAME,     "PERSON_GIVEN_NAME"},
    {E_PCDB_PROP_RMD_PERSON_FAMILY_NAME,    "PERSON_FAMILY_NAME"},
    {E_PCDB_PROP_RMD_PERSON_ORGANIZATION,   "PERSON_ORGANIZATION"}
};


PCDB_DB_STATUS_NOTIFY  PCDB_db_callback = NULL;


/*===========================================================================*/
/* @name  : PCDB_RegisterClient
 */
/*===========================================================================*/
XSTATUS PCDB_RegisterClient ( _in_ PCDB_CLIENT *pClient,
                                    _out_ PCDB_CLIENT_HANDLE *pClient_handle )
{
    *pClient_handle = MDM_TEST_PCDB_CLIENT_HANDLE;

    PCDB_db_callback = pClient->pCb_notify_db_status;

    return XSTATUS_OK;
}

/*===========================================================================*/
/* @name  : PCDB_CreateSession
 */
/*===========================================================================*/
XSTATUS PCDB_CreateSession ( _in_ const PCDB_CLIENT_HANDLE client_handle,
                                    _out_ PCDB_SESSION_HANDLE *pSession_handle )
{
//    CU_ASSERT_EQUAL(client_handle, MDM_TEST_PCDB_CLIENT_HANDLE);

    *pSession_handle = MDM_TEST_PCDB_SESSION_HANDLE;

    return XSTATUS_OK;
}

/*===========================================================================*/
/* @name  : PCDB_CreateSessionEx
 */
/*===========================================================================*/
XSTATUS PCDB_CreateSessionEx ( _in_ const PCDB_CLIENT_HANDLE client_handle,
                                    _in_  PCDB_SESSION_DATA  session_data,
                                        _out_ PCDB_SESSION_HANDLE *pSession_handle )
{
//    CU_ASSERT_EQUAL(client_handle, MDM_TEST_PCDB_CLIENT_HANDLE);

    *pSession_handle = MDM_TEST_PCDB_SESSION_HANDLE;

    return XSTATUS_OK;
}



/*===========================================================================*/
/* @name  : PCDB_IsDBReady
 */
/*===========================================================================*/
/*!
    \brief Checks whether the DB is loaded into db manager and PCDB is ready to perform
      search operations.

    \param[out] pIs_db_ready XTRUE is stored if the DB is ready, XFALSE otherwise .

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/

XSTATUS PCDB_IsDBReady ( _out_ XBOOL *pIs_db_ready )
{
    *pIs_db_ready = XTRUE;
    return XSTATUS_OK;
}


/*******************************************************************************
*
*  Function Name : PCDB_StartRetrieveResultForContendId
*
*******************************************************************************/
/*!
    \brief This function is used to inform PCDB that clients would start to fetch results for that
      particular content id.

    \param[in] session_handle Handle to the session for which result retrival is started.
    \param[in] Query_data has the content id for which result retrival is started.Rest of the structure members need not be filled.


    \return XSTATUS_OK on successful execution.
    \return XSTATUS_INVALID_HANDLE wrong session handle.
    \return XSTATUS_PARAM_ERROR wrong program ID / series ID / content ID / DB not available.
    \return XSTATUS_PCDB_OUT_OF_MEMORY out of memory.
*/
/*******************************************************************************/
XSTATUS PCDB_StartRetrieveResultForContentId (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const PCDB_QUERY_DATA*   Query_data)
{
    MDM_DECLARE_FUNCTION("PCDB_StartRetrieveResultForContentId");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL(Query_data->content_ref_type, E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID);
    CU_ASSERT_EQUAL(Query_data->ref_type.program_id, MDM_TEST_PCDB_PROGRAM_ID);
    CU_ASSERT_EQUAL(session_handle, MDM_TEST_PCDB_SESSION_HANDLE);

    MDM_LOG_INFO1(("session_handle: \"0x%X\"", session_handle));

    MDM_LOG_FN_EXIT(XSTATUS_OK);
    return XSTATUS_OK;
}

/*******************************************************************************
*
*  Function Name : PCDB_StopRetrieveResultForContentId
*
*******************************************************************************/
/*!
    /*!
    \brief This function is used to inform PCDB that clients have completed the result retrival for that
    particular Content id.

    \param[in] session_handle Handle to the session for which result retrival is started.
    \param[in] Query_data has the content id for which result retrival is stopped.Rest of the structure members need not be filled.


    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
/*******************************************************************************/
XSTATUS PCDB_StopRetrieveResultForContentId (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const PCDB_QUERY_DATA*   Query_data)

{
    MDM_DECLARE_FUNCTION("PCDB_StopRetrieveResultForContentId");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL(Query_data->content_ref_type, E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID);
    CU_ASSERT_EQUAL(Query_data->ref_type.program_id, MDM_TEST_PCDB_PROGRAM_ID);
    CU_ASSERT_EQUAL(session_handle, MDM_TEST_PCDB_SESSION_HANDLE);

    MDM_LOG_INFO1(("session_handle: \"0x%X\"", session_handle));

    MDM_LOG_FN_EXIT(XSTATUS_OK);
    return XSTATUS_OK;
}


/*******************************************************************************
*
*  Function Name : PCDB_GetPropDataEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the Data property(RMD/Generic)  of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] If Query_Data.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX the Index passed by this structure is retreieved for data Parsing
               Passing Query_Data.pcdb_query_type of value E_PCDB_QUERY_DATA_TYPE_COUNT is not allowed.
               Query_Data->prop_num must be a valid XDATA property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
/*******************************************************************************/
PUBFUNC XSTATUS PCDB_GetPropDataEx (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA* Query_Data,
                            _in_out_ XDATA *pVal)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    uint8_t                     sys_string[100] = {0};

    MDM_DECLARE_FUNCTION("PCDB_GetPropData");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL(Query_Data->content_ref_type, E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID);
    CU_ASSERT_EQUAL(Query_Data->ref_type.program_id, MDM_TEST_PCDB_PROGRAM_ID);

    MDM_LOG_INFO1(("Prop_type: \"%s\"", test_pcdb_prop[Query_Data->prop_num].prop_string));

    switch(Query_Data->prop_num)
    {
        case E_PCDB_PROP_EPG_PRIVATE_DATA:
        {
            memcpy(pVal->data,
                   MDM_TEST_PCDB_EPG_PRIVATE_DATA,
                   strlen(MDM_TEST_PCDB_EPG_PRIVATE_DATA)+1);
        }
        break;

        case E_PCDB_PROP_PURCHASE_PACKET:
        {
            memcpy(pVal->data,
                   MDM_TEST_PCDB_PURCHASE_PACKET,
                   strlen(MDM_TEST_PCDB_PURCHASE_PACKET)+1);
        }
        break;

        case E_PCDB_PROP_OPPV_CODE:
        {
            memcpy(pVal->data,
                   MDM_TEST_PCDB_OPPV_OPCODE,
                   strlen(MDM_TEST_PCDB_OPPV_OPCODE)+1);
        }
        break;

        case E_PCDB_PROP_ASSET_ID:
        {
            memcpy(pVal->data,
                   MDM_TEST_PCDB_ASSET_ID,
                   strlen(MDM_TEST_PCDB_ASSET_ID)+1);
        }
        break;

        default:
        break;
    }


    MDM_LOG_FN_EXIT(XSTATUS_OK);
    return XSTATUS_OK;
}



/*******************************************************************************
*
*  Function Name : PCDB_GetPropStringEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the string property(RMD/generic)  of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.

    \param[in] If Query_Data.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX the Index passed by this structure is retreieved for data Parsing
               Passing Query_Data.pcdb_query_type of value E_PCDB_QUERY_DATA_TYPE_COUNT is not allowed.
               Query_Data->prop_num must be a valid String property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pStr The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
/*******************************************************************************/
PUBFUNC XSTATUS PCDB_GetPropStringEx (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA* Query_Data,
                            _in_out_ PCDB_STRING_DATA *pStr)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    PCDB_STRING_DATA            pcdb_string_ptr;
    uint8_t                     sys_string[100] = {0};
    uint32_t                    mdm_index = 0;

    MDM_DECLARE_FUNCTION("PCDB_GetPropString");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL(Query_Data->content_ref_type, E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID);
    CU_ASSERT_EQUAL(Query_Data->ref_type.program_id, MDM_TEST_PCDB_PROGRAM_ID);

    MDM_LOG_INFO1(("Prop_type: \"%s\"", test_pcdb_prop[Query_Data->prop_num].prop_string));

    switch(Query_Data->prop_num)
    {
        case E_PCDB_PROP_LOCATOR_EVENT:
        {
            memcpy(pStr->string.plain_string.pString,
                   MDM_TEST_PCDB_LOCATOR_EVENT,
                   pStr->string.plain_string.string_len);
        }
        break;

        case E_PCDB_PROP_EVENT_NAME:
        {
            sprintf((char *)sys_string,MDM_TEST_PCDB_TITLE);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                     &pStr->string.system_string);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create EVENT_NAME system string"));
                break;
            }
        }
        break;

        case E_PCDB_PROP_RMD_COUNTRY_OF_RELEASE:
        {
            sprintf((char *)sys_string,MDM_TEST_PCDB_PRODUCTION_LOCATION);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                     &pStr->string.system_string);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create COUNTRY_OF_RELEASE system string"));
                break;
            }
        }
        break;

        case E_PCDB_PROP_EXT_EVENT_DESCR:
        {
            sprintf((char *)sys_string,MDM_TEST_PCDB_SYNOPSIS);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                     &pStr->string.system_string);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create EVENT_NAME system string"));
                break;
            }
        }
        break;

        case E_PCDB_PROP_EXT_EVENT_INFO:
         {
             sprintf((char *)sys_string,MDM_TEST_PCDB_LONG_SYNOPSIS);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create EVENT_NAME system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_FOLDER_NAME:
         {
             sprintf((char *)sys_string,MDM_TEST_PCDB_CONTENT_INST_DELIVERY);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create EVENT_NAME system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_CHANNEL_NAME:
         {
             sprintf((char *)sys_string,MDM_TEST_PCDB_CHANNEL_NAME);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create EVENT_NAME system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_PERSON_TITLE:
         {
             sprintf((char *)sys_string,mdm_test_PCDB_Credit_Personal_Title[Query_Data->data.index]);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create PERSON_TITLE system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_PERSON_GIVEN_NAME:
         {
             sprintf((char *)sys_string,mdm_test_PCDB_Credit_Personal_Given_Title[Query_Data->data.index]);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create PERSON_GIVEN_NAME system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_PERSON_FAMILY_NAME:
         {
             sprintf((char *)sys_string,mdm_test_PCDB_Credit_Personal_Family_Title[Query_Data->data.index]);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create PERSON_FAMILY_NAME system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_PERSON_ORGANIZATION:
         {
             sprintf((char *)sys_string,mdm_test_PCDB_Credit_Organisation[Query_Data->data.index]);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create PERSON_ORGANIZATION system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_MEDIA_URI:
         {
             sprintf((char *)sys_string,MDM_TEST_PCDB_CREDIT_MEDIA_URL);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create CREDIT_MEDIA_URL system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_AUDIO_LANGUAGE:
         {
             sprintf((char *)sys_string,mdm_test_PCDB_Audio_list[Query_Data->data.index]);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create AUDIO_LANGUAGE system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE:
         {
             sprintf((char *)sys_string,mdm_test_PCDB_Sustitle_list[Query_Data->data.index]);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create SUBTITLE_LANGUAGE system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_CRITIC_REVIEW:
         {
             sprintf((char *)sys_string,mdm_test_PCDB_CriticsReview_list[Query_Data->data.index]);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create CRITIC_REVIEW system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_AWARD_INFO:
         {
             sprintf((char *)sys_string,mdm_test_PCDB_Awards_list[Query_Data->data.index]);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create AWARD_INFO system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_MARKET_MESSAGE:
         {
             sprintf((char *)sys_string,mdm_test_PCDB_MarketingMsg_list[Query_Data->data.index]);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create MARKET_MESSAGE system string"));
                 break;
             }
         }
         break;

        case E_PCDB_PROP_RMD_KEYWORD_TAG:
         {
             sprintf((char *)sys_string,mdm_test_PCDB_Keywords_list[Query_Data->data.index]);

             mdm_status  = MDM_Utils_CreateString(
                                     (uint8_t *)"eng",
                                     (uint8_t *)sys_string,
                                      &pStr->string.system_string);
             if (MDM_INT_STATUS_OK != mdm_status)
             {
                 MDM_LOG_FATAL(("Failed to create KEYWORD_TAG system string"));
                 break;
             }
         }
         break;


        default:
        break;
    }

    MDM_LOG_FN_EXIT(XSTATUS_OK);
    return XSTATUS_OK;
}


/*******************************************************************************
*
*  Function Name : PCDB_GetPropLongEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the XULONG
           property (RMD/Generic)  of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] If Query_Data->pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX
               the Index passed by this structure is retreieved for data Parsing.
               Passing Query_Data->pcdb_query_type of value E_PCDB_QUERY_DATA_TYPE_COUNT is not allowed.
               Query_Data->prop_num must be a valid XULONG property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
/*******************************************************************************/
PUBFUNC XSTATUS PCDB_GetPropLongEx (
                                _in_  const PCDB_SESSION_HANDLE session_handle,
                                _in_ PCDB_QUERY_DATA* Query_Data,
                                _in_out_ XULONG *pVal )
{
    MDM_DECLARE_FUNCTION("PCDB_GetPropLong");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL(Query_Data->content_ref_type, E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID);
    CU_ASSERT_EQUAL(Query_Data->ref_type.program_id, MDM_TEST_PCDB_PROGRAM_ID);

    MDM_LOG_INFO1(("Prop_type: \"%s\"", test_pcdb_prop[Query_Data->prop_num].prop_string));

    switch(Query_Data->prop_num)
    {
        case E_PCDB_PROP_SERIES_ID:
        {
            *pVal  = MDM_TEST_PCDB_SERIES_ID;
        }
        break;

        case E_PCDB_PROP_START_TIME:
        {
            *pVal  = MDM_TEST_PCDB_START_TIME;
        }
        break;

        case E_PCDB_PROP_EXPIRATION_TIME:
        {
            *pVal  = MDM_TEST_PCDB_EXPIRATION_TIME;
        }
        break;

        case E_PCDB_PROP_DURATION:
        {
            *pVal  = MDM_TEST_PCDB_DURATION;
        }
        break;

        case E_PCDB_PROP_RMD_AUDIO_FORMAT:
        {
            *pVal  = API_MDM_AUDIO_TYPE_DOLBY_DIGITAL;
        }
        break;

        case E_PCDB_PROP_RMD_ASPECT_RATIO:
        {
            *pVal  = API_MDM_ASPECT_RATIO_16_9;
        }
        break;

        case E_PCDB_PROP_RMD_SEASON_NUMBER:
        {
            *pVal  = MDM_TEST_PCDB_SESSION_NUMBER;
        }
        break;

        case E_PCDB_PROP_RMD_EPISODE_NUMBER:
        {
            *pVal  = MDM_TEST_PCDB_EPISODE_NUMBER;
        }
        break;

        case E_PCDB_PROP_RMD_YEAR_OF_RELEASE:
        {
            *pVal  = MDM_TEST_PCDB_PRODUCTION_YEAR;
        }
        break;

        case E_PCDB_PROP_RMD_STAR_RATING:
        {
            *pVal  = MDM_TEST_PCDB_STAR_RATING;
        }
        break;

        case E_PCDB_PROP_BOOKING_TYPE:
        {
            *pVal  = PCDB_BOOK_TYPE_SW_DOWNLOAD;
        }
        break;

        case E_PCDB_PROP_BASE_BOOKING_TYPE:
        {
            *pVal  = PCDB_BASE_BOOKING_TYPE_TIMER;
        }
        break;

        case E_PCDB_PROP_BOOKING_SOURCE:
        {
            *pVal  = PCDB_BOOKING_SOURCE_REMOTE;
        }
        break;

        case E_PCDB_PROP_RECORD_STATUS:
        {
            *pVal  = E_PCDB_RECORD_STATUS_ENDED;
        }
        break;

        case E_PCDB_PROP_CONTENT_STATUS:
        {
            *pVal  = E_XCONTENT_STATUS_ALL;
        }
        break;

        case E_PCDB_PROP_RECORDED_START_TIME:
        {
            *pVal  = MDM_TEST_PCDB_RECORDED_START_TIME;
        }
        break;

        case E_PCDB_PROP_BOOKING_TIME:
        {
            *pVal  = MDM_TEST_PCDB_BOOKING_TIME;
        }
        break;

        case E_PCDB_PROP_PROGRAM_SIZE_KB:
        {
            *pVal  = MDM_TEST_PCDB_PROGRAM_SIZE_KB;
        }
        break;

        case E_PCDB_PROP_DURATION_REAL:
        {
            *pVal  = MDM_TEST_PCDB_RECORD_DURATION;
        }
        break;

        case E_PCDB_PROP_LAST_POSITION:
        {
            *pVal  = MDM_TEST_PCDB_LAST_POSITION;
        }
        break;

        case E_PCDB_PROP_RECORD_REASON:
        {
            *pVal  = E_XREC_WARN_REASON_CA_STOPPED;
        }
        break;

        case E_PCDB_PROP_REMINDER_STATUS:
        {
            *pVal  = E_XREMINDER_BOOKING_STATUS_REMINDED;
        }
        break;

        case E_PCDB_PROP_PDL_DOWNLOAD_STATUS:
        {
            *pVal  = E_XDOWNLOAD_BOOKING_STATUS_ENDED;
        }
        break;

        case E_PCDB_PROP_DISK_ESTIMATED_SIZE:
        {
            *pVal  = MDM_TEST_PCDB_DISK_ESTIMATED_SIZE;
        }
        break;

        case E_PCDB_PROP_SERVICE_TYPE:
        {
            *pVal  = API_MDM_SERVICE_TYPE_AVC_SD_NVOD_REFERENCE;
        }
        break;

        case E_PCDB_PROP_PDL_CONTENT_TYPE:
        {
            *pVal  = PCDB_PDL_CONTENT_TYPE_MARKETING_VIDEO;
        }
        break;

        case E_PCDB_PROP_DISK_QUOTA_ID:
        {
            *pVal  = XQUOTA_ID_NETWORK;
        }
        break;

        case E_PCDB_PROP_GROUP_PROGRAM_ID:
        {
            *pVal  = MDM_TEST_PCDB_GROUP_PROGRAM_ID;
        }
        break;

        case E_PCDB_PROP_RMD_CREDIT_TYPE:
        {
            *pVal  = API_MDM_CREDIT_TYPE_DIRECTOR;
        }
        break;

        case E_PCDB_PROP_RMD_MEDIA_TYPE:
        {
            *pVal  = API_MDM_MEDIA_TYPE_POSTER;
        }
        break;

        default:
        break;
    }

    MDM_LOG_FN_EXIT(XSTATUS_OK);
    return XSTATUS_OK;
}



/*******************************************************************************
*
*  Function Name : PCDB_GetPropShortEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the XUSHORT property(RMD/generic)  of all the search results.
     The Count of number of items in the list properties are also accessed by this API.
    \param[in] session_handle Handle to the session for which the result is needed.
     \param[in] Query_Data If PCDB_SECONDARY_INFO.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX ,the union should pass the Index value
        of into the data.If PCDB_SECONDARY_INFO.pcdb_query_type is  E_PCDB_QUERY_DATA_TYPE_COUNT the count value for the property "prop_num"
        is retrieved.
                Query_Data->prop_num must be a valid XUSHORT property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
/*******************************************************************************/
PUBFUNC XSTATUS PCDB_GetPropShortEx (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA* Query_Data,
                            _in_out_ XUSHORT *pVal)
{
    MDM_DECLARE_FUNCTION("PCDB_GetPropShort");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL(Query_Data->content_ref_type, E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID);
    CU_ASSERT_EQUAL(Query_Data->ref_type.program_id, MDM_TEST_PCDB_PROGRAM_ID);

    MDM_LOG_INFO1(("Prop_type: \"%s\"", test_pcdb_prop[Query_Data->prop_num].prop_string));

    if(E_PCDB_QUERY_DATA_TYPE_INDEX == Query_Data->pcdb_query_type)
    {
        switch(Query_Data->prop_num)
        {

            case E_PCDB_PROP_RATING:
            {
                *pVal = MDM_TEST_PCDB_PARENTAL_RATING;
            }
            break;

            case E_PCDB_PROP_LOGICAL_CHANNEL:
            {
                *pVal = MDM_TEST_PCDB_CHANNEL_NUMBER;
            }
            break;

            default:
            break;
        }
    }

    else if(E_PCDB_QUERY_DATA_TYPE_COUNT == Query_Data->pcdb_query_type)
    {
        switch(Query_Data->prop_num)
        {
            case E_PCDB_PROP_RMD_AUDIO_LANGUAGE:
            case E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE:
            case E_PCDB_PROP_RMD_CRITIC_REVIEW:
            case E_PCDB_PROP_RMD_AWARD_INFO:
            case E_PCDB_PROP_RMD_MARKET_MESSAGE:
            case E_PCDB_PROP_RMD_KEYWORD_TAG:
            {
                *pVal = 5;
            }
            break;

            case E_PCDB_PROP_RMD_CREDIT_TYPE:
            {
                *pVal = 3;
            }
            break;

            default:
                *pVal = 1;
            break;
        }
    }

    MDM_LOG_FN_EXIT(XSTATUS_OK);
    return XSTATUS_OK;
}



/*******************************************************************************
*
*  Function Name : PCDB_GetPropCharEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the Character property(RMD/Generic)  of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] If Query_Data.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX the Index passed by this structure is retreieved for data Parsing
               Passing Query_Data.pcdb_query_type of value E_PCDB_QUERY_DATA_TYPE_COUNT is not allowed.Presently we do not have Booleans saved as a list
               Query_Data->prop_num must be a valid Boolean property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string

    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
/*******************************************************************************/
PUBFUNC XSTATUS PCDB_GetPropCharEx (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA* Query_Data,
                            _in_out_ XUCHAR *pVal)
{
    MDM_DECLARE_FUNCTION("PCDB_GetPropChar");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL(Query_Data->content_ref_type, E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID);
    CU_ASSERT_EQUAL(Query_Data->ref_type.program_id, MDM_TEST_PCDB_PROGRAM_ID);

    MDM_LOG_INFO1(("Prop_type: \"%s\"", test_pcdb_prop[Query_Data->prop_num].prop_string));

    switch(Query_Data->prop_num)
    {
        case E_PCDB_PROP_STREAM_DEFINITION_TYPE:
        {
            *pVal = MDM_TEST_PCDB_STREAM_TYPE;
        }
        break;

        case E_PCDB_PROP_GENRE:
        {
            *pVal = MDM_TEST_PCDB_GENRE;
        }
        break;

        case E_PCDB_PROP_SUBGENRE:
        {
            *pVal = MDM_TEST_PCDB_SUB_GENRE;
        }
        break;

        case E_PCDB_PROP_PROP_FLAGS:
        {
            *pVal = MDM_TEST_PCDB_USER_NIBBLE;
        }
        break;

        default:
        break;
    }

    MDM_LOG_FN_EXIT(XSTATUS_OK);
    return XSTATUS_OK;
}


/*******************************************************************************
*
*  Function Name : PCDB_GetPropBoolEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the Boolean property(RMD/Generic)  of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] If Query_Data.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX the Index passed by this structure is retreieved for data Parsing
               Passing Query_Data.pcdb_query_type of value E_PCDB_QUERY_DATA_TYPE_COUNT is not allowed.
               Query_Data->prop_num must be a valid XULONG property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
/*******************************************************************************/
PUBFUNC XSTATUS PCDB_GetPropBoolEx (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA* Query_Data,
                            _in_out_ XBOOL *pVal)
{
    MDM_DECLARE_FUNCTION("PCDB_GetPropBool");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL(Query_Data->content_ref_type, E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID);
    CU_ASSERT_EQUAL(Query_Data->ref_type.program_id, MDM_TEST_PCDB_PROGRAM_ID);

    MDM_LOG_INFO1(("Prop_type: \"%s\"", test_pcdb_prop[Query_Data->prop_num].prop_string));

    switch(Query_Data->prop_num)
    {
        case E_PCDB_PROP_IS_PLAYING:
        {
            *pVal = true;
        }
        break;

        case E_PCDB_PROP_KEEP:
        {
            *pVal = true;
        }
        break;

        case E_PCDB_PROP_LOCK_STATUS:
        {
            *pVal = true;
        }
        break;

        case E_PCDB_PROP_VIEWED:
        {
            *pVal = true;
        }
        break;

        case E_PCDB_PROP_FULLY_VIEWED:
        {
            *pVal = true;
        }
        break;

        case E_PCDB_PROP_PURCHASE_PACKET_VALID:
        {
            *pVal = true;
        }
        break;

        case E_PCDB_PROP_IPPV:
        {
            *pVal = true;
        }
        break;

        case E_PCDB_PROP_OPPV:
        {
            *pVal = true;
        }
        break;

        case E_PCDB_PROP_SUBSCRIPTION:
        {
            *pVal = true;
        }
        break;

        default:
        break;
    }

    MDM_LOG_FN_EXIT(XSTATUS_OK);
    return XSTATUS_OK;
}



/******************************************************************************
 *  Function Name : PCDB_db_callback
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void PCDB_Status_Notify_callback(PCDB_DB_STATUS pcdb_db_status)
{
    if(PCDB_db_callback)
    {
        PCDB_db_callback(pcdb_db_status);
    }
    else
    {
        printf("\n\n###### PCDB CALLBACK IS NULL #####\n\n");
    }
}

/*===========================================================================*/

