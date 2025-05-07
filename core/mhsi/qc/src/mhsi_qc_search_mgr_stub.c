/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Search Manager / Query Controller
*  File Name                   : mhsi_qc_search_mgr_stub.c
*  Author                      : LokeshB
*  Originated                  : 17/05/2010
*
*  Description                 : This source file contains the stubs
*                                for search related files.
*
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes  */
#include "binxml_api.h"
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_memman.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_log.h"
#include "mhsi_cfg.h"
#include "mhsi_qc_binxml_hlpr.h"



/*============================================================================*/
/*  Global Functions                                                          */
/*============================================================================*/


/*******************************************************************************
 *  Function Name : MHSI_QC_ValidateSearchHandle
 ******************************************************************************/
 /*!
 *  @brief          Function to validate the search_handle.
 *
 *  @param[in]      search_handle - handle of the active search session.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_ValidateSearchHandle(
                        MHSI_API_SEARCH_HANDLE search_handle)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_SearchCreateSession
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to create the search
 *                      session before initiating search operation.
 *
 *  @param[in]          search_callback - registered function that will be called
 *                                        to notify the status of active search
 *                                        session.
 *
 *  @param[out]         search_handle - output holding the active search session
 *                                      handle.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_SearchCreateSession(
                            MHSI_API_SEARCH_CALLBACK search_callback,
                            MHSI_API_SEARCH_HANDLE *search_handle)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_SearchDestroySession
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to destroy the search
 *                      session before when start search failed currently
 *
 *  @param[out]         search_handle - output holding the active search session
 *                                      handle.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                Search session is created already
 *
 *  @post               Search session will no more be valid
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_SearchDestroySession(MHSI_API_SEARCH_HANDLE search_handle)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_StartSearch
 *****************************************************************************/
 /*!
 *  @brief              This interface will start the search on database for
 *                      the given matching criteria.
 *
 *  @param[in]          search_criteria - various input conditions to
 *                                        search upon.
 *
 *  @param[out]         search_handle - output holding the active search session
 *                                      handle.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_StartSearch(
                        const MHSI_API_SEARCH_CRITERIA* search_criteria,
                        MHSI_API_SEARCH_HANDLE search_handle)
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_StopSearch
 *****************************************************************************/
 /*!
 *  @brief              This interface will stop the ongoing search operation.
 *
 *  @param[in]          search_handle - active search session handle
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_StopSearch(
                        MHSI_API_SEARCH_HANDLE search_handle)
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_GetSearchResults
 *****************************************************************************/
 /*!
 *  @brief              This interface retrieve the search results.
 *
 *  @param[in]          search_handle - active search session handle.
 *
 *  @param[in,out]      get_criteria - result retreival criteria.
 *
 *  @param[out]         search_results - output result structure that is given
 *                      by client will be filled.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_GetSearchResults(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria,
                        const MHSI_API_SEARCH_RESULT *search_results)
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_GetSearchResultsCount
 *****************************************************************************/
 /*!
 *  @brief              This interface retrieve the search result count of the
 *                      active search session.
 *
 *  @param[in]          search_handle - active search session handle.
 *
 *  @param[out]         result_count - output will be filled.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_GetSearchResultsCount(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        int32_t *result_count)
{
	return MHSI_INT_STATUS_OK;
}


MHSI_API_STATUS MHSI_QC_MoveResults(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_RELATIVE_MOVE *move)
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_FindInSearchCacheForEventInformation
 *****************************************************************************/
 /*!
 *  @brief              This function finds the event in search cache by event id and
 *                          ser_key.
 *
 *  @param[in]          serv_key - service key of the event.
 *  @param[in]          event_id - the event id of event to be found.
 *  @param[out]         info - Event information.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                Search should have been done by User.
 *
 *  @post               Find and return info if available in search cache.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_FindInSearchCacheForEventInformation(MHSI_API_EVENT_INFO* info,
                                               uint32_t serv_key,
                                               uint16_t event_id)

{
	return MHSI_INT_STATUS_NOT_OK;
}



/*******************************************************************************
 *  Function Name : MHSI_QC_REL_NotifyEventSegmentUpdate
 ******************************************************************************/
/*!
 *  @brief          Stores some local information about acquired event segments.
 *
 *  @param[in]      file_info - updated information for an event segment.
 ******************************************************************************/
void MHSI_QC_REL_NotifyEventSegmentUpdate(const MHSI_CC_UPDATED_FILE_INFO *file_info)
/******************************************************************************/
{
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_CommenceSearchRelative
 ******************************************************************************/
/*!
 *  @brief          Start the Search by Relative operation.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_CommenceSearchRelative(
                        const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_GetSearchResultsRelative
 ******************************************************************************/
/*!
 *  @brief              This interface retrieve the relative search results.
 *
 *  @param[in]          search_handle - active search session handle.
 *
 *  @param[in]          get_criteria - result retreival criteria.
 *
 *  @param[out]         search_results - output result structure that is given
 *                      by client will be filled.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_GetSearchResultsRelative(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria,
                        const MHSI_API_SEARCH_RESULT *search_results)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_REL_MoveSearchRelative
 *****************************************************************************/
/*!
 * @brief               This interface will move the current position within a
 *                      relative search, such that subsequent results will be
 *                      relative to the new position.
 *
 * @param[in]           search_handle - active search session handle.
 *
 * @param[in]           move - position in the search results to move to.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Position in the list moved ok.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - An invalid position
 *                              was provided.
 *                          MHSI_API_STATUS_NOT_OK - Error occurred.
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_REL_MoveSearchRelative(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_RELATIVE_MOVE *move)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_JumpToStart
*******************************************************************************/
/*!
* @brief    Jump to the beginning of result list.
*
* @param[in] relative_data      Search data
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_JumpToStart(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data)
{
    return MHSI_INT_STATUS_OK;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_JumpToEnd
*******************************************************************************/
/*!
* @brief    Jump to the end of result list.
*
* @param[in] relative_data      Search data
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_JumpToEnd(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data)
{
    return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_JumpFromCurrent
*******************************************************************************/
/*!
* @brief    This is a generic function used fof both Move() and GetResults()
*           from current position.
*           It initialises parameters and performs the required steps based
*           on the type of operation.
*
* @param[in] relative_data      Search data
* @param[in,out] move_position  Move by position data
* @param[in,out] num_results    number of results needed in case of a GetResults().
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_JumpFromCurrent(MHSI_QC_SEARCH_RELATIVE_DATA          *relative_data,
                                               const MHSI_API_RELATIVE_MOVE_POSITION *move_position,
                                               uint32_t                              *num_results)
{
   return MHSI_INT_STATUS_OK;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_StartSearch
*******************************************************************************/
/*!
* @brief     Destroy structures for text search with AZ sort order.
*
* @param[in] relative_data  Search data
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_StartSearch(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data)
{
    return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_StopSearch
*******************************************************************************/
/*!
* @brief     Destroy structures for text search with AZ sort order.
*
* @param[in] relative_data  Search data
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_StopSearch(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data)
{
    return MHSI_INT_STATUS_OK;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_UpdateAZSearchPosition
*******************************************************************************/
/*!
* @brief     Handle updates.
*            Update the 'best_match' and 'cur_matches' members of the search
*            such that the title info for all segments is updated relative to
*            the current position.
*
* @param[in,out] relative_data  The relative text search session.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Session was updated successfully.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_UpdateAZSearchPosition(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data)
{
    return MHSI_INT_STATUS_OK;
}


/* mhsi_qc_search_mgr.c */
