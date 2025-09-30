/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :Configuration
*  File Name           :ppvr_search_util.h
*  Author              :
*  Originated          :
*
*  Description         :Configurations for PPVR Component.
*
******************************************************************************/
#ifndef _PPVR_SEARCH_UTIL_
#define _PPVR_SEARCH_UTIL_

#ifdef DP_PPVR_SKIP_CHAR_SET_CODE
#define SKIP_CHAR_SET_CODE "_"
#else
#define SKIP_CHAR_SET_CODE ""
#endif

#define GBSEARCH_PLANNER_TITLE  "evTitle"

/* PCDB supports below filters, other than this should not be processed based on GSA_DVR_PLUGIN_IGNORE_UNSUPPORTED_GSA_PARAMS.
 * default evolution behaviour : if there is atleast one invalid search criterion, return after setting status NOT OK
 */
#define GS_LOCAL_IGNORED_FILTER_MASK (FILTER_MASK_CATALOGUE_ID | FILTER_MASK_CURRENCY_CODE | FILTER_MASK_REGION_ID | \
                                FILTER_MASK_PURCHASABLE_PROPERTY | FILTER_MASK_JUMP_LOCATOR)
/* 
 *FILTER_MASK_SEARCH_FIELD is introduced by Viasat to work Planner search results based on fileds (Example Title) .
 */
#define GS_LOCAL_VALID_SEARCH_PARAM (FILTER_MASK_MAIN_CATEGORY | FILTER_MASK_SUB_CATEGORY | FILTER_MASK_MAX_PARENTAL_RATING | \
                                FILTER_MASK_MIN_PARENTAL_RATING | FILTER_MASK_CRITERIA_FLAGS | FILTER_MASK_LOGICAL_CHANNEL_NUMBER | \
                                FILTER_MASK_DISK_STORE_TYPE | FILTER_MASK_VIEWED_CONTENT | FILTER_MASK_DVR_FILTERS | \
                                FILTER_MASK_CONTENT_LOCATOR_LIST | FILTER_MASK_OFFER_TYPE | FILTER_MASK_RESULT_ELEMENT_TYPE | \
                                FILTER_MASK_ORIGIN_FILTER_LIST | FILTER_MASK_GROUP_TYPE | FILTER_MASK_CIRCULAR_MODE | FILTER_MASK_EPG_INFO_MASK | \
                                FILTER_MASK_SERVICE_FILTERS | FILTER_MASK_GROUP_CONTENT_LOCATOR | FILTER_MASK_SEARCH_FIELD | FILTER_MASK_SEARCH_STRING | GS_LOCAL_IGNORED_FILTER_MASK)

/******************************************************************************
 *  Function Name : PVRSEARCH_UTIL_FormatSQLBasicMetadataCondition
 *****************************************************************************/
 /*!
 *  \brief          Frame SQL query with basic metadata condition.
 *
 *  \param          gs_filter - Global search filter.
 *                  sql_query - SQL Query string to update.
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
SYSTEM_STATUS PVRSEARCH_UTIL_FormatSQLBasicMetadataCondition(
            _in_ DBO_SEARCH_FILTER *dbo_search_filter,
            _in_ SEARCH_TYPE search_type,
            _out_ UBYTE *sql_query);


SYSTEM_STATUS PVRSEARCH_UTIL_AppendSortCriteria(
    DBO_SEARCH_PLUGIN_INTERNAL *plugin_internal, ULONG *query_length, UBYTE *filter_str);

GSA_GROUP_TYPE_FLAG PVRSEARCH_UTIL_GetGroupTypesRequired(GLOBAL_SEARCH_FILTER *gs_filter);;

SEARCH_REQ_TYPES PVRSEARCH_UTIL_GetSearchReqType(
            DBO_SEARCH_FILTER *dbo_search_filter,
            SEARCH_TYPE search_type);

#endif /* _PPVR_SEARCH_UTIL_  */

